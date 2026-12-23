"""Run a historical compiler with the same memory layout and the same paths every time.

The Intel compilers (2.4 and 3.0) let accidental things influence the generated code: heap memory they never
initialised, the numeric addresses of their own blocks, and the text of the folder they run in. Under Windows
95/NT 4 the first two were the same in every run. Current Windows randomises them, so one unit
(world_visibility.cpp) came out in two or three versions, about one build in twenty (measured 2026-12-21,
docs/toolchain.md). With fixed addresses the folder still decided: private builds have random names, and rare
names gave another version, every time (measured 2026-12-23).

This module restores a fixed environment from outside, as the debugger of the driver and of the compiler
stages it starts:
  - a process started by a debugger gets the documented debug heap, which fills blocks with a fixed pattern
    and does not randomise their order;
  - a hardware breakpoint on NtAllocateVirtualMemory lets the parent choose the address of each new
    reservation. The k-th reservation always ends at the same address. Aligning the end also cancels the
    random gap that heap creation puts in front of a heap.
  - the processes get their own drive letters: B: is the source tree, O: the folder of the object, T: the
    temporary folder. No other process sees them. So the compiler reads the same paths in every checkout.
The compiler files, its options, its code in memory and the system settings are untouched.
"""
import contextlib, ctypes, functools, os, struct, subprocess, sys, tempfile, time
import ctypes.wintypes as W
from pathlib import Path

DEBUG_PROCESS, CREATE_NO_WINDOW = 0x1, 0x08000000
DBG_CONTINUE, DBG_EXCEPTION_NOT_HANDLED = 0x00010002, 0x80010001
EXCEPTION, CREATE_THREAD, CREATE_PROCESS, EXIT_THREAD, EXIT_PROCESS, LOAD_DLL = 1, 2, 3, 4, 5, 6
BREAKPOINT, WX86_BREAKPOINT = 0x80000003, 0x4000001F
SINGLE_STEP = (0x80000004, 0x4000001E)
ERROR_SEM_TIMEOUT = 121
MEM_RESERVE = 0x2000
FIRST_END, SLOT, LAST_END = 0x10000000, 0x01000000, 0x70000000

WOW64_CONTEXT_CONTROL, WOW64_CONTEXT_DEBUG = 0x10001, 0x10010
AMD64_CONTEXT_DEBUG = 0x100010
RESUME_FLAG = 0x10000
PROCESS_DEVICE_MAP, OBJ_CASE_INSENSITIVE = 23, 0x40
DIRECTORY_ALL_ACCESS, SYMBOLIC_LINK_ALL_ACCESS = 0xF000F, 0xF0001


class DEBUG_EVENT(ctypes.Structure):
    _fields_ = [('code', W.DWORD), ('pid', W.DWORD), ('tid', W.DWORD), ('u', ctypes.c_uint64 * 21)]


@functools.lru_cache(maxsize=None)
def kernel():
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.ContinueDebugEvent.argtypes = [W.DWORD, W.DWORD, W.DWORD]
    k.CloseHandle.argtypes = [W.HANDLE]
    for name in ('ReadProcessMemory', 'WriteProcessMemory'):
        getattr(k, name).argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]
    for name in ('GetThreadContext', 'SetThreadContext', 'Wow64GetThreadContext', 'Wow64SetThreadContext'):
        getattr(k, name).argtypes = [W.HANDLE, ctypes.c_void_p]
    k.GetFinalPathNameByHandleW.argtypes = [W.HANDLE, W.LPWSTR, W.DWORD, W.DWORD]
    return k


def check(ok, what):
    if not ok:
        raise OSError(f'Compiler process control failed: {what}: {ctypes.WinError(ctypes.get_last_error())}')


@functools.lru_cache(maxsize=None)
def export_rva(path, name):
    """RVA of an exported function of a 32-bit DLL."""
    with open(path, 'rb') as stream:
        b = stream.read()
    u32 = lambda o: struct.unpack_from('<I', b, o)[0]
    pe = u32(0x3C)
    count, opt = struct.unpack_from('<H', b, pe + 6)[0], struct.unpack_from('<H', b, pe + 20)[0]
    sections = [struct.unpack_from('<III', b, pe + 24 + opt + 40 * i + 12)[:3] for i in range(count)]
    def at(rva):
        for va, size, raw in sections:
            if va <= rva < va + size:
                return raw + rva - va
        raise ValueError(f'RVA {rva:#x} outside {path}')
    table = at(u32(pe + 24 + 96))
    names, functions, ordinals = at(u32(table + 32)), at(u32(table + 28)), at(u32(table + 36))
    for i in range(u32(table + 24)):
        o = at(u32(names + 4 * i))
        if b[o:b.index(b'\0', o)] == name.encode():
            return u32(functions + 4 * struct.unpack_from('<H', b, ordinals + 2 * i)[0])
    raise ValueError(f'{name} is not exported by {path}')


class UNICODE_STRING(ctypes.Structure):
    _fields_ = [('size', W.USHORT), ('room', W.USHORT), ('text', ctypes.c_wchar_p)]

    def __init__(self, text):
        super().__init__(2 * len(text), 2 * len(text) + 2, text)


class OBJECT_ATTRIBUTES(ctypes.Structure):
    _fields_ = [('size', W.ULONG), ('root', W.HANDLE), ('name', ctypes.POINTER(UNICODE_STRING)), ('flags', W.ULONG),
                ('security', ctypes.c_void_p), ('quality', ctypes.c_void_p)]

    def __init__(self, root=None, name=None):
        super().__init__(ctypes.sizeof(OBJECT_ATTRIBUTES), root, ctypes.pointer(name) if name else None, OBJ_CASE_INSENSITIVE)


def status(code, what):
    if code & 0xFFFFFFFF:
        raise OSError(f'Compiler process control failed: {what}: NTSTATUS {code & 0xFFFFFFFF:#010x}')


@contextlib.contextmanager
def drives(folders):
    """An unnamed device directory {letter: folder}. A process that gets it sees these drives besides the normal ones."""
    nt, k, handles = ctypes.WinDLL('ntdll'), kernel(), []
    try:
        table = W.HANDLE()
        status(nt.NtCreateDirectoryObject(ctypes.byref(table), DIRECTORY_ALL_ACCESS, ctypes.byref(OBJECT_ATTRIBUTES())), 'create drives')
        handles.append(table)
        for letter, folder in folders.items():
            drive, rest = os.path.splitdrive(os.path.realpath(folder))
            if drive.startswith('\\\\'):
                target = '\\Device\\Mup' + drive[1:] + rest
            else:
                device = ctypes.create_unicode_buffer(1024)
                check(k.QueryDosDeviceW(drive, device, 1024), f'device of {drive}')
                target = device.value + rest.rstrip('\\')
            link = W.HANDLE()
            status(nt.NtCreateSymbolicLinkObject(ctypes.byref(link), SYMBOLIC_LINK_ALL_ACCESS,
                                                 ctypes.byref(OBJECT_ATTRIBUTES(table, UNICODE_STRING(letter + ':'))),
                                                 ctypes.byref(UNICODE_STRING(target))), f'drive {letter}:')
            handles.append(link)
        yield table
    finally:
        for handle in handles:
            k.CloseHandle(handle)


def source_root(cwd):
    """The checkout that a source folder belongs to: the parent of its outermost src folder, else the folder itself."""
    cwd = Path(os.path.realpath(cwd))
    for folder in reversed((cwd, *cwd.parents)):
        if folder.name.lower() == 'src':
            return folder.parent
    return cwd


class Child:
    """One debuggee and the addresses given to it."""
    def __init__(self, process, thread):
        self.process, self.thread, self.ntdll, self.end, self.armed = process, thread, None, FIRST_END, False
        wow64 = W.BOOL()
        check(kernel().IsWow64Process(W.HANDLE(process), ctypes.byref(wow64)), 'process type')
        self.wow64 = bool(wow64.value)

    def read(self, address):
        value = ctypes.c_uint32()
        check(kernel().ReadProcessMemory(self.process, address, ctypes.byref(value), 4, None), 'read')
        return value.value

    def write(self, address, number):
        value = ctypes.c_uint32(number)
        check(kernel().WriteProcessMemory(self.process, address, ctypes.byref(value), 4, None), 'write')

    def arm(self):
        """Break on execution of the 32-bit NtAllocateVirtualMemory (debug register, code unchanged)."""
        raw = ctypes.create_string_buffer(1232 + 16)                    # CONTEXT needs 16-byte alignment
        base = (ctypes.addressof(raw) + 15) & ~15
        struct.pack_into('<I', raw, base - ctypes.addressof(raw) + 0x30, AMD64_CONTEXT_DEBUG)
        check(kernel().GetThreadContext(self.thread, base), 'get debug registers')
        address = self.ntdll + export_rva(os.path.join(os.environ['SystemRoot'], 'SysWOW64', 'ntdll.dll'),
                                          'NtAllocateVirtualMemory')
        offset = base - ctypes.addressof(raw)
        struct.pack_into('<I', raw, offset + 0x30, AMD64_CONTEXT_DEBUG)
        struct.pack_into('<Q', raw, offset + 0x48, address)             # Dr0
        struct.pack_into('<Q', raw, offset + 0x70, 1)                   # Dr7: Dr0, execute
        check(kernel().SetThreadContext(self.thread, base), 'set debug registers')
        self.armed = True

    def place(self):
        """At the breakpoint: choose the address of a new reservation whose address was left open."""
        context = ctypes.create_string_buffer(716)
        struct.pack_into('<I', context, 0, WOW64_CONTEXT_CONTROL)
        check(kernel().Wow64GetThreadContext(self.thread, context), 'get context')
        esp, flags = struct.unpack_from('<I', context, 0xC4)[0], struct.unpack_from('<I', context, 0xC0)[0]
        base_at, size_at, kind = self.read(esp + 8), self.read(esp + 16), self.read(esp + 20)
        if kind & MEM_RESERVE and not self.read(base_at):
            size = (self.read(size_at) + 0xFFFF) & ~0xFFFF
            self.end += SLOT * ((size + SLOT - 1) // SLOT)
            if self.end > LAST_END:
                raise MemoryError('The compiler needs more reservations than the fixed layout holds')
            self.write(base_at, self.end - size)
        struct.pack_into('<I', context, 0xC0, flags | RESUME_FLAG)
        check(kernel().Wow64SetThreadContext(self.thread, context), 'set context')


def compile(cmd, **kw):
    """Run one historical compiler command; the Intel driver gets the fixed environment, others subprocess.run."""
    if os.path.basename(str(cmd[0])).lower() != 'icl.exe':
        return subprocess.run(cmd, **kw)
    cwd = os.path.realpath(kw.get('cwd') or os.getcwd())
    root, env = source_root(cwd), dict(os.environ if kw.get('env') is None else kw['env'])
    folders, args = {'B': root}, []
    for arg in map(str, cmd[1:]):
        if arg.startswith('/Fo'):
            obj = os.path.join(cwd, arg[3:])
            folders['O'] = os.path.dirname(obj)
            arg = '/FoO:\\' + os.path.basename(obj)
        args.append(arg)
    folders['T'] = next((v for k, v in env.items() if k.upper() == 'TEMP'), None) or tempfile.gettempdir()
    env = {k: v for k, v in env.items() if k.upper() not in ('TEMP', 'TMP')} | {'TEMP': 'T:\\', 'TMP': 'T:\\'}
    # The folder of a process must exist when it is created, and only the new process has the drives. So the
    # shell enters the folder. The compiler runs as its child, with the same drives.
    inner = subprocess.list2cmdline(['cd', '/d', os.path.join('B:\\', os.path.relpath(cwd, root))]) + '&&' + \
        subprocess.list2cmdline([str(cmd[0]), *args])
    if set(inner) & set('%^!<>|'):
        raise ValueError(f'Compiler command contains a character that the shell would interpret: {inner}')
    with drives(folders) as table:
        r = run(f'"{shell()}" /d /s /c "{inner}"', cwd=os.environ['SystemRoot'], env=env, timeout=kw.get('timeout'), drives=table)
    return subprocess.CompletedProcess(cmd, r.returncode, r.stdout, r.stderr)


def shell():
    return os.path.join(os.environ['SystemRoot'], 'System32', 'cmd.exe')


def run(cmd, cwd=None, env=None, timeout=None, drives=None):
    """Like subprocess.run(cmd, stdout=PIPE, stderr=STDOUT, text=True), with the fixed memory layout and drives."""
    if sys.platform != 'win32':
        raise OSError('The fixed compiler memory layout needs Windows')
    if env is not None:
        env = {name: value for name, value in env.items() if name.upper() != '_NO_DEBUG_HEAP'}
    k = kernel()
    event, end, children = DEBUG_EVENT(), None if timeout is None else time.monotonic() + timeout, {}
    with tempfile.TemporaryFile() as out:
        # Debug events go to the thread that created the process, so creation and loop stay together.
        p = subprocess.Popen(cmd, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=out, stderr=subprocess.STDOUT,
                             creationflags=DEBUG_PROCESS | CREATE_NO_WINDOW)
        try:
            while children or p.pid is not None:
                if end is not None and time.monotonic() > end:
                    raise subprocess.TimeoutExpired(cmd, timeout)
                if not k.WaitForDebugEvent(ctypes.byref(event), 1000):
                    check(ctypes.get_last_error() == ERROR_SEM_TIMEOUT, 'wait')
                    continue
                reply, child, done = DBG_CONTINUE, children.get(event.pid), False
                if event.code == EXCEPTION:
                    code = event.u[0] & 0xFFFFFFFF
                    if code == BREAKPOINT and child.ntdll:
                        child.arm()                                     # before any 32-bit code has run
                    elif code in SINGLE_STEP:
                        child.place()
                    elif code not in (BREAKPOINT, WX86_BREAKPOINT):
                        reply = DBG_EXCEPTION_NOT_HANDLED              # the program's own handlers decide
                elif event.code == CREATE_PROCESS:
                    if drives:                                          # icl.exe does not pass them on
                        value = W.HANDLE(drives.value)
                        status(ctypes.WinDLL('ntdll').NtSetInformationProcess(
                            W.HANDLE(event.u[1]), PROCESS_DEVICE_MAP, ctypes.byref(value), ctypes.sizeof(value)), 'set drives')
                    children[event.pid] = Child(event.u[1], event.u[2])
                elif event.code == LOAD_DLL:
                    path = ctypes.create_unicode_buffer(1024)
                    k.GetFinalPathNameByHandleW(event.u[0], path, 1024, 0)
                    if path.value.lower().endswith('\\syswow64\\ntdll.dll'):
                        child.ntdll = event.u[1]
                elif event.code == EXIT_PROCESS:
                    if child.wow64 and not child.armed:
                        raise OSError('Compiler process control failed: a 32-bit process ran without the fixed memory layout')
                    del children[event.pid]
                    done = not children
                if event.code in (CREATE_PROCESS, LOAD_DLL) and event.u[0]:
                    k.CloseHandle(event.u[0])                           # this file handle belongs to the debugger
                k.ContinueDebugEvent(event.pid, event.tid, reply)
                if done:
                    break
        except BaseException:
            for child in children.values():
                k.TerminateProcess(W.HANDLE(child.process), 1)
            with contextlib.suppress(OSError):
                p.kill()
            # Take the remaining events; otherwise the next command of this thread would receive them.
            k.ContinueDebugEvent(event.pid, event.tid, DBG_CONTINUE)
            while children and k.WaitForDebugEvent(ctypes.byref(event), 5000):
                if event.code == EXIT_PROCESS:
                    children.pop(event.pid, None)
                if event.code in (CREATE_PROCESS, LOAD_DLL) and event.u[0]:
                    k.CloseHandle(event.u[0])
                k.ContinueDebugEvent(event.pid, event.tid, DBG_CONTINUE)
            raise
        rc = p.wait()
        out.seek(0)
        text = out.read().decode('mbcs', 'replace').replace('\r\n', '\n')
    return subprocess.CompletedProcess(cmd, rc, text, '')
