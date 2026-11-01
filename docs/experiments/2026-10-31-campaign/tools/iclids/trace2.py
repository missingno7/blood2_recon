"""OURS diagnostic (lane opus-iclids, round 2): trace the CSE DAG emission of the installed, unmodified ICL 3.0
mcpcom.exe under GDB. Logs, per CSE region emission (0x5b1350): the worklist pushes (0x5c1b40 into the routine's two
LIFO stacks A/B), every pop (A: 0x5b1508, B: 0x5b14c8) with the node's old operation (inst pointer, opcode, old id),
and every new statement id (0x5b15c0 normal, 0x5b15f0 region terminator). Also logs id frees with their inst pointer
(old id <- inst) and pass starts. Diagnostic only; never a gate input.
python trace2.py SRC TAG [--renderer TU_OBJ] [--module M]  -> trace/TAG.e2 (tsv), trace/TAG.out"""
from pathlib import Path
import sys, json
LANE = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(LANE / 'tools')]
import trace as T

GDB = r'''set pagination off
set confirm off
set print thread-events off
python
import gdb, struct as S
EV = open(r'%(events)s', 'w')
inf = gdb.selected_inferior()
def u(a):
    return S.unpack('<I', inf.read_memory(a, 4))[0]
def b(a):
    return S.unpack('<B', inf.read_memory(a, 1))[0]
def cstr(a):
    x = bytes(inf.read_memory(a, 64))
    return x.split(b'\0')[0].decode('latin-1')
VEC = 0x7f7b00
seq = [0]
st = {'A': 0, 'B': 0}
def ev(*f):
    seq[0] += 1
    EV.write('%%d\t' %% seq[0] + '\t'.join(str(x) for x in f) + '\n')
def reg(n):
    return int(gdb.parse_and_eval('$' + n)) & 0xffffffff
def nodeinfo(n):
    try:
        kind = u(n)
        inst = u(n + 0x2c)
        op = (u(inst) & 0xff) if inst else -1
        deg = u(n + 0x18)
        f4d = b(n + 0x4d); f4f = b(n + 0x4f)
        return '%%x\t%%d\t%%x\t%%x\t%%d\t%%d%%d' %% (n, kind, inst, op if op >= 0 else 0xfff, deg, f4d, f4f)
    except Exception:
        return '%%x\t?' %% n
class EB(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        st['A'] = sp - 0x3c
        st['B'] = sp - 0x28
        ev('EB', '%%x' %% u(sp + 4))
        return False
class Push(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        lst = u(sp + 4)
        if lst == st['A']:
            w = 'A'
        elif lst == st['B']:
            w = 'B'
        else:
            return False
        ev('PU', w, '%%x' %% u(sp), nodeinfo(u(sp + 8)))
        return False
class Pop(gdb.Breakpoint):
    def __init__(self, loc, w):
        gdb.Breakpoint.__init__(self, loc)
        self.w = w
    def stop(self):
        ev('PO', self.w, nodeinfo(reg('eax')))
        return False
class New(gdb.Breakpoint):
    def __init__(self, loc, w):
        gdb.Breakpoint.__init__(self, loc)
        self.w = w
    def stop(self):
        p = reg('eax')
        ev('NW', self.w, u(p), '%%x' %% u(p + 4))
        return False
class Free(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        if u(sp + 4) != VEC:
            return False
        i = u(sp + 8)
        p = u(u(VEC + 8) + i * 8)
        inst = u(p + 4)
        ev('F', i, '%%x' %% inst, '%%x' %% (u(inst) & 0xff))
        return False
class Alloc(gdb.Breakpoint):
    def stop(self):
        if reg('edx') != VEC:
            return False
        ev('A', reg('ecx'))
        return False
class Pass(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        try:
            name = cstr(u(u(sp + 4)))
        except Exception:
            name = '?'
        ev('P', name)
        return False
class Mark(gdb.Breakpoint):
    def __init__(self, loc, name):
        gdb.Breakpoint.__init__(self, loc)
        self.name = name
    def stop(self):
        ev('M', self.name)
        return False
EB('*0x5b1350')
Push('*0x5c1b40')
Pop('*0x5b1508', 'A')
Pop('*0x5b14c8', 'B')
New('*0x5b15c0', 'N')
New('*0x5b15f0', 'T')
Free('*0x40c2a0')
Alloc('*0x40c219')
Pass('*0x531e70')
Mark('*0x54fb1e', 'PRE2')
Mark('*0x55043d', 'PRE3')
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
    env, args = T.mcpcom_args(src, tag, rest, renderer, module)
    gs = T.OUT / (tag + '.gdb2')
    gs.write_text(GDB % {'events': str(T.OUT / (tag + '.e2'))})
    r = T.run_compiler(['C:/msys64/mingw64/bin/gdb.exe', '-batch', '-x', str(gs), '--args', T.tool(env, 'mcpcom.exe')] + args,
                       env=env, cwd=str(src.parent), capture_output=True, text=True, errors='replace')
    (T.OUT / (tag + '.out')).write_text(r.stdout + r.stderr)
    print('gdb rc', r.returncode, 'events', sum(1 for _ in open(T.OUT / (tag + '.e2'))))


if __name__ == '__main__':
    main()
