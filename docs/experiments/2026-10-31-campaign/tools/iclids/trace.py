"""OURS diagnostic (lane opus-iclids): run the installed, unmodified ICL 3.0 mcpcom.exe under GDB and log every
allocation/free of the IL operation table (vector 0x7f7b00), every phase-2 pass start (pass descriptor name) and the
pre-phase2/pre-phase3 graph dump points. Compiler code is never modified; output is diagnostic, never a gate input.
python trace.py SRC TAG [--renderer TU_OBJ] [--module d3d.ren] [extra icl flags...]
writes candidates/opus-iclids/trace/TAG.events (tsv) and TAG.out (compiler stdout incl. graph dumps)."""
from pathlib import Path
import sys, json
LANE = Path(__file__).resolve().parents[1]
ROOT = LANE.parents[1]
sys.path[:0] = [str(ROOT / 'scripts'), str(ROOT / 'scripts' / 'agent'), str(LANE / 'tools')]
from build import toolchain_env, tool, run_compiler
OUT = LANE / 'trace'
OUT.mkdir(exist_ok=True)

def mcpcom_args(src, tag, flags, renderer=None, module='d3d.ren'):
    obj = OUT / (tag + '.obj')
    if renderer:
        import rcl
        env, cc = rcl.cmdline_for(renderer, module, src.parent)
        cmd = cc + ['-#', '/c', '/Fo' + str(obj), str(src)]
    else:
        env = toolchain_env('intel_cc_3.0', 'dx61sdk')
        cmd = [tool(env, 'icl.exe'), '-#', '-nologo', '-Qvc5', '-O2', '-Qip', '/MT', '/c', '/Fo' + str(obj), str(src)]
    cmd[1:1] = ['-Qoption,2,-mP2OPT_show_graph_pre_phase2=TRUE', '-Qoption,2,-mP2OPT_show_graph_pre_phase3=TRUE'] + flags
    r = run_compiler(cmd, env=env, cwd=str(src.parent), capture_output=True, text=True, errors='replace')
    out = r.stdout + r.stderr
    i = out.index('intel_cc_3.0_p98309' + chr(92) + 'bin' + chr(92) + 'mcpcom')
    i = out.rindex('\n', 0, i) + 1
    part = out[i:].split('\n\r\n')[0]
    lines = []
    for line in part.splitlines():
        line = line.strip().rstrip(chr(92)).strip()
        if not line or line.startswith('del '):
            break
        lines.append(line)
    args = [l[1:-1] if l.startswith('"') and l.endswith('"') else l for l in lines[1:]]
    return env, args

GDB = r'''set pagination off
set confirm off
set print thread-events off
python
import gdb, struct
EV = open(r'%(events)s', 'w')
EXE = open(r'C:/tools/intel_cc_3.0_p98309/bin/mcpcom.exe', 'rb').read()
IMB = 0x400000
# .text file offset == rva for this image? computed below from section table
import struct as S
pe = S.unpack_from('<I', EXE, 0x3c)[0]
nsec = S.unpack_from('<H', EXE, pe + 6)[0]
opt = S.unpack_from('<H', EXE, pe + 20)[0]
secs = []
for k in range(nsec):
    o = pe + 24 + opt + 40 * k
    vs, va, rs, ro = S.unpack_from('<IIII', EXE, o + 8)
    secs.append((va, vs, ro, rs))
def foff(v):
    r = v - IMB
    for va, vs, ro, rs in secs:
        if va <= r < va + max(vs, rs):
            return r - va + ro
    return None
TLO, THI = 0x401000, 0x7a0000
def is_ret(v):
    if not (TLO <= v < THI):
        return False
    o = foff(v)
    if o is None or o < 7:
        return False
    if EXE[o - 5] == 0xe8:
        return True
    if EXE[o - 2] == 0xff and (EXE[o - 1] >> 3) & 7 == 2:
        return True
    if EXE[o - 3] == 0xff and (EXE[o - 2] >> 3) & 7 == 2:
        return True
    if EXE[o - 6] == 0xff and (EXE[o - 5] >> 3) & 7 == 2:
        return True
    if EXE[o - 7] == 0xff and (EXE[o - 6] >> 3) & 7 == 2:
        return True
    return False
inf = gdb.selected_inferior()
def u(a):
    return S.unpack('<I', inf.read_memory(a, 4))[0]
def stack(sp, n=64, k=7):
    m = bytes(inf.read_memory(sp, 4 * n))
    out = []
    for j in range(n):
        v = S.unpack_from('<I', m, 4 * j)[0]
        if is_ret(v):
            out.append('%%x' %% v)
            if len(out) >= k:
                break
    return ','.join(out)
def cstr(a):
    b = bytes(inf.read_memory(a, 64))
    return b.split(b'\0')[0].decode('latin-1')
VEC = 0x7f7b00
seq = [0]
def ev(*f):
    seq[0] += 1
    EV.write('%%d\t' %% seq[0] + '\t'.join(str(x) for x in f) + '\n')
def opinfo(p):
    try:
        inst = u(p + 4)
        return '%%x' %% (u(inst) & 0xffff)
    except Exception:
        return '?'
class Alloc(gdb.Breakpoint):
    def stop(self):
        edx = int(gdb.parse_and_eval('$edx')) & 0xffffffff
        if edx != VEC:
            return False
        ecx = int(gdb.parse_and_eval('$ecx')) & 0xffffffff
        sp = int(gdb.parse_and_eval('$esp')) & 0xffffffff
        p = u(u(VEC + 8) + ecx * 8)
        ev('A', ecx, '%%x' %% p, stack(sp))
        return False
class Free(gdb.Breakpoint):
    def stop(self):
        sp = int(gdb.parse_and_eval('$esp')) & 0xffffffff
        if u(sp + 4) != VEC:
            return False
        i = u(sp + 8)
        p = u(u(VEC + 8) + i * 8)
        ev('F', i, '%%x' %% p, opinfo(p), stack(sp))
        return False
class Pass(gdb.Breakpoint):
    def __init__(self, loc, kind):
        gdb.Breakpoint.__init__(self, loc)
        self.kind = kind
    def stop(self):
        sp = int(gdb.parse_and_eval('$esp')) & 0xffffffff
        d = u(sp + 4)
        try:
            name = cstr(u(d))
        except Exception:
            name = '?'
        ev(self.kind, name, '%%x' %% u(sp))
        return False
class Mark(gdb.Breakpoint):
    def __init__(self, loc, name):
        gdb.Breakpoint.__init__(self, loc)
        self.name = name
    def stop(self):
        ev('M', self.name)
        EV.flush()
        return False
class Stat(gdb.Breakpoint):
    # after STAT construction installed the new operator (sol-slots: 0x5265f2); records opcode of the new op
    def stop(self):
        sp = int(gdb.parse_and_eval('$esp')) & 0xffffffff
        p = u(sp + 12)
        i = u(p)
        ev('S', i, '%%x' %% p, opinfo(p))
        return False
Alloc('*0x40c219')
Free('*0x40c2a0')
Pass('*0x531e70', 'P')
Pass('*0x531e20', 'Q')
Mark('*0x54fb1e', 'PRE2')
Mark('*0x55043d', 'PRE3')
Stat('*0x5265f2')
def done(e):
    EV.close()
gdb.events.exited.connect(done)
end
run
'''

def main():
    src = Path(sys.argv[1]).resolve()
    tag = sys.argv[2]
    rest = sys.argv[3:]
    renderer = None
    module = 'd3d.ren'
    if '--renderer' in rest:
        k = rest.index('--renderer')
        renderer = rest[k + 1]
        del rest[k:k + 2]
    if '--module' in rest:
        k = rest.index('--module')
        module = rest[k + 1]
        del rest[k:k + 2]
    env, args = mcpcom_args(src, tag, rest, renderer, module)
    gs = OUT / (tag + '.gdb')
    gs.write_text(GDB % {'events': str(OUT / (tag + '.events'))})
    (OUT / (tag + '.command.json')).write_text(json.dumps(args, indent=1))
    r = run_compiler(['C:/msys64/mingw64/bin/gdb.exe', '-batch', '-x', str(gs), '--args', tool(env, 'mcpcom.exe')] + args,
                     env=env, cwd=str(src.parent), capture_output=True, text=True, errors='replace')
    (OUT / (tag + '.out')).write_text(r.stdout + r.stderr)
    print('gdb rc', r.returncode, 'out', len(r.stdout + r.stderr), 'events', sum(1 for _ in open(OUT / (tag + '.events'))))

if __name__ == '__main__':
    main()
