"""OURS: Blood II adapter for the c2 allocator diagnostics (freelist.py, tiesweep.py, costs.py).

Ported by Codex lane codex-alloc (2026-10-19) from blupi_recon tools/c2trace/colour_trace.py (claude/final-blockers);
compiler field/routine names are reconstructed. Replays copy a capture (build/c2trace/cap/NAME) into
build/c2trace/alloc/ and run with a 300-second bound; perturbed objects are diagnostics, never candidates.
"""
import ctypes
from ctypes import wintypes as W
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys
import uuid

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = next(p for p in HERE.parents if (p / 'scripts').is_dir())
WORK = ROOT / 'build' / 'c2trace' / 'alloc'
DEADLINE = 300
sys.path.extend([str(HERE), str(ROOT/'scripts'), str(ROOT/'scripts/agent')])
import c2dbg as dbg
import c2trace as blood
import colour

PIN = colour.check_compiler()
signed, bitset, words = colour.signed, colour.bitset, colour.dwords

def chain(p, head, offset=0, limit=10000):
    seen=set()
    while head:
        if head in seen or len(seen)>=limit:
            raise ValueError('invalid compiler list')
        seen.add(head)
        yield head
        head=p.u32(head+offset)

def ranges(p):
    return {p.u32(a+0x1c): a for h in words(p,0x493238,1024) for a in chain(p,h,0x2c)}

def load(name):
    return blood._load_capture(name)

def clone(cap, label):
    dest=WORK/'replays'/(label+'-'+uuid.uuid4().hex[:10])
    dest.mkdir(parents=True)
    for f in cap.iterdir():
        if f.is_file() and f.suffix not in ('.obj','.exe'):
            shutil.copyfile(f,dest/f.name)
    return dest.resolve()

def save(path, value):
    path=Path(path).resolve()
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(value,indent=2)+'\n',encoding='utf-8')

def owned_run(cap, breakpoints, callback):
    """Isolate side outputs; retain and reap child even when a callback fails."""
    cap=Path(cap).resolve()
    if not cap.is_relative_to(WORK):
        raise ValueError('replay output must stay under build/c2trace/alloc')
    flagfile=cap/'flags.txt'
    parts=flagfile.read_text().split()
    outputs={'-Fd':'compiler.idb','-Fa':'listing.asm','-Fr':'browse.sbr','-FR':'browse.sbr'}
    rewritten=[];i=0
    while i<len(parts):
        part=parts[i]
        prefix=next((s for s in outputs if part.startswith(s)),None)
        if prefix:
            if part==prefix and i+1<len(parts) and not parts[i+1].startswith('-'):i+=1
            part=prefix+str(cap/outputs[prefix])
        rewritten.append(part);i+=1
    flagfile.write_text(' '.join(rewritten)+'\n')
    previous=Path.cwd();k=dbg.K
    k.GetCurrentProcess.restype=W.HANDLE
    k.GetProcessId.argtypes,k.GetProcessId.restype=[W.HANDLE],W.DWORD
    k.DuplicateHandle.argtypes=[W.HANDLE,W.HANDLE,W.HANDLE,ctypes.POINTER(W.HANDLE),W.DWORD,W.BOOL,W.DWORD]
    k.WaitForSingleObject.argtypes,k.WaitForSingleObject.restype=[W.HANDLE,W.DWORD],W.DWORD
    k.GetExitCodeProcess.argtypes=[W.HANDLE,ctypes.POINTER(W.DWORD)]
    k.DebugActiveProcessStop.argtypes=[W.DWORD]
    retained=W.HANDLE();original=dbg.Process
    def reap(handle,terminate=False):
        if terminate:
            pid=k.GetProcessId(handle);k.TerminateProcess(handle,0xc2a110c);k.DebugActiveProcessStop(pid)
        if k.WaitForSingleObject(handle,10000)!=0:raise RuntimeError('c2 exit wait failed')
    class Retained(original):
        def __init__(self,handle):
            super().__init__(handle)
            current=k.GetCurrentProcess()
            if not k.DuplicateHandle(current,handle,current,ctypes.byref(retained),0,False,2):
                reap(handle,True);raise ctypes.WinError(ctypes.get_last_error())
    try:
        os.chdir(cap);dbg.Process=Retained
        obj=dbg.run(cap,breakpoints,callback,deadline=DEADLINE);reap(retained)
        code=W.DWORD();k.GetExitCodeProcess(retained,ctypes.byref(code))
        if code.value:raise RuntimeError('c2 exit %#x'%code.value)
        if not obj.is_file() or obj.stat().st_size<20:raise RuntimeError('no complete object')
        return obj
    except BaseException:
        if retained:reap(retained,True)
        raise
    finally:
        dbg.Process=original
        if retained:k.CloseHandle(retained)
        os.chdir(previous)

def finish(name, selector, obj, unperturbed, suite="engine"):
    cap,meta,module=blood._load_capture(name, suite=suite)
    base=blood._object_functions(meta['object']);cur=blood._object_functions(obj)
    symbol=blood.resolve_symbol(selector,list(base))
    equal=base==cur
    # COFF TimeDateStamp is the sole normalization; relocations, symbols and
    # all code/data bytes remain compared. This is a replay integrity check,
    # separate from Blood II's unchanged native comparison / acceptance gate.
    captured=bytearray(Path(meta['object']).read_bytes());replayed=bytearray(Path(obj).read_bytes())
    captured[4:8]=b'\0'*4;replayed[4:8]=b'\0'*4
    object_equal=captured==replayed
    if unperturbed and (not equal or not object_equal):raise ValueError('unperturbed COFF differs from capture (excluding timestamp only)')
    # capture-micro has no module: no native image to compare (payload hash only).
    native=blood._compare(cap,meta,module,symbol,obj,suite=suite) if module else None
    original=base[symbol];current=cur.get(symbol,b'')
    changes=[i for i in range(max(len(original),len(current))) if original[i:i+1]!=current[i:i+1]]
    return dict(capture=name,object=str(obj),symbol=symbol,module=module,
                unperturbed=unperturbed,all_function_payloads_equal=equal,
                coff_equal_except_timestamp=object_equal,
                changed_from_capture=len(changes),first_changed_from_capture=next(iter(changes),None),
                function_sha256=hashlib.sha256(current).hexdigest(),
                native=native)
