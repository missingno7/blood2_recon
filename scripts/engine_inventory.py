"""Per-function evidence map for the no-source (LithTech engine + launcher) modules of Blood II 2.1.

Usage:
  python scripts/engine_inventory.py [--modules Client.exe,Server.dll,...] [--no-libmatch-cache]

Prerequisites: assets/ (see docs/provenance.md); sibling builds extracted into build/engine_evidence/
(see EXTRACT below -- this script extracts them itself with 7-Zip when missing); VC5 libraries under
C:\\tools\\msvc5_sp3 / msvc5_rtm (library identification, as in scripts/debt.py).

Outputs (generated, git-ignored):
  analysis/engine_functions.json        one record per discovered function of every 2.1 module
  docs/engine_function_inventory.md      summary tables
  build/engine_inventory/                caches (library matching) and the debug-sibling match log

This measures and names; it does not reconstruct code. Evidence vocabulary (every name carries one):
  export               PE export table name (original symbol)
  import_thunk         linker import thunk (jmp [IAT]); name = imported symbol
  library_symbol       symbol of a located runtime library object. Automatic objmatch results use
                       masked byte identity; reviewed per-function entries also retain match quality
                       and relocation-target evidence in `library_match`. Neither changes strict status.
  first_party_library  symbol of an object of the released Misc/*.lib located here
  string_ref           function references an original "Class::Method" string (error-reporting text);
                       the string is original, the attribution to this function is ours
  appheaders_vtable_slot / appheaders_fnptr_member
                       function sits in the vtable slot / function-pointer member that the released
                       AppHeaders declare under that name (layout from the header, alignment anchored
                       by string_ref names); means "implements X", not the original symbol name
  command_table        handler in a {"name", handler} console-command table; name "[concmd] X" is a
                       descriptive label of ours around the original command string
  xmodule_identity     identical (relocation-normalised, unique) function in another 2.1 module that
                       carries the name
  sibling_source_jupiter  SIBLING_SOURCE_GUIDED hypothesis from the Jupiter-generation source
                       (assets/external/jupiter_jsj2008, provenance unclear, two generations later):
                       referenced strings occur verbatim only in one Jupiter function / table entry.
                       Never sufficient for SYMBOLS_ONLY.
Per-function fields beyond names: source_file (original source path from the Shogo 2.2 debug
server.dll's assert/__FILE__ strings, via structural matching = debug_sibling / xmodule_structural,
or link-order interpolation; each with confidence), sibling_source (Jupiter file hypothesis),
subsystem (heuristic role: platform_plumbing / mixed_or_wrapper / semantic_candidate from imported
APIs, DirectX GUIDs and platform strings reached directly or within two calls).
All attributions except export/library/import names are ours (original_symbol: false).

Cross-version identity: a 2.1 function is IDENTICAL in a sibling build when its masked bytes
(relocated dwords / in-image address operands / external rel32 zeroed) equal exactly one sibling
function and no other 2.1 function has the same masked bytes. Several candidates -> AMBIGUOUS
(not counted as identity, docs/GOALS.md section 6).
"""
import argparse, bisect, collections, hashlib, json, os, re, struct, subprocess, sys, time

sys.path.insert(0, os.path.dirname(__file__))
import x86disc as X

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
ORACLE_ENV = os.environ.get('BLOOD2_ORACLE_ROOT')
if ORACLE_ENV:
    # Accept either the checkout root or its assets directory. Oracle inputs stay read-only;
    # generated inventory and caches remain in this worktree under ROOT.
    ORACLE_ENV = os.path.abspath(ORACLE_ENV)
    ORACLE_ROOT = os.path.dirname(ORACLE_ENV) if os.path.basename(ORACLE_ENV).lower() == 'assets' else ORACLE_ENV
else:
    ORACLE_ROOT = ROOT
A = os.path.join(ORACLE_ROOT, 'assets')
E = os.path.join(ORACLE_ROOT, 'build', 'engine_evidence')
CACHE = os.path.join(ROOT, 'build', 'engine_inventory')
SEVENZIP = r'C:\Program Files\7-Zip\7z.exe'

# sibling builds (key -> description); order = column order in reports
BUILDS = collections.OrderedDict([
    ('b2.0', 'Blood II 2.0 (1999-02-12)'),
    ('sdk24.2a', 'LithTech SDK build 24.2a engine (1998-12-17)'),
    ('shogo_demo2.1', 'Shogo demo 2.1 engine (1998-12-07..14)'),
    ('b1.0', 'Blood II 1.0 (1998-11-04)'),
    ('b2_demo', 'Blood II demo build 108 (1998-10-29)'),
    ('os_ltdev', 'DirectEngine dev pack (1998-05; ima/softsound debug builds)'),
    ('softdib_b2src', 'softdib.ren shipped with the Blood II source (1999-02-20)'),
    ('nm', 'Nightmare Levels BLOOD2.EXE'),
])
SUMMARY_BUILDS = ['b2.0', 'sdk24.2a', 'b1.0', 'shogo_demo2.1', 'b2_demo']


def P(*a):
    return os.path.join(*a)


MODULES = [
    dict(name='Client.exe', tier='engine', path=P(A, 'b2.1', 'Client.exe'), siblings={
        'b2.0': P(A, 'b2.0', 'Client.exe'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'Client.exe'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'Client.exe'), 'b1.0': P(A, 'b1.0', 'Client.exe'),
        'b2_demo': P(E, 'b2demo', 'Game', 'Client.exe'), 'os_ltdev': P(E, 'os_ltdev', 'image', 'Client.exe')}),
    dict(name='Server.dll', tier='engine', path=P(A, 'b2.1', 'Server.dll'), siblings={
        'b2.0': P(A, 'b2.0', 'Server.dll'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'server.dll'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'server.dll'), 'b1.0': P(A, 'b1.0', 'Server.dll')},
        debug=('shogo2.2beta_debug', P(E, 'shogo22beta', 'server.dll'))),
    dict(name='d3d.ren', tier='engine', path=P(A, 'b2.1', 'd3d.ren'), siblings={
        'b2.0': P(A, 'b2.0', 'd3d.ren'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'd3d.ren'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'd3d.ren'), 'b1.0': P(A, 'b1.0', 'd3d.ren'),
        'b2_demo': P(E, 'b2demo', 'Game', 'd3d.ren'), 'os_ltdev': P(E, 'os_ltdev', 'image', 'd3dRender.dll')}),
    dict(name='soft.ren', tier='engine', path=P(A, 'b2.1', 'soft.ren'), siblings={
        'b2.0': P(A, 'b2.0', 'soft.ren'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'soft.ren'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'soft.ren'), 'b1.0': P(A, 'b1.0', 'soft.ren'),
        'b2_demo': P(E, 'b2demo', 'Game', 'soft.ren'), 'softdib_b2src': P(A, 'blood2src', 'softdib.ren')}),
    dict(name='softsnd.dll', tier='engine', path=P(A, 'b2.1', 'softsnd.dll'), siblings={
        'b2.0': P(A, 'b2.0', 'softsnd.dll'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'SoftSnd.dll'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'SoftSnd.dll'), 'b1.0': P(A, 'b1.0', 'softsnd.dll'),
        'b2_demo': P(E, 'b2demo', 'Game', 'softsnd.dll')},
        debug=('os_ltdev_debug', P(E, 'os_ltdev', 'image', 'softsound.dll'))),
    dict(name='ima.dll', tier='engine', path=P(A, 'b2.1', 'ima.dll'), siblings={
        'b2.0': P(A, 'b2.0', 'ima.dll'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'ima.dll'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'ima.dll'), 'b1.0': P(A, 'b1.0', 'ima.dll'),
        'b2_demo': P(E, 'b2demo', 'Game', 'ima.dll')},
        debug=('os_ltdev_debug', P(E, 'os_ltdev', 'image', 'ima.dll'))),
    dict(name='DE_Msg.dll', tier='engine', path=P(A, 'b2.1', 'DE_Msg.dll'), siblings={
        'b2.0': P(A, 'b2.0', 'DE_Msg.dll'), 'sdk24.2a': P(E, 'ltsdk242', 'data', 'core', 'DE_Msg.dll'),
        'shogo_demo2.1': P(E, 'shogodemo21', 'Game', 'DE_Msg.dll'), 'b1.0': P(A, 'b1.0', 'DE_Msg.dll'),
        'b2_demo': P(E, 'b2demo', 'Game', 'DE_Msg.dll'), 'os_ltdev': P(E, 'os_ltdev', 'image', 'DE_Msg.dll')}),
    dict(name='Blood2.exe', tier='launcher', path=P(A, 'b2.1', 'Blood2.exe'), siblings={
        'b2.0': P(A, 'b2.0', 'Blood2.exe'), 'b1.0': P(A, 'b1.0', 'Blood2.exe'),
        'nm': P(A, 'b2.1_nightmares', 'BLOOD2.EXE'), 'b2_demo': P(E, 'b2demo', 'Game', 'B2Demo.exe')}),
    dict(name='Blood2.exe (NM)', tier='launcher', path=P(A, 'b2.1_nightmares', 'BLOOD2.EXE'), siblings={
        'b2.0': P(A, 'b2.0', 'Blood2.exe'), 'b1.0': P(A, 'b1.0', 'Blood2.exe')}),
    dict(name='Launch.dll', tier='launcher', path=P(A, 'b2.1', 'Launch.dll'), siblings={
        'b2.0': P(A, 'b2.0', 'Launch.dll'), 'b1.0': P(A, 'b1.0', 'Launch.dll')}),
    dict(name='AutoRun.exe', tier='launcher', path=P(A, 'b2.1', 'AutoRun.exe'), siblings={
        'b2.0': P(A, 'b2.0', 'AutoRun.exe'), 'b1.0': P(A, 'b1.0', 'AutoRun.exe')}),
]
XMODULE = ['Client.exe', 'Server.dll', 'd3d.ren', 'soft.ren']     # cross-module identity among these

EXTRACT = [  # (archive under assets/, inner archive or None, destination under build/engine_evidence, patterns)
    (P(A, 'external', 'lithtech_ftp_dump', 'LithTech FTP Dump.7z'), None, P(E, 'ftp'), ['ltsdk242.zip', 'os_ltdev.zip']),
    (P(E, 'ftp', 'ltsdk242.zip'), None, P(E, 'ltsdk242'), []),
    (P(E, 'ftp', 'os_ltdev.zip'), None, P(E, 'os_ltdev'), []),
    (P(A, 'external', 'shogo_datadungeon', '22-beta.zip'), None, P(E, 'shogo22beta'), []),
    (P(A, 'external', 'shogo_datadungeon', 'shogodemo21.zip'), None, P(E, 'shogodemo21'),
     ['Game\\*.exe', 'Game\\*.dll', 'Game\\*.ren', 'Game\\*.DLL']),
    (P(A, 'external', 'blood2_demo_ia', 'B2Demo.zip'), None, P(E, 'b2demo'),
     ['Game\\*.exe', 'Game\\*.dll', 'Game\\*.ren', 'Game\\*.DLL', 'Game\\*.EXE']),
]

LIBS = ['VC/LIB/LIBCMT.LIB', 'VC/LIB/LIBC.LIB', 'VC/MFC/LIB/NAFXCW.LIB',
        'VC/LIB/LIBCMTD.LIB', 'VC/LIB/LIBCD.LIB', 'VC/MFC/LIB/NAFXCWD.LIB']
LIB_TCS = ['msvc5_sp3', 'msvc5_rtm']
FP_LIBS = [P(A, 'blood2src', 'Misc', n) for n in ('StdLith.lib', 'LTGUIMgr.lib', 'BareList.lib', 'GameSpyMgr.lib')]
APPHEADERS = P(A, 'blood2src', 'AppHeaders')
IF_HEADERS = [P(APPHEADERS, n) for n in ('CSBase.h', 'client_de.h', 'server_de.h', 'common_de.h', 'physics_lt.h',
                                         'lmessage.h', 'dstream.h', 'basedefs_de.h', 'SpriteControl.h')] + \
             [P(A, 'blood2src', 'Misc', 'server_interface.h')]
# interface classes implemented by the engine (game-side interfaces such as CServerShellDE are called, not implemented)
ENGINE_IFACES = ['CSBase', 'ClientDE', 'ServerDE', 'CommonLT', 'PhysicsLT', 'CPhysicsLT', 'LMessage', 'DStream',
                 'ServerInterface', 'SpriteControl', 'ConParse', 'NetSession']

QUAL_RE = re.compile(r'^(~?[A-Za-z_]\w*)::(~?[A-Za-z_]\w*)')


# ----------------------------------------------------------------------------------------------
# extraction

def ensure_extracted():
    for arc, inner, dst, pats in EXTRACT:
        if os.path.isdir(dst) and os.listdir(dst):
            continue
        if not os.path.exists(arc):
            print('missing evidence archive', arc); continue
        os.makedirs(dst, exist_ok=True)
        subprocess.run([SEVENZIP, 'x', '-y', '-o' + dst, arc] + pats, capture_output=True, check=True)


# ----------------------------------------------------------------------------------------------
# library identification (objmatch logic, function granularity, cached)

def sha256(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()


def libmatch(img, path, use_cache=True):
    """[(rva, size, lib, member, func, n_hits, first_party)] for library functions located in .text."""
    import objmatch, coff
    os.makedirs(P(CACHE, 'libmatch'), exist_ok=True)
    cf = P(CACHE, 'libmatch', sha256(path)[:24] + '.json')
    if use_cache and os.path.exists(cf):
        return [tuple(x) for x in json.load(open(cf))]
    text = img.mem[img.text_start:img.text_end]
    libs = []
    for tc in LIB_TCS:
        libs += [(os.path.join('C:\\tools', tc, *l.split('/')), False) for l in LIBS]
    libs += [(l, True) for l in FP_LIBS]
    out = []
    seen = set()
    for lib, fp in libs:
        if not os.path.exists(lib):
            continue
        for lname, member, body in objmatch.load_inputs([lib]):
            o = coff.CoffObj(body)
            if o.is_import:
                continue
            for i, sname, funcs, data, mask in objmatch.patterns(o):
                if len(data) < 16:
                    continue
                hits = objmatch.find_all(text, data, mask)
                if hits:
                    for fn, s0, e0 in (funcs or [('%s#sec%d' % (member, i + 1), 0, len(data))]):
                        key = (hits[0] + s0, fn)
                        if key in seen:
                            continue
                        seen.add(key)
                        out.append((img.text_start + hits[0] + s0, e0 - s0, lname, member, fn, len(hits), fp))
                    continue
                for fn, s0, e0 in funcs:
                    if e0 - s0 < 16:
                        continue
                    h = objmatch.find_all(text, data[s0:e0], mask[s0:e0])
                    if h:
                        key = (h[0], fn)
                        if key in seen:
                            continue
                        seen.add(key)
                        out.append((img.text_start + h[0], e0 - s0, lname, member, fn, len(h), fp))
    json.dump(out, open(cf, 'w'))
    return out


# ----------------------------------------------------------------------------------------------
# AppHeaders interface layouts

def _strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    s = re.sub(r'//[^\n]*', ' ', s)
    return s


def parse_classes(paths):
    """{class: {'base', 'virtuals': [(name, sig)], 'members': [(name, kind)]}} from C++ headers.
    Handles: pure/impl virtuals, inline bodies, function-pointer members, access labels; ignores
    preprocessor lines (the engine interfaces contain no conditional members)."""
    classes = {}
    for p in paths:
        if not os.path.exists(p):
            continue
        src = _strip_comments(open(p, encoding='latin-1').read())
        src = '\n'.join(l for l in src.split('\n') if not l.strip().startswith('#'))
        for m in re.finditer(r'\bclass\s+(\w+)\s*(?::\s*public\s+(\w+))?\s*\{', src):
            name, base = m.group(1), m.group(2)
            i, depth = m.end(), 1
            body_start = i
            while i < len(src) and depth:
                if src[i] == '{':
                    depth += 1
                elif src[i] == '}':
                    depth -= 1
                i += 1
            body = src[body_start:i - 1]
            # split into top-level statements; drop inline bodies
            stmts, cur, d = [], [], 0
            for ch in body:
                if ch == '{':
                    if d == 0:
                        stmts.append(''.join(cur)); cur = []
                    d += 1; continue
                if ch == '}':
                    d -= 1; continue
                if d:
                    continue
                if ch == ';':
                    stmts.append(''.join(cur)); cur = []
                else:
                    cur.append(ch)
            virtuals, members = [], []
            for st in stmts:
                st = re.sub(r'\b(public|protected|private)\s*:', ' ', st)
                st = ' '.join(st.split())
                if not st or st.startswith('friend') or st.startswith('typedef') or st.startswith('static ') \
                        or st.startswith('enum') or st.startswith('class ') or st.startswith('struct ') and '(' not in st:
                    continue
                fp = re.search(r'\(\s*\*\s*(\w+)\s*\)\s*\(', st)
                if 'virtual' in st.split('(')[0]:
                    mm = re.search(r'(~?\w+)\s*\(', st)
                    if mm:
                        sig = re.sub(r'\s+', '', st[mm.end():].split(')')[0])
                        virtuals.append((mm.group(1), sig))
                elif fp:
                    members.append((fp.group(1), 'fnptr'))
                elif '(' in st:
                    continue                    # non-virtual method / ctor
                else:
                    mm = re.search(r'(\w+)\s*(\[[^\]]*\])?\s*$', st)
                    if mm:
                        typ = st[:mm.start()].strip()
                        members.append((mm.group(1), 'ptr' if '*' in typ else 'data:' + typ))
            if name not in classes or len(virtuals) + len(members) > len(classes[name]['virtuals']) + len(classes[name]['members']):
                classes[name] = {'base': base, 'virtuals': virtuals, 'members': members, 'header': os.path.basename(p)}
    return classes


DATA_SIZES = {'DDWORD': 4, 'DBOOL': 4, 'int': 4, 'float': 4, 'DFLOAT': 4, 'long': 4, 'unsigned long': 4,
              'ClientServerType': 4, 'HOBJECT': 4, 'DRESULT': 4}


def class_layout(classes, name):
    """(vtable [(slot_name, declaring_class)], {offset: (member, declaring_class)}, has_vptr)."""
    c = classes[name]
    if c['base'] and c['base'] in classes:
        vt, mem, end, vptr = class_layout(classes, c['base'])
        vt, mem = list(vt), dict(mem)
    else:
        vt, mem, end, vptr = [], {}, 0, False
    for vn, sig in c['virtuals']:
        idx = next((k for k, (n, s, dc) in enumerate(vt) if n == vn and s == sig), None)
        if idx is None:
            vt.append((vn, sig, name))
    if vt and not vptr:
        vptr = True
        end = max(end, 4)
    off = end
    for mn, kind in c['members']:
        if kind in ('fnptr', 'ptr'):
            sz = 4
        else:
            sz = DATA_SIZES.get(kind[5:])
            if sz is None:
                break                           # unknown size: stop laying out
        mem[off] = (mn, name)
        off += sz
    return vt, mem, off, vptr


def _align(points, layout, strnames):
    """points: [(pos, fn)]; layout: {offset: name}; strnames: fn -> set(method names).
    Returns best (shift, matches, conflicts) with pos - shift = layout offset."""
    by_name = collections.defaultdict(list)
    for off, nm in layout.items():
        by_name[nm].append(off)
    cands = collections.Counter()
    for pos, fn in points:
        for nm in strnames.get(fn, ()):
            for off in by_name.get(nm, ()):
                cands[pos - off] += 1
    best = None
    for shift, _ in cands.most_common(8):
        mt = cf = 0
        for pos, fn in points:
            nm = layout.get(pos - shift)
            if nm is None:
                continue
            sn = strnames.get(fn)
            if sn:
                if nm in sn:
                    mt += 1
                else:
                    cf += 1
        if best is None or (mt - cf) > (best[1] - best[2]):
            best = (shift, mt, cf)
    return best


# ----------------------------------------------------------------------------------------------
# per-image analysis

DX_GUIDS = None


def dx_guids():
    global DX_GUIDS
    if DX_GUIDS is None:
        DX_GUIDS = {}
        inc = r'C:\tools\dx6sdk\INCLUDE'
        if os.path.isdir(inc):
            for fn in os.listdir(inc):
                if not fn.upper().endswith('.H'):
                    continue
                for m in re.finditer(r'DEFINE_GUID\(\s*(\w+)\s*,\s*([^)]*)\)', open(P(inc, fn), encoding='latin-1').read()):
                    try:
                        v = [int(x.strip().rstrip('lLuU'), 0) for x in m.group(2).split(',')]
                        b = struct.pack('<IHH8B', *v)
                        DX_GUIDS[b] = m.group(1)
                    except Exception:
                        pass
    return DX_GUIDS


PLATFORM_DLL = {
    'ddraw.dll': 'ddraw_d3d', 'dinput.dll': 'dinput', 'dplayx.dll': 'dplay', 'dplay.dll': 'dplay',
    'wsock32.dll': 'winsock', 'ws2_32.dll': 'winsock', 'dsound.dll': 'dsound', 'mss32.dll': 'miles',
    'winmm.dll': 'winmm', 'user32.dll': 'win32_ui', 'gdi32.dll': 'win32_ui', 'comctl32.dll': 'win32_ui',
    'comdlg32.dll': 'win32_ui', 'shell32.dll': 'win32_ui', 'advapi32.dll': 'win32_registry',
    'ole32.dll': 'com', 'oleaut32.dll': 'com', 'smackw32.dll': 'smacker', 'imusic25.dll': 'ima_imusic',
    'version.dll': 'win32_sys', 'dsetup.dll': 'dx_setup',
}
FILE_APIS = re.compile(r'kernel32\.dll!(CreateFile|ReadFile|WriteFile|SetFilePointer|GetFileSize|FindFirstFile|'
                       r'FindNextFile|FindClose|DeleteFile|CreateDirectory|RemoveDirectory|GetFileAttributes|'
                       r'CopyFile|MoveFile|GetCurrentDirectory|SetCurrentDirectory|_l|GetFullPathName)')
GUID_CAT = [(re.compile(r'IID_IDirectDraw|IID_IDirect3D|IID_IDirectDrawSurface|IID_IDirectDrawPalette|IID_IDirectDrawClipper|IID_IDirect3DRGBDevice|IID_IDirect3DHALDevice|IID_IDirect3DMMXDevice|IID_IDirect3DRampDevice|IID_IDirect3DRefDevice|IID_IDirect3DTexture|IID_IDirect3DViewport|IID_IDirect3DMaterial|IID_IDirect3DExecuteBuffer|IID_IDirect3DLight'), 'ddraw_d3d'),
            (re.compile(r'GUID_(SysMouse|SysKeyboard|Joystick|XAxis|YAxis|ZAxis|RxAxis|RyAxis|RzAxis|Slider|Button|Key|POV)|IID_IDirectInput'), 'dinput'),
            (re.compile(r'IID_IDirectPlay|DPSPGUID|DPAID|IID_IDirectPlayLobby|CLSID_DirectPlay'), 'dplay'),
            (re.compile(r'IID_IDirectSound|CLSID_DirectSound'), 'dsound'),
            (re.compile(r'IID_IDirectMusic|CLSID_DirectMusic|GUID_.*Music'), 'dmusic')]
PLATFORM_STR = re.compile(r'(DirectDraw|Direct3D|DDERR_|D3DERR|DirectInput|DIERR_|DirectPlay|DPERR_|DirectSound|DSERR_|'
                          r'Miles|AIL_|wsock|WSA|socket|joystick|window class|CreateWindow|D3D|DDSCAPS)', re.I)
SEM_HINTS = [('world', re.compile(r'world|\bbsp\b|portal|\bpoly|leaf|lightmap|vis', re.I)),
             ('model', re.compile(r'model|\.abc\b|anim|node|keyframe', re.I)),
             ('texture_sprite', re.compile(r'\.dtx\b|\.spr\b|texture|sprite|surface', re.I)),
             ('sound', re.compile(r'sound|\.wav\b|music|song', re.I)),
             ('resource_rez', re.compile(r'\.rez\b|rezmgr|resource|filemgr|\bfile\b', re.I)),
             ('console_config', re.compile(r'console|\.cfg\b|cvar|convar|command', re.I)),
             ('net_protocol', re.compile(r'packet|message|\bmsg|client|server|session|netmgr|protocol', re.I)),
             ('object_physics', re.compile(r'object|physics|collision|velocity|attachment|move', re.I))]


class Mod:
    def __init__(self, path, label=None):
        self.path = path
        self.label = label or os.path.basename(path)
        self.img = X.PEImg(path)
        self.bodies, self.d = X.discover(self.img)
        self.starts = sorted(self.bodies)
        img = self.img
        self.hash, self.raw = {}, {}
        self.by_hash = collections.defaultdict(list)
        for s, f in self.bodies.items():
            mb = X.masked_bytes(img, f)
            h = hashlib.sha1(mb).hexdigest()[:20]
            self.hash[s] = h
            self.by_hash[h].append(s)
        # thunks / aliases
        self.thunk = {}
        for s, f in self.bodies.items():
            if f.iat_jump and len(f.insns) == 1:
                self.thunk[s] = f.iat_jump
        self.alias = {}
        for s, f in self.bodies.items():
            if len(f.insns) == 1:
                ins = f.insns[s]
                if ins.kind == 'jmp' and img.is_text(ins.target) and ins.target in self.bodies:
                    self.alias[s] = ins.target
        # strings and GUIDs referenced
        self.strings = {}
        self.guids = {}
        g = dx_guids()
        for s, f in self.bodies.items():
            sl = []
            gl = []
            for r in sorted(f.data_refs):
                st = img.cstring(r)
                if st is not None:
                    sl.append((r, st))
                gb = bytes(img.mem[r:r + 16])
                if gb in g:
                    gl.append(g[gb])
            self.strings[s] = sl
            self.guids[s] = gl
        self.str_users = collections.defaultdict(set)
        for s, sl in self.strings.items():
            for r, st in sl:
                self.str_users[st].add(s)

    def resolve(self, t):
        seen = 0
        while t in self.alias and seen < 4:
            t = self.alias[t]; seen += 1
        return t

    def callees(self, s):
        out = []
        f = self.bodies[s]
        for a in sorted(f.insns):
            ins = f.insns[a]
            if ins.kind == 'call' and ins.target in self.bodies:
                out.append(self.resolve(ins.target))
        return out

    def imports_of(self, s):
        f = self.bodies[s]
        imps = set(f.imports)
        for t in f.calls:
            t = self.resolve(t)
            if t in self.thunk:
                imps.add(self.thunk[t])
        for t in f.tailjmps:
            if t in self.thunk:
                imps.add(self.thunk[t])
        return imps


def platform_cats(imps, guids, strings):
    cats = set()
    for i in imps:
        dll = i.split('!')[0]
        c = PLATFORM_DLL.get(dll)
        if c:
            cats.add(c)
        elif dll == 'kernel32.dll' and FILE_APIS.match(i):
            cats.add('win32_file')
    for gname in guids:
        for rx, c in GUID_CAT:
            if rx.search(gname):
                cats.add(c)
    return cats


# ----------------------------------------------------------------------------------------------
# naming

CONF_RANK = {'high': 3, 'medium': 2, 'low': 1}


def add_name(rec, name, source, confidence, detail, original_symbol=False):
    for n in rec['names']:
        if n['name'] == name and n['source'] == source:
            return
    rec['names'].append({'name': name, 'source': source, 'confidence': confidence,
                         'original_symbol': original_symbol, 'detail': detail})


def curated_library_attributions(module, recs, lib_starts):
    """Apply reviewed, per-function library matches with verified relocation evidence."""
    path = P(ROOT, 'analysis', 'library_attributions.json')
    if not os.path.exists(path):
        return
    rows = json.load(open(path, encoding='utf-8'))
    for row in rows:
        if row['module'] != module:
            continue
        start = int(row['rva'], 16)
        rec = recs.get(start)
        if rec is None or rec['size'] != row['size']:
            raise ValueError('curated library attribution does not match discovered function %s:%s'
                             % (module, row['rva']))
        if rec['state'] == 'FIRST_PARTY_LIBRARY':
            raise ValueError('curated third-party attribution conflicts with first-party library match %s:%s'
                             % (module, row['rva']))
        detail = '%s:%s (%s)' % (row['library'], row['member'], row['match_quality'])
        if row.get('evidence'):
            detail += '; ' + '; '.join(row['evidence'])
        rec['state'] = 'THIRD_PARTY_EXTERNAL'
        rec['library_match'] = {k: row[k] for k in ('library', 'member', 'symbol', 'match_quality', 'evidence')
                                if k in row}
        rec['notes'].append('reviewed library attribution: ' + detail)
        name = row.get('symbol') or row.get('fragment', 'library code fragment')
        add_name(rec, name, 'library_symbol', row.get('confidence', 'high'), detail,
                 row.get('symbol') is not None and row.get('symbol_unambiguous', True))
        lib_starts.add(start)


def qualified_names(mod, s):
    out = []
    for r, st in mod.strings[s]:
        m = QUAL_RE.match(st)
        if m:
            out.append((m.group(1), m.group(2), r, st))
    return out


def interface_names(mod, recs, classes, log):
    """Vtable slots and function-pointer members of the engine interfaces, aligned by string names."""
    img = mod.img
    strnames = collections.defaultdict(set)
    for s in mod.bodies:
        for cls, meth, r, st in qualified_names(mod, s):
            strnames[s].add(meth)
    # point sets: data runs of consecutive pointers to function starts; per-function store groups
    starts = set(mod.bodies)
    runs, cur = [], []
    for name, s0, e0, ch in img.sections:
        if ch & 0x20 or name in ('.rsrc', '.reloc'):
            continue
        for r in range(s0, min(e0, len(img.mem)) - 3, 4):
            if img.has_relocs and r not in img.relocs:
                v = None
            else:
                v = (img.dword(r) - img.base) & 0xFFFFFFFF
            if v in starts:
                v = mod.resolve(v)
                if cur and cur[-1][0] == r - 4:
                    cur.append((r, v))
                else:
                    if len(cur) >= 3:
                        runs.append(('data', cur[0][0], cur))
                    cur = [(r, v)]
            else:
                if len(cur) >= 3:
                    runs.append(('data', cur[0][0], cur))
                cur = []
    if len(cur) >= 3:
        runs.append(('data', cur[0][0], cur))
    for s, f in mod.bodies.items():
        pts = []
        for a, ins in f.insns.items():
            if ins.mnem == 'mov' and ins.imms and ins.disps:
                for off, v in ins.imms:
                    t = (v - img.base) & 0xFFFFFFFF
                    if t in starts and (not img.has_relocs or a + off in img.relocs):
                        pts.append((ins.disps[0][1], mod.resolve(t)))
        if len(pts) >= 4:
            runs.append(('stores', s, pts))
    found = []
    for cname in ENGINE_IFACES:
        if cname not in classes:
            continue
        vt, mem, end, vptr = class_layout(classes, cname)
        layouts = []
        if len(vt) >= 3:
            layouts.append(('vtable', {4 * k: n for k, (n, sig, dc) in enumerate(vt)},
                            {4 * k: dc for k, (n, sig, dc) in enumerate(vt)}))
        fm = {o: n for o, (n, dc) in mem.items()}
        if len(fm) >= 3:
            layouts.append(('fnptr', fm, {o: dc for o, (n, dc) in mem.items()}))
        for kind, lay, decl in layouts:
            for rk, rstart, pts in runs:
                if kind == 'vtable' and rk != 'data':
                    continue
                al = _align(pts, lay, strnames)
                if not al:
                    continue
                shift, mt, cf = al
                if mt >= 3 and mt >= 2 * cf:
                    found.append((mt - cf, mt, cf, cname, kind, lay, decl, rk, rstart, pts, shift))
    # keep best class per (run, position); larger classes first on ties
    found.sort(key=lambda x: (-x[0], -len(x[5])))
    claimed = {}
    for score, mt, cf, cname, kind, lay, decl, rk, rstart, pts, shift in found:
        conf = 'high' if mt >= 5 and cf * 5 <= mt else 'medium'
        slots = [(pos, fn, lay[pos - shift], decl[pos - shift]) for pos, fn in pts if (pos - shift) in lay]
        # name only the parts (declaring classes) of the layout that string names corroborate:
        # a vtable whose CSBase prefix agrees says nothing about the derived part
        seg = collections.Counter(dc for pos, fn, nm, dc in slots if nm in strnames.get(fn, ()))
        dropped = sorted(set(dc for pos, fn, nm, dc in slots if not seg[dc]))
        slots = [x for x in slots if seg[x[3]]]
        if not slots:
            continue
        new = [(pos, fn, nm, dc) for pos, fn, nm, dc in slots if (rk, rstart, pos) not in claimed]
        if len(new) < len(slots) / 2:
            continue

        # local corroboration: a slot is named only between agreeing anchors (no conflicting slot in
        # between) or within 3 slots of one -- header revisions shift parts of a layout
        new.sort()
        flag = [1 if nm in strnames.get(fn, ()) else (-1 if strnames.get(fn) else 0) for pos, fn, nm, dc in new]
        keep = {}
        for i in range(len(new)):
            if flag[i] == 1:
                keep[i] = 'high'; continue
            if flag[i] == -1:
                continue
            lo = next((j for j in range(i - 1, -1, -1) if flag[j] != 0), None)
            hi = next((j for j in range(i + 1, len(new)) if flag[j] != 0), None)
            l_ok = lo is not None and flag[lo] == 1
            h_ok = hi is not None and flag[hi] == 1
            if l_ok and h_ok:
                keep[i] = 'high' if hi - lo <= 8 else 'medium'
            elif (l_ok and i - lo <= 3) or (h_ok and hi - i <= 3):
                keep[i] = 'medium' if (l_ok and hi is None) or (h_ok and lo is None) else 'low'
        # complete vtable: every slot of the corroborated classes is present, alignment strong ->
        # also name uncorroborated slots (medium); string disagreements are kept as low (copy-pasted
        # error strings exist, e.g. two CSBase readers both report 'CSBase::ReadFromMessageWord')
        segs = set(dc for (pos, fn, nm, dc) in new)
        need = set(o for o, dc in decl.items() if dc in segs)
        have = set(pos - shift for (pos, fn, nm, dc) in new)
        if kind == 'vtable' and need <= have and mt >= 5 and cf * 5 <= mt:
            for i in range(len(new)):
                if i not in keep:
                    keep[i] = 'medium' if flag[i] == 0 else 'low'
        new = [(x, keep[i]) for i, x in enumerate(new) if i in keep]
        log.append('%s %s %s @%s %x: shift %x, %d slots named (of %d aligned), %d string-name agreements, %d conflicts%s'
                   % (mod.label, cname, kind, rk, rstart, shift, len(new), len(slots), mt, cf,
                      '; uncorroborated parts not named: ' + ','.join(dropped) if dropped else ''))
        uses = collections.Counter(fn for (pos, fn, nm, dc), k in new)
        for (pos, fn, nm, dc), local in new:
            claimed[(rk, rstart, pos)] = cname
            c = min(conf, local, key=lambda x: CONF_RANK[x]) if uses[fn] == 1 else 'low'
            src = 'appheaders_vtable_slot' if kind == 'vtable' else 'appheaders_fnptr_member'
            where = ('vtable %s+0x%x slot %d' % (('rdata' if rk == 'data' else 'stores'), rstart, (pos - shift) // 4)) \
                if kind == 'vtable' else ('%s member +0x%x (%s %x)' % (cname, pos - shift, 'stored by function' if rk == 'stores' else 'static table', rstart))
            add_name(recs[fn], '%s::%s' % (dc, nm), src, c,
                     '%s; implements %s::%s per AppHeaders/%s; class alignment anchored by %d string names (%d conflicts)%s'
                     % (where, dc, nm, classes[dc]['header'], mt, cf,
                        '' if uses[fn] == 1 else '; function shared by %d slots' % uses[fn]))


def command_tables(mod, recs, jtab, log):
    """Tables of {char *name, handler, ...} in data (console commands): handler named after the
    original command string (descriptive name, ours); Jupiter table entries with the same string
    give a later-generation handler-name hypothesis."""
    img = mod.img
    starts = set(mod.bodies)

    def entry(q):
        v, f = img.dword(q), img.dword(q + 4)
        if v is None or f is None:
            return None
        r = (v - img.base) & 0xFFFFFFFF
        if img.is_text(r) or (img.has_relocs and q not in img.relocs):
            return None
        st = img.cstring(r, 64)
        fn = (f - img.base) & 0xFFFFFFFF
        if st and fn in starts and re.match(r'^[A-Za-z_][\w-]*$', st):
            return st, mod.resolve(fn)
        return None
    for name, s0, e0, ch in img.sections:
        if ch & 0x20 or name in ('.rsrc', '.reloc'):
            continue
        r = s0
        while r < e0 - 32:
            best = None
            for stride in (8, 12, 16):
                run, q = [], r
                while q < e0 - 8:
                    e = entry(q)
                    if not e:
                        break
                    run.append(e); q += stride
                if len(run) >= 5 and (best is None or len(run) > len(best[1])):
                    best = (stride, run, q)
            if best:
                stride, run, q = best
                log.append('%s: command table @0x%x, %d entries (stride %d)' % (mod.label, r, len(run), stride))
                for st, fn in run:
                    add_name(recs[fn], '[concmd] %s' % st, 'command_table', 'high',
                             'handler of console command "%s" (table @0x%x, stride %d); descriptive name, ours' % (st, r, stride))
                    for jf, jn in jtab.get(st, ())[:2]:
                        add_name(recs[fn], jn, 'sibling_source_jupiter', 'low',
                                 'SIBLING_SOURCE_GUIDED (Jupiter, later generation): %s registers command "%s" with '
                                 'handler %s; name hypothesis only' % (jf, st, jn))
                r = q
            else:
                r += 4


def string_names(mod, recs):
    qual_users = collections.defaultdict(set)
    for s in mod.bodies:
        for cls, meth, r, st in qualified_names(mod, s):
            qual_users['%s::%s' % (cls, meth)].add(s)
    for s in mod.bodies:
        q = qualified_names(mod, s)
        distinct = sorted(set('%s::%s' % (c, m) for c, m, r, st in q))
        for nm in distinct:
            users = qual_users[nm]
            if len(distinct) == 1 and len(users) == 1:
                c = 'high'
            elif len(distinct) == 1 or len(users) == 1:
                c = 'medium'
            else:
                c = 'low'
            st = next(st for cc, m, r, st in q if '%s::%s' % (cc, m) == nm)
            add_name(recs[s], nm, 'string_ref', c,
                     'references original string %r; %d function(s) reference it; this function references %d '
                     'qualified-name string(s)' % (st[:80], len(users), len(distinct)))


# ----------------------------------------------------------------------------------------------
# Jupiter (later-generation) source: string-literal index (evidence only, provenance unclear)

JUPITER = P(A, 'external', 'jupiter_jsj2008')
JUP_DIRS = ['runtime', 'libs']
CTRL = {'if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof', 'else', 'do'}


def _c_literals(src):
    """[(literal_text, enclosing_function_or_None)] -- tiny C++ scanner (comments, chars, strings,
    brace scopes; a '{' whose header contains '(' opens a function scope)."""
    out, stack, i, n = [], [], 0, len(src)
    hdr_start = 0
    while i < n:
        c = src[i]
        if src.startswith('//', i):
            j = src.find('\n', i); i = n if j < 0 else j; continue
        if src.startswith('/*', i):
            j = src.find('*/', i + 2); i = n if j < 0 else j + 2; continue
        if c == "'":
            j = i + 1
            while j < n and src[j] != "'":
                j += 2 if src[j] == '\\' else 1
            i = j + 1; continue
        if c == '"':
            j, buf = i + 1, []
            while j < n and src[j] != '"':
                if src[j] == '\\' and j + 1 < n:
                    e = src[j + 1]
                    buf.append({'n': '\n', 't': '\t', 'r': '\r', '\\': '\\', '"': '"', "'": "'", '0': '\0'}.get(e, '\\' + e))
                    j += 2
                else:
                    buf.append(src[j]); j += 1
            fn = next((s[1] for s in reversed(stack) if s[0] == 'f'), None)
            out.append((''.join(buf), fn, src[j + 1:j + 64]))
            i = j + 1; continue
        if c == '#' and (i == 0 or src[i - 1] == '\n'):
            j = src.find('\n', i)
            while j > 0 and src[j - 1] == '\\':
                j = src.find('\n', j + 1)
            i = n if j < 0 else j; hdr_start = i; continue
        if c == '{':
            hdr = src[hdr_start:i]
            m = re.search(r'([~\w:]+)\s*\([^;{}]*\)\s*(const\s*)?(:[^{;]*)?$', hdr.strip(), re.S)
            if m and m.group(1).split('::')[-1] not in CTRL and not any(s[0] == 'f' for s in stack):
                stack.append(('f', m.group(1)))
            else:
                stack.append(('s', None))
            hdr_start = i + 1
        elif c == '}':
            if stack:
                stack.pop()
            hdr_start = i + 1
        elif c == ';':
            hdr_start = i + 1
        i += 1
    return out


def jupiter_index():
    """({literal: [(relative_file, function_or_None)]}, {literal: [(file, handler)]}) over runtime/ and libs/;
    the second index holds table entries of the form {"name", handler, ...} (cached)."""
    cf = P(CACHE, 'jupiter_literals2.json')
    if os.path.exists(cf):
        a, b = json.load(open(cf))
        return ({k: [tuple(x) for x in v] for k, v in a.items()}, {k: [tuple(x) for x in v] for k, v in b.items()})
    idx = collections.defaultdict(list)
    tab = collections.defaultdict(list)
    if os.path.isdir(JUPITER):
        for d in JUP_DIRS:
            for dp, dns, fns in os.walk(P(JUPITER, d)):
                for fn in fns:
                    if not re.search(r'\.(cpp|c|h|hpp|inl)$', fn, re.I):
                        continue
                    p = P(dp, fn)
                    rel = os.path.relpath(p, JUPITER).replace('\\', '/')
                    try:
                        src = open(p, encoding='latin-1').read()
                    except OSError:
                        continue
                    for lit, func, follow in _c_literals(src):
                        mt = re.match(r'\s*,\s*&?([A-Za-z_]\w*)\s*[,}]', follow)
                        if mt and func is None and mt.group(1) not in ('NULL', 'TRUE', 'FALSE', 'true', 'false'):
                            if (rel, mt.group(1)) not in tab[lit]:
                                tab[lit].append((rel, mt.group(1)))
                        if len(lit) >= 5 and sum(ch.isalpha() for ch in lit) >= 4:
                            if (rel, func) not in idx[lit]:
                                idx[lit].append((rel, func))
    os.makedirs(CACHE, exist_ok=True)
    json.dump([idx, tab], open(cf, 'w'))
    return dict(idx), dict(tab)


def jupiter_evidence(mod, recs, lib_starts, jidx):
    """Release strings that occur verbatim as literals in Jupiter source -> file / function hypotheses."""
    for s in mod.starts:
        if s in lib_starts:
            continue
        hits = []
        for r, st in mod.strings[s]:
            locs = jidx.get(st)
            if not locs or len(set(f for f, fn in locs)) > 2 or len(mod.str_users[st]) > 3:
                continue
            hits.append((st, locs))
        if not hits:
            continue
        files = collections.Counter()
        funcs = collections.Counter()
        for st, locs in hits:
            for f in set(f for f, fn in locs):
                files[f] += 1
            fset = set((f, fn) for f, fn in locs if fn)
            if len(fset) == 1:
                funcs[next(iter(fset))] += 1
        f, nf = files.most_common(1)[0]
        recs[s]['sibling_source'] = {
            'class': 'SIBLING_SOURCE_GUIDED (Jupiter, later generation; provenance unclear)',
            'file': f, 'n_strings': nf, 'strings': [h[0][:60] for h in hits[:5]],
            'confidence': 'medium' if nf >= 2 else 'low'}
        if funcs:
            (jf, jfn), k = funcs.most_common(1)[0]
            add_name(recs[s], jfn, 'sibling_source_jupiter', 'medium' if k >= 2 else 'low',
                     'SIBLING_SOURCE_GUIDED (Jupiter, later generation): %d referenced string(s) occur verbatim only in '
                     '%s %s(); name hypothesis, not the LithTech 1.x symbol' % (k, jf, jfn))


# ----------------------------------------------------------------------------------------------
# debug sibling matching

PATH_RE = re.compile(r'([A-Za-z]:)?[\\/]?([\w .-]+[\\/])+[\w .-]+\.(cpp|c|h|hpp|inl)$', re.I)


def debug_sibling_match(rel, dbg, recs, lib_rel, lib_dbg, log, key, dbg_recs, dfile_given=None):
    """Match functions of a release module to a debug sibling (or to another release module built
    from the same sources with different options) using structural signals.
    Returns {rel_start: (dbg_start, confidence, reason)} and per-debug-function source files."""
    # source file attribution in the debug build
    dfile = {}
    for s in dbg.bodies:
        files = [st for r, st in dbg.strings[s] if PATH_RE.match(st)]
        if files:
            dfile[s] = collections.Counter(files).most_common(1)[0][0]
    if dfile_given is not None:
        dfile = {s: v[0] for s, v in dfile_given.items() if v[1] == 'assert_path'}
    # contiguity: fill debug functions between two functions of the same .cpp (header-attributed
    # functions = out-of-line inline/template code, which neither breaks nor extends a run)
    ds = dbg.starts
    dfile_fill = dict((s, (f, 'assert_path')) for s, f in dfile.items())
    last = None
    for k, s in enumerate(ds):
        if s in dfile and re.search(r'\.(cpp|c)$', dfile[s], re.I):
            if last is not None and dfile[ds[last]] == dfile[s]:
                for j in range(last + 1, k):
                    if ds[j] not in dfile_fill and ds[j] not in lib_dbg and ds[j] not in dbg.alias:
                        dfile_fill[ds[j]] = (dfile[s], 'layout_between_same_file')
            last = k
    if dfile_given is not None:
        dfile_fill = dict(dfile_given)
    rel_fp = [s for s in rel.bodies if s not in lib_rel and s not in rel.thunk]
    dbg_fp = [s for s in dbg.bodies if s not in lib_dbg and s not in dbg.thunk and s not in dbg.alias]
    rel_set, dbg_set = set(rel_fp), set(dbg_fp)

    def feats(m, s):
        strs = set(st for r, st in m.strings[s] if not PATH_RE.match(st))
        return strs

    rf = {s: feats(rel, s) for s in rel_fp}
    df = {s: feats(dbg, s) for s in dbg_fp}
    r_users = collections.defaultdict(set)
    d_users = collections.defaultdict(set)
    for s, ss in rf.items():
        for st in ss:
            r_users[st].add(s)
    for s, ss in df.items():
        for st in ss:
            d_users[st].add(s)
    match = {}
    # 1. exports
    for rva, names in rel.img.exports.items():
        for drva, dn in dbg.img.exports.items():
            if set(names) & set(dn) and rva in rel.bodies and drva in dbg.bodies:
                match[rva] = (drva, 'high', 'export %s' % names[0])
    # 1b. same AppHeaders interface slot/member on both sides (layouts aligned independently per build)
    def slot_names(rs):
        out = collections.defaultdict(set)
        for s, rec in rs.items():
            for n in rec['names']:
                if n['source'] in ('appheaders_vtable_slot', 'appheaders_fnptr_member') and CONF_RANK[n['confidence']] >= 2:
                    out[n['source'] + ':' + n['name']].add(s)
        return out
    rn, dn = slot_names(recs), slot_names(dbg_recs)
    for k, rs in rn.items():
        ds_ = dn.get(k, set())
        if len(rs) == 1 and len(ds_) == 1:
            r, d = next(iter(rs)), next(iter(ds_))
            if r not in match and r in rel_set and d in dbg_set:
                match[r] = (d, 'high', 'same interface slot %s' % k.split(':', 1)[1])
    # 1c. identical non-empty imported-API sets, unique on both sides
    def imp_sig(m, fps):
        out = collections.defaultdict(set)
        for s in fps:
            imps = frozenset(i for i in m.imports_of(s) if not i.startswith('msvcrt'))
            if imps:
                out[imps].add(s)
        return out
    ri, di = imp_sig(rel, rel_fp), imp_sig(dbg, dbg_fp)
    for k, rs in ri.items():
        ds_ = di.get(k, set())
        if len(rs) == 1 and len(ds_) == 1:
            r, d = next(iter(rs)), next(iter(ds_))
            if r not in match:
                match[r] = (d, 'medium' if len(k) >= 2 else 'low', 'same unique imported-API set %s' % ','.join(sorted(k))[:120])
    # 2. unique shared strings (string must be referenced by one first-party function on each side)
    votes = collections.defaultdict(collections.Counter)
    for st, us in r_users.items():
        if len(us) == 1 and len(d_users.get(st, ())) == 1 and len(st) >= 4:
            r = next(iter(us)); d = next(iter(d_users[st]))
            votes[r][d] += 1
    dvotes = collections.defaultdict(collections.Counter)
    for r, c in votes.items():
        for d, n in c.items():
            dvotes[d][r] += n
    for r, c in votes.items():
        if r in match:
            continue
        (d, n), = c.most_common(1)
        others = sum(c.values()) - n
        rivals = sum(dvotes[d].values()) - dvotes[d][r]
        if others == 0 and rivals == 0:
            conf = 'high' if n >= 2 else 'medium'
        elif n > others and dvotes[d].most_common(1)[0][0] == r:
            conf = 'medium' if n >= 2 else 'low'
        else:
            continue
        match[r] = (d, conf, '%d unique shared string(s)%s' % (n, '' if not others and not rivals else
                                                                 ', %d conflicting' % (others + rivals)))
    # 2b. unique distinctive constants: immediates >= 0x10000 that are not addresses, and 4-byte
    # read-only data constants (floats) -- a constant used by one first-party function on each side
    def consts(m, s):
        out = set()
        img = m.img
        for a, ins in m.bodies[s].insns.items():
            for off, v in ins.imms:
                if v >= 0x10000 and not img.in_image_va(v) and v not in (0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0xFFFF0000):
                    out.add(('imm', v))
        for r in m.bodies[s].data_refs:
            sec = img.section_of(r)
            if sec and not sec[3] & 0x80000000 and img.cstring(r) is None:
                v = img.dword(r)
                if v not in (None, 0, 0x3F800000, 0x3F000000):
                    out.add(('ro', v))
        return out
    rc = {s: consts(rel, s) for s in rel_fp}
    dc_ = {s: consts(dbg, s) for s in dbg_fp}
    rcu, dcu = collections.defaultdict(set), collections.defaultdict(set)
    for s, cs in rc.items():
        for c in cs:
            rcu[c].add(s)
    for s, cs in dc_.items():
        for c in cs:
            dcu[c].add(s)
    cvotes = collections.defaultdict(collections.Counter)
    for c, us in rcu.items():
        if len(us) == 1 and len(dcu.get(c, ())) == 1:
            cvotes[next(iter(us))][next(iter(dcu[c]))] += 1
    cdv = collections.defaultdict(collections.Counter)
    for r, c in cvotes.items():
        for d, n in c.items():
            cdv[d][r] += n
    taken = set(v[0] for v in match.values())
    for r, c in cvotes.items():
        if r in match:
            continue
        (d, n), = c.most_common(1)
        if sum(c.values()) != n or sum(cdv[d].values()) != n or d in taken:
            continue
        match[r] = (d, 'medium' if n >= 2 else 'low', '%d unique shared constant(s)' % n)
        taken.add(d)
    # 3. call-graph propagation (callees in call order; callers)
    def nbrs(m, s, fp):
        cs = [c for c in m.callees(s) if c in fp]
        return cs
    r_callers = collections.defaultdict(set)
    d_callers = collections.defaultdict(set)
    for s in rel_fp:
        for c in nbrs(rel, s, rel_set):
            r_callers[c].add(s)
    for s in dbg_fp:
        for c in nbrs(dbg, s, dbg_set):
            d_callers[c].add(s)
    for it in range(6):
        inv = {d: r for r, (d, c, why) in match.items()}
        new = {}
        cand = collections.defaultdict(collections.Counter)
        for r, (d, c, why) in list(match.items()):
            if CONF_RANK[c] < 2:
                continue
            rc = [x for x in nbrs(rel, r, rel_set) if x not in match]
            dc = [x for x in nbrs(dbg, d, dbg_set) if x not in inv]
            rc = list(dict.fromkeys(rc)); dc = list(dict.fromkeys(dc))
            if len(rc) == 1 and len(dc) == 1:
                cand[rc[0]][dc[0]] += 2
            elif rc and len(rc) == len(dc):
                for a, b in zip(rc, dc):
                    cand[a][b] += 1
            rp = [x for x in r_callers.get(r, ()) if x not in match]
            dp = [x for x in d_callers.get(d, ()) if x not in inv]
            if len(rp) == 1 and len(dp) == 1:
                cand[rp[0]][dp[0]] += 2
        dcount = collections.defaultdict(collections.Counter)
        for r, c in cand.items():
            for d, n in c.items():
                dcount[d][r] += n
        for r, c in cand.items():
            (d, n), = c.most_common(1)
            if sum(c.values()) != n or sum(dcount[d].values()) != n:
                continue
            if rf[r] and df[d] and not (rf[r] & df[d]):
                continue        # both reference strings but share none: reject
            conf = 'medium' if n >= 3 else 'low'
            new[r] = (d, conf, 'call-graph propagation (%d neighbour vote(s), iteration %d)' % (n, it + 1))
        if not new:
            break
        match.update(new)
    # 3b. size plausibility (debug code is ~1.2-2.3x the release size; release-vs-release ~1x)
    for r, (d, c, w) in list(match.items()):
        ratio = (dbg.bodies[d].end - d) / max(1, rel.bodies[r].end - r)
        if not 0.5 <= ratio <= 5:
            match[r] = (d, 'low', w + '; size ratio %.2f implausible (downgraded)' % ratio)
    # 4. link order: the debug and release builds share the object/function order, so matches that
    # break the longest increasing (release rva -> debug rva) chain are suspicious -> downgraded
    seq = sorted(match.items())
    import bisect as _b
    tails, tails_i, prev = [], [], [-1] * len(seq)
    for i, (r, (d, c, w)) in enumerate(seq):
        k = _b.bisect_left(tails, d)
        if k == len(tails):
            tails.append(d); tails_i.append(i)
        else:
            tails[k] = d; tails_i[k] = i
        prev[i] = tails_i[k - 1] if k else -1
    lis = set()
    i = tails_i[-1] if tails_i else -1
    while i >= 0:
        lis.add(seq[i][0]); i = prev[i]
    down = {'high': 'medium', 'medium': 'low', 'low': 'low'}
    for r, (d, c, w) in seq:
        if r not in lis:
            match[r] = (d, down[c], w + '; breaks link order (downgraded)')
    # 5. link-order interpolation: equal small numbers of unmatched functions between two in-order anchors
    anchors = sorted((r, match[r][0]) for r in lis)
    rel_sorted, dbg_sorted = sorted(rel_set), sorted(dbg_set)
    n_interp = 0
    for (r1, d1), (r2, d2) in zip(anchors, anchors[1:]):
        R = [x for x in rel_sorted[_b.bisect_right(rel_sorted, r1):_b.bisect_left(rel_sorted, r2)] if x not in match]
        D = [x for x in dbg_sorted[_b.bisect_right(dbg_sorted, d1):_b.bisect_left(dbg_sorted, d2)]
             if x not in set(v[0] for v in match.values())]
        if 1 <= len(R) == len(D) <= 3:
            for a, b in zip(R, D):
                match[a] = (b, 'low', 'link-order interpolation between matched 0x%x and 0x%x' % (r1, r2))
                n_interp += 1
    log.append('%s vs %s: %d matches outside the longest link-order chain downgraded; %d link-order interpolations'
               % (rel.label, key, len(seq) - len(lis), n_interp))
    log.append('%s vs %s: %d release first-party functions, %d debug first-party functions, %d with debug source path, '
               '%d matched (%s)' % (rel.label, key, len(rel_fp), len(dbg_fp), len(dfile),
                                     len(match), dict(collections.Counter(c for d, c, w in match.values()))))
    return match, dfile_fill


# ----------------------------------------------------------------------------------------------
# main

def analyze_module(cfg, args, classes, log):
    t0 = time.time()
    mod = Mod(cfg['path'], cfg['name'])
    img = mod.img
    lib = libmatch(img, cfg['path'], not args.no_libmatch_cache)
    # library coverage per byte
    libcov = {}
    for rva, size, lname, member, fn, nh, fp in lib:
        libcov.setdefault(rva, []).append((size, lname, member, fn, nh, fp))
    # a library pattern found at several places is ambiguous (typically short, mostly-fixup code):
    # it neither classifies nor names a function unless it is large
    # functions shorter than 24 bytes count only next to (+-512 B) another >=16-byte match of the same object
    big = collections.defaultdict(list)
    for rva, size, lname, member, fn, nh, fp in lib:
        if size >= 16 and nh == 1:
            big[(lname, member)].append(rva)
    lib_ranges = sorted((rva, rva + size, lname, member, fn, nh, fp) for rva, size, lname, member, fn, nh, fp in lib
                        if (nh == 1 or size >= 64) and
                        (size >= 24 or any(abs(b - rva) <= 512 and b != rva for b in big[(lname, member)])))
    recs = {}
    lib_starts = set()
    for s in mod.starts:
        f = mod.bodies[s]
        rec = {'module': cfg['name'], 'rva': '0x%x' % s, 'size': f.end - s, 'boundary_method': f.method,
               'boundary_methods_all': sorted(f.methods, key=lambda m: X.METHOD_RANK[m]),
               'state': None, 'names': [], 'cross_version': {}, 'notes': []}
        if f.bad:
            rec['notes'].append('decoding stopped at an undecodable byte (data in .text or misaligned start)')
        recs[s] = rec
        # library overlap
        k = bisect.bisect_right(lib_ranges, (f.end,)) - 1
        cov = 0
        names = []
        j = k
        while j >= 0 and lib_ranges[j][1] > s - 4096:
            a0, a1, lname, member, fn, nh, fp = lib_ranges[j]
            o = max(0, min(a1, f.end) - max(a0, s))
            if o:
                cov += o
                if a0 == s:
                    names.append((lname, member, fn, nh, fp))
            j -= 1
        size = max(1, f.end - s)
        # first-party .lib hits on template instantiations / compiler-generated helpers, or hits naming
        # several objects at once, are code-shape coincidences (header code compiled into every user)
        fpn = [n for n in names if n[4]]
        if fpn and (len(set(n[1] for n in fpn)) > 1 or any('?$' in n[2] or n[2].startswith('??_') for n in fpn)):
            rec['notes'].append('bytes equal generic/template code of first-party lib object(s): %s'
                                % ', '.join(sorted(set('%s:%s' % (n[0], n[2]) for n in fpn)))[:300])
            names = [n for n in names if not n[4]]
            if not names:
                cov = 0
        if s in mod.thunk:
            rec['state'] = 'THIRD_PARTY_EXTERNAL'
            add_name(rec, mod.thunk[s], 'import_thunk', 'high', 'jmp [IAT] thunk', True)
            lib_starts.add(s)
        elif cov >= 0.6 * size or names:
            fp = any(n[4] for n in names)
            rec['state'] = 'FIRST_PARTY_LIBRARY' if fp else 'THIRD_PARTY_EXTERNAL'
            for lname, member, fn, nh, fpl in names:
                add_name(rec, fn, 'first_party_library' if fpl else 'library_symbol', 'high' if nh == 1 else 'medium',
                         '%s:%s%s' % (lname, member, '' if nh == 1 else ' (pattern found %d times)' % nh), True)
            if not names:
                rec['notes'].append('%.0f%% of bytes inside located library objects' % (100.0 * cov / size))
            lib_starts.add(s)
    curated_library_attributions(cfg['name'], recs, lib_starts)
    # exports
    for rva, names in img.exports.items():
        if rva in recs:
            for n in names:
                add_name(recs[rva], n, 'export', 'high', 'PE export', True)
    string_names(mod, recs)
    interface_names(mod, recs, classes, log)
    jidx, jtab = jupiter_index()
    command_tables(mod, recs, jtab, log)
    jupiter_evidence(mod, recs, lib_starts, jidx)
    # subsystem tags (heuristic)
    direct = {}
    for s in mod.starts:
        direct[s] = platform_cats(mod.imports_of(s), mod.guids[s], [])
        if any(PLATFORM_STR.search(st) for r, st in mod.strings[s]):
            direct[s].add('platform_strings')
    for s in mod.starts:
        rec = recs[s]
        trans = set()
        frontier, seen = [s], {s}
        for depth in range(2):
            nxt = []
            for x in frontier:
                for c in mod.callees(x):
                    if c in seen or c in lib_starts:
                        continue
                    seen.add(c); nxt.append(c)
                    trans |= direct.get(c, set())
            frontier = nxt
        dset = direct[s]
        hints = sorted(set(h for h, rx in SEM_HINTS for r, st in mod.strings[s] if rx.search(st)) |
                       set(h for h, rx in SEM_HINTS for n in rec['names'] if rx.search(n['name'])))
        plumbing = {'ddraw_d3d', 'dinput', 'dplay', 'winsock', 'dsound', 'miles', 'winmm', 'win32_ui', 'smacker',
                    'ima_imusic', 'dx_setup', 'com', 'dmusic', 'platform_strings'}
        if dset & plumbing:
            role = 'platform_plumbing'
        elif trans & plumbing:
            role = 'mixed_or_wrapper'
        else:
            role = 'semantic_candidate'
        rec['subsystem'] = {'heuristic': True, 'role': role, 'platform_direct': sorted(dset),
                            'platform_within_2_calls': sorted(trans - dset), 'hints': hints}
        rec['strings'] = [st[:96] for r, st in mod.strings[s][:8]]
        rec['hash'] = mod.hash[s]
    log.append('%s: discovery+naming %.1fs' % (cfg['name'], time.time() - t0))
    return mod, recs, lib_starts


def cross_version(mod, recs, sib, key, lib_starts):
    """Fill rec['cross_version'][key] for first-party and library functions."""
    stats = collections.Counter()
    for s in mod.starts:
        h = mod.hash[s]
        mine = mod.by_hash[h]
        theirs = sib.by_hash.get(h, [])
        if not theirs:
            recs[s]['cross_version'][key] = None
            continue
        if len(mine) == 1 and len(theirs) == 1:
            t = theirs[0]
            same_raw = mod.img.mem[s:mod.bodies[s].end] == sib.img.mem[t:sib.bodies[t].end]
            recs[s]['cross_version'][key] = {'rva': '0x%x' % t, 'identity': 'IDENTICAL_UNIQUE',
                                             'raw_identical': bool(same_raw), 'same_rva': s == t}
        else:
            recs[s]['cross_version'][key] = {'identity': 'AMBIGUOUS', 'candidates': ['0x%x' % t for t in theirs[:6]],
                                             'n_candidates': len(theirs), 'n_same_in_2.1': len(mine)}


def call_consistency(mod, sib, recs, key):
    """For IDENTICAL_UNIQUE pairs: are the call targets themselves identified with each other?"""
    pair = {}
    for s in mod.starts:
        cv = recs[s]['cross_version'].get(key)
        if cv and cv.get('identity') == 'IDENTICAL_UNIQUE':
            pair[s] = int(cv['rva'], 16)
    for s, t in pair.items():
        a = [x for x in (mod.bodies[s].insns[i] for i in sorted(mod.bodies[s].insns)) if x.kind == 'call']
        b = [x for x in (sib.bodies[t].insns[i] for i in sorted(sib.bodies[t].insns)) if x.kind == 'call']
        if len(a) != len(b):
            continue
        ok = unk = bad = 0
        for x, y in zip(a, b):
            p = pair.get(mod.resolve(x.target))
            if p is None:
                unk += 1
            elif p == sib.resolve(y.target):
                ok += 1
            else:
                bad += 1
        recs[s]['cross_version'][key]['calls'] = {'consistent': ok, 'unidentified': unk, 'inconsistent': bad}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--modules')
    ap.add_argument('--no-libmatch-cache', action='store_true')
    ap.add_argument('--out', default=P(ROOT, 'analysis', 'engine_functions.json'))
    ap.add_argument('--md', default=P(ROOT, 'docs', 'engine_function_inventory.md'))
    args = ap.parse_args(argv)
    ensure_extracted()
    os.makedirs(CACHE, exist_ok=True)
    classes = parse_classes(IF_HEADERS)
    sel = args.modules.split(',') if args.modules else [m['name'] for m in MODULES]
    log = []
    allrecs, mods, libsets = {}, {}, {}
    debug_results = {}
    for cfg in MODULES:
        if cfg['name'] not in sel:
            continue
        print('==', cfg['name'], flush=True)
        mod, recs, lib_starts = analyze_module(cfg, args, classes, log)
        mods[cfg['name']], allrecs[cfg['name']], libsets[cfg['name']] = mod, recs, lib_starts
        for key, path in cfg['siblings'].items():
            if not os.path.exists(path):
                log.append('%s: sibling %s missing (%s)' % (cfg['name'], key, path)); continue
            sib = Mod(path, '%s[%s]' % (cfg['name'], key))
            cross_version(mod, recs, sib, key, lib_starts)
            call_consistency(mod, sib, recs, key)
            print('   sibling', key, len(sib.starts), 'functions', flush=True)
        if cfg.get('debug'):
            key, path = cfg['debug']
            dbg = Mod(path, '%s[%s]' % (cfg['name'], key))
            dlib = libmatch(dbg.img, path, not args.no_libmatch_cache)
            dlib_starts = set(r for r, *_ in dlib) & set(dbg.bodies)
            # functions mostly covered by library code
            dlr = sorted((r, r + sz) for r, sz, *_ in dlib)
            for s in dbg.starts:
                k = bisect.bisect_right(dlr, (dbg.bodies[s].end,)) - 1
                cov = 0
                while k >= 0 and dlr[k][1] > s - 4096:
                    cov += max(0, min(dlr[k][1], dbg.bodies[s].end) - max(dlr[k][0], s)); k -= 1
                if cov >= 0.6 * max(1, dbg.bodies[s].end - s):
                    dlib_starts.add(s)
            dbg_recs = {s: {'names': []} for s in dbg.starts}
            string_names(dbg, dbg_recs)
            # the debug sibling predates the released AppHeaders: lay it out with the SDK 24.2a headers
            sdk_api = P(E, 'ltsdk242', 'data', 'api')
            dcls = parse_classes([P(sdk_api, os.path.basename(h)) if os.path.exists(P(sdk_api, os.path.basename(h))) else h
                                  for h in IF_HEADERS])
            interface_names(dbg, dbg_recs, dcls, log)
            match, dfile = debug_sibling_match(mod, dbg, recs, lib_starts, dlib_starts, log, key, dbg_recs)
            debug_results[cfg['name']] = (key, dbg, match, dfile)
            attach_matches(mod, recs, dbg, match, dfile, key, lib_starts, 'debug_sibling', False)
    # Client.exe embeds the server (local game) compiled with different options (Server.dll: frame
    # pointers / size-optimised codegen; Client.exe: /O2-style), so byte identity fails: match it
    # structurally to Server.dll and carry Server.dll's source-file attributions over (one level lower)
    if 'Client.exe' in mods and 'Server.dll' in mods:
        sv, srec = mods['Server.dll'], allrecs['Server.dll']
        given = {}
        for s, r in srec.items():
            sf = r.get('source_file')
            if sf:
                given[s] = (sf['file'], 'assert_path' if CONF_RANK[sf['confidence']] >= 2 else 'layout')
        m, dfile = debug_sibling_match(mods['Client.exe'], sv, allrecs['Client.exe'], libsets['Client.exe'],
                                       libsets['Server.dll'], log, 'Server.dll(2.1)', srec, dfile_given=given)
        debug_results['Client.exe'] = ('Server.dll(2.1)', sv, m, dfile)
        attach_matches(mods['Client.exe'], allrecs['Client.exe'], sv, m, dfile, 'Server.dll(2.1)',
                       libsets['Client.exe'], 'xmodule_structural', True)
    # cross-module identity among 2.1 engine modules
    xm = [m for m in XMODULE if m in mods]
    for a in xm:
        for b in xm:
            if a == b:
                continue
            ma, mb = mods[a], mods[b]
            for s in ma.starts:
                h = ma.hash[s]
                if len(ma.by_hash[h]) == 1 and len(mb.by_hash.get(h, [])) == 1 and s not in libsets[a]:
                    t = mb.by_hash[h][0]
                    if t in libsets[b]:
                        continue
                    allrecs[a][s]['cross_version']['2.1:' + b] = {'rva': '0x%x' % t, 'identity': 'IDENTICAL_UNIQUE'}
                    for n in allrecs[b][t]['names']:
                        if n['source'] in ('string_ref', 'appheaders_vtable_slot', 'appheaders_fnptr_member', 'export'):
                            c = {'high': 'medium', 'medium': 'low', 'low': 'low'}[n['confidence']] if n['source'] != 'export' else 'medium'
                            add_name(allrecs[a][s], n['name'], 'xmodule_identity', c,
                                     'identical (masked, unique) to %s 0x%x which carries %s name' % (b, t, n['source']))
    # final states
    import suites
    modules = suites.inventory_modules()
    out = []
    for name, recs in allrecs.items():
        for s in mods[name].starts:
            rec = recs[s]
            if rec['state'] is None:
                good = [n for n in rec['names'] if CONF_RANK[n['confidence']] >= 2
                        and n['source'] not in HYPOTHESIS_SOURCES]
                rec['state'] = 'SYMBOLS_ONLY' if good else 'UNKNOWN'
                if rec['names'] and not good:
                    rec['notes'].append('only low-confidence names')
            state = suites.inventory_state(rec, modules.get(name, {}))
            if state != rec['state']:
                rec['discovered_state'], rec['state'] = rec['state'], state
            rec['evidence_tier'] = sorted((n['source'] for n in rec['names']),
                                          key=lambda x: TIER_ORDER.index(x))[0] if rec['names'] else None
            out.append(rec)
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    json.dump({'_doc': __doc__, 'builds': BUILDS, 'log': log, 'functions': out}, open(args.out, 'w'), indent=0)
    val = validate_boundaries()
    md = render(allrecs, mods, debug_results, log, classes, val)
    open(args.md, 'w', newline='\n', encoding='utf-8').write(md)
    print('\n'.join(log))


def validate_boundaries():
    """Discovery vs ground truth on modules we can rebuild from source (needs scripts/measure.py output)."""
    from pathlib import Path
    import measure
    import pecompare
    status_path = Path(ROOT) / 'analysis/match_status.json'
    if not status_path.is_file():
        return []
    status = json.loads(status_path.read_text(encoding='utf-8'))
    out = []
    for target in measure.TARGETS:
        key, _, _, img_name, orig = target
        if key not in ('object_2.1', 'cshell_2.1') or measure.status_problem(status, [key]):
            continue
        row = status[key]
        if 'artifacts' not in row:
            continue
        d = Path(ROOT) / 'build/measure' / measure.build_directory(row['provenance']) / key
        try:
            orig = measure.target_oracle(orig, False)
            if measure.artifacts((*target[:4], orig), d) != row['artifacts']:
                continue
        except (OSError, RuntimeError):
            continue
        label = img_name.upper() + ' 2.1'
        new = str(d / img_name)
        mp = str((d / img_name).with_suffix('.map'))
        res = pecompare.compare_functions(pecompare.Image(orig), pecompare.Image(new), mp)
        true = {r[3]: (r[4], r[0]) for r in res if r[3] is not None}
        img = X.PEImg(orig)
        bodies, dd = X.discover(img)
        ts = sorted(true)
        found = sum(1 for t in ts if t in bodies)
        split_fp = split_lib = 0
        for s in bodies:
            k = bisect.bisect_right(ts, s) - 1
            if k >= 0 and s != ts[k] and s < ts[k] + true[ts[k]][0]:
                if true[ts[k]][1].startswith('_') or true[ts[k]][1].startswith('?_') or 'EH' in true[ts[k]][1] \
                        or true[ts[k]][1].startswith('?terminate'):
                    split_lib += 1
                else:
                    split_fp += 1
        ok = tot = 0
        for i, t in enumerate(ts[:-1]):
            if t in bodies and not true[t][1].startswith('_'):
                tot += 1
                ok += bodies[t].end == X._strip_tail_padding(img, t, ts[i + 1])
        out.append((label, len(ts), len(bodies), found, split_fp, split_lib, ok, tot))
    return out


def attach_matches(mod, recs, other, match, dfile, key, lib_starts, field, degrade):
    """Record structural matches and the source files they imply; then interpolate files along link
    order: a function between two in-order matched anchors (r1->d1, r2->d2) comes from the other
    build's range d1..d2; if every file-attributed function of that range (.cpp only) names one file,
    attribute it."""
    down = {'high': 'medium', 'medium': 'low', 'low': 'low'}
    for r, (d, conf, why) in match.items():
        rec = recs[r]
        fl = dfile.get(d)
        rec[field] = {'build': key, 'rva': '0x%x' % d, 'confidence': conf, 'evidence': why,
                      'source_file': fl[0] if fl else None, 'source_file_evidence': fl[1] if fl else None}
        if fl and not rec.get('source_file'):
            c = conf if fl[1] == 'assert_path' else ('low' if conf != 'high' else 'medium')
            if degrade:
                c = down[c]
            rec['source_file'] = {'file': fl[0], 'confidence': c,
                                  'evidence': '%s %s function 0x%x (%s; match: %s)' % (field, key, d, fl[1], why)}
    ss = mod.starts
    anc = sorted((r, m[0], m[1]) for r, m in match.items() if 'downgraded' not in m[2])
    ds_ = other.starts
    for (r1, d1, c1), (r2, d2, c2) in zip(anc, anc[1:]):
        if d2 <= d1:
            continue
        files = set()
        for x in ds_[bisect.bisect_left(ds_, d1):bisect.bisect_right(ds_, d2)]:
            fl = dfile.get(x)
            if fl and re.search(r'\.(cpp|c)$', fl[0], re.I):
                files.add(fl[0])
        if len(files) > 1:
            # several files: keep a directory-level attribution when they share a specific directory
            dirs = set(re.sub(r'[\\/][^\\/]*$', '', f).lower() for f in files)
            if len(dirs) == 1:
                dn = next(iter(dirs))
                if dn.rstrip('\\/').split('\\')[-1] not in ('proj', 'de'):
                    for s in ss[bisect.bisect_right(ss, r1):bisect.bisect_left(ss, r2)]:
                        rr = recs[s]
                        if rr.get('source_file') or rr.get('source_dir') or s in lib_starts or s in mod.thunk:
                            continue
                        rr['source_dir'] = {'dir': dn, 'confidence': 'low', 'files': sorted(files),
                                            'evidence': 'link-order interpolation (%s) between 0x%x and 0x%x; that range spans '
                                                        '%d files of one directory' % (field, r1, r2, len(files))}
            continue
        if not files:
            continue
        fname = next(iter(files))
        both = all((dfile.get(d) or ('',))[0] == fname for d in (d1, d2))
        c = 'medium' if both else 'low'
        if degrade:
            c = down[c]
        for s in ss[bisect.bisect_right(ss, r1):bisect.bisect_left(ss, r2)]:
            rr = recs[s]
            if rr.get('source_file') or s in lib_starts or s in mod.thunk:
                continue
            rr['source_file'] = {'file': fname, 'confidence': c,
                                 'evidence': 'link-order interpolation (%s): between matched 0x%x->%s:0x%x and 0x%x->%s:0x%x; '
                                             'that range is attributed to one file only' % (field, r1, key, d1, r2, key, d2)}


TIER_ORDER = ['export', 'import_thunk', 'library_symbol', 'first_party_library', 'appheaders_vtable_slot', 'command_table',
              'appheaders_fnptr_member', 'string_ref', 'xmodule_identity', 'xmodule_structural', 'debug_sibling', 'sibling_source_jupiter']
HYPOTHESIS_SOURCES = ('sibling_source_jupiter',)    # never sufficient for SYMBOLS_ONLY


def summarize(name, mod, recs):
    fp_states = ('SYMBOLS_ONLY', 'UNKNOWN')
    rows = list(recs.values())
    r = collections.OrderedDict()
    r['functions'] = len(rows)
    r['bytes'] = sum(x['size'] for x in rows)
    r['third_party_bytes'] = sum(x['size'] for x in rows if x['state'] == 'THIRD_PARTY_EXTERNAL')
    r['fp_library_bytes'] = sum(x['size'] for x in rows if x['state'] == 'FIRST_PARTY_LIBRARY')
    fp = [x for x in rows if x['state'] in fp_states]
    r['first_party_functions'] = len(fp)
    r['first_party_bytes'] = sum(x['size'] for x in fp)
    r['fp_named_bytes'] = sum(x['size'] for x in fp if x['state'] == 'SYMBOLS_ONLY')
    r['fp_any_name_bytes'] = sum(x['size'] for x in fp if x['names'])
    r['fp_file_attributed_bytes'] = sum(x['size'] for x in fp if x.get('source_file'))
    r['fp_jupiter_bytes'] = sum(x['size'] for x in fp if x.get('sibling_source'))
    for b in SUMMARY_BUILDS:
        r['has_' + b] = any(b in x['cross_version'] for x in rows)
        r['fp_identical_' + b] = sum(x['size'] for x in fp if (x['cross_version'].get(b) or {}).get('identity') == 'IDENTICAL_UNIQUE')
    r['fp_identical_any_older'] = sum(x['size'] for x in fp if any((x['cross_version'].get(b) or {}).get('identity') == 'IDENTICAL_UNIQUE' for b in SUMMARY_BUILDS))
    r['fp_ambiguous_only'] = sum(x['size'] for x in fp if not any((x['cross_version'].get(b) or {}).get('identity') == 'IDENTICAL_UNIQUE' for b in SUMMARY_BUILDS)
                                 and any((x['cross_version'].get(b) or {}).get('identity') == 'AMBIGUOUS' for b in SUMMARY_BUILDS))
    roles = collections.Counter()
    for x in fp:
        roles[x['subsystem']['role']] += x['size']
    r['fp_roles'] = dict(roles)
    return r


def render(allrecs, mods, debug_results, log, classes, val=()):
    L = ['# Engine function inventory', '',
         'Generated by `scripts/engine_inventory.py` (analysis/engine_functions.json). Do not edit by hand. '
         'Function boundaries come from capstone recursive descent (`scripts/x86disc.py`); every record names the '
         'boundary method. Names are evidence-labelled; all attributions except export/library/import names are ours '
         '(see the script docstring for the vocabulary). Cross-version identity counts only unique relocation-normalised '
         'matches (ambiguous ones are listed separately).', '']
    L += ['Sibling builds: ' + '; '.join('`%s` = %s' % kv for kv in BUILDS.items()), '']
    S = {n: summarize(n, mods[n], r) for n, r in allrecs.items()}
    L += ['## Per module (bytes = function extents incl. jump tables, excl. padding)', '',
          '| module | funcs | bytes | 3rd-party | FP lib | first-party | FP named (>=medium) | FP any name | FP source-file attributed (debug-sibling chain, all conf.) | FP Jupiter-string evidence | '
          + ' | '.join('FP = ' + b for b in SUMMARY_BUILDS) + ' | FP = any older | FP ambiguous only |',
          '|' + '---|' * (13 + len(SUMMARY_BUILDS))]
    tot = collections.Counter()
    for n, r in S.items():
        fpb = max(1, r['first_party_bytes'])
        pc = lambda v: '%d (%.0f%%)' % (v, 100.0 * v / fpb)
        L.append('| %s | %d | %d | %d | %d | %d | %s | %s | %s | %s | %s | %s | %s |' % (
            n, r['functions'], r['bytes'], r['third_party_bytes'], r['fp_library_bytes'], r['first_party_bytes'],
            pc(r['fp_named_bytes']), pc(r['fp_any_name_bytes']), pc(r['fp_file_attributed_bytes']), pc(r['fp_jupiter_bytes']),
            ' | '.join(pc(r['fp_identical_' + b]) if r['has_' + b] else 'n/a' for b in SUMMARY_BUILDS), pc(r['fp_identical_any_older']),
            pc(r['fp_ambiguous_only'])))
        if not n.endswith('(NM)'):
            for k, v in r.items():
                if isinstance(v, int):
                    tot[k] += v
    fpb = max(1, tot['first_party_bytes'])
    pc = lambda v: '%d (%.0f%%)' % (v, 100.0 * v / fpb)
    L.append('| **total (excl. NM)** | %d | %d | %d | %d | %d | %s | %s | %s | %s | %s | %s | %s |' % (
        tot['functions'], tot['bytes'], tot['third_party_bytes'], tot['fp_library_bytes'], tot['first_party_bytes'],
        pc(tot['fp_named_bytes']), pc(tot['fp_any_name_bytes']), pc(tot['fp_file_attributed_bytes']), pc(tot['fp_jupiter_bytes']),
        ' | '.join(pc(tot['fp_identical_' + b]) for b in SUMMARY_BUILDS), pc(tot['fp_identical_any_older']),
        pc(tot['fp_ambiguous_only'])))
    if val:
        L += ['', '## Boundary validation (source-built modules as ground truth)', '',
              'Discovery run on shipping modules whose function starts are known from our source rebuild (pecompare '
              'locates each rebuilt map symbol in the shipping image).', '',
              '| module | located true starts | discovered | true starts found | extra starts inside first-party functions | '
              'extra starts inside CRT/EH functions (asm labels, SEH blocks) | first-party extents exact |', '|---|---|---|---|---|---|---|']
        for label, nt, nd, fnd, sfp, slib, ok, tot in val:
            L.append('| %s | %d | %d | %d (%.1f%%) | %d | %d | %d / %d (%.1f%%) |' % (label, nt, nd, fnd, 100.0 * fnd / max(1, nt), sfp, slib, ok, tot, 100.0 * ok / max(1, tot)))
    L += ['', '## Boundary methods (functions / bytes)', '', '| module | ' + ' | '.join(X.METHOD_RANK) + ' |',
          '|' + '---|' * (1 + len(X.METHOD_RANK))]
    for n, recs in allrecs.items():
        c = collections.Counter(); b = collections.Counter()
        for x in recs.values():
            c[x['boundary_method']] += 1; b[x['boundary_method']] += x['size']
        L.append('| %s | %s |' % (n, ' | '.join('%d / %d' % (c[m], b[m]) for m in X.METHOD_RANK)))
    L += ['', '## Name evidence (first-party functions carrying each source, bytes)', '',
          '| module | ' + ' | '.join(TIER_ORDER) + ' |', '|' + '---|' * (1 + len(TIER_ORDER))]
    for n, recs in allrecs.items():
        b = collections.Counter()
        for x in recs.values():
            if x['state'] in ('SYMBOLS_ONLY', 'UNKNOWN'):
                for src in set(nm['source'] for nm in x['names']):
                    b[src] += x['size']
                for fld in ('debug_sibling', 'xmodule_structural'):
                    if x.get(fld):
                        b[fld] += x['size']
        L.append('| %s | %s |' % (n, ' | '.join(str(b[t]) for t in TIER_ORDER)))
    L += ['', '## Subsystem role of first-party bytes (heuristic: imported APIs / DirectX GUIDs / platform strings '
          'reached directly or within 2 calls)', '',
          '| module | semantic_candidate | mixed_or_wrapper | platform_plumbing |', '|---|---|---|---|']
    for n, r in S.items():
        ro = r['fp_roles']
        L.append('| %s | %d | %d | %d |' % (n, ro.get('semantic_candidate', 0), ro.get('mixed_or_wrapper', 0),
                                           ro.get('platform_plumbing', 0)))
    L += ['', '## Largest unnamed first-party functions (engine modules)', '']
    for n, recs in allrecs.items():
        if n not in XMODULE + ['softsnd.dll', 'ima.dll']:
            continue
        un = sorted((x for x in recs.values() if x['state'] == 'UNKNOWN'), key=lambda x: -x['size'])[:12]
        L.append('- **%s**: ' % n + ', '.join('%s (%d B%s%s)' % (
            x['rva'], x['size'],
            ', =' + '/'.join(b for b in SUMMARY_BUILDS if (x['cross_version'].get(b) or {}).get('identity') == 'IDENTICAL_UNIQUE')
            if any((x['cross_version'].get(b) or {}).get('identity') == 'IDENTICAL_UNIQUE' for b in SUMMARY_BUILDS) else '',
            ', file? ' + x['source_file']['file'].split('\\')[-1] if x.get('source_file') else '') for x in un))
    if debug_results:
        L += ['', '## Debug-sibling matching', '']
        for n, (key, dbg, match, dfile) in debug_results.items():
            recs = allrecs[n]
            files = collections.Counter()
            fbytes = collections.Counter()
            for s, x in recs.items():
                if x.get('source_file'):
                    f = x['source_file']['file']
                    files[f] += 1; fbytes[f] += x['size']
            conf = collections.Counter(c for d, c, w in match.values())
            L.append('### %s vs %s (`%s`)' % (n, key, os.path.relpath(dbg.path, ROOT).replace('\\', '/')))
            L.append('')
            L.append('- debug functions: %d; with an embedded source path (assert/__FILE__): %d; '
                     'file attributed incl. layout fill: %d' % (len(dbg.starts), len(set(s for s, v in dfile.items() if v[1] == 'assert_path')),
                                                               len(dfile)))
            L.append('- release functions matched: %d (high %d, medium %d, low %d); release functions with a source file: %d'
                     % (len(match), conf['high'], conf['medium'], conf['low'], len([1 for x in recs.values() if x.get('source_file')])))
            L.append('')
            L.append('| source file (debug build path) | release functions | bytes |')
            L.append('|---|---|---|')
            for f, c in sorted(files.items(), key=lambda kv: -fbytes[kv[0]]):
                L.append('| `%s` | %d | %d |' % (f, c, fbytes[f]))
            L.append('')
            dirb = collections.Counter()
            for s, x in recs.items():
                if x['state'] not in ('SYMBOLS_ONLY', 'UNKNOWN'):
                    continue
                if x.get('source_file'):
                    dirb[re.sub(r'[\\/][^\\/]*$', '', x['source_file']['file']).lower()] += x['size']
                elif x.get('source_dir'):
                    dirb[x['source_dir']['dir'] + ' (dir only)'] += x['size']
            L.append('First-party bytes by original source directory (file + directory-only attributions, all confidences): '
                     + ', '.join('`%s` %d' % kv for kv in dirb.most_common()))
            L.append('')
    L += ['', '## Log', ''] + ['- ' + l for l in log]
    return '\n'.join(L) + '\n'


if __name__ == '__main__':
    main(sys.argv[1:])
