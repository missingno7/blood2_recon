"""OURS diagnostic (lane opus-iclids, round 3): float literal pool entries of the installed, unmodified ICL 3.0
mcpcom.exe under GDB. Logs pass starts, routine dump marks and every literal creation:
  C1 = 0x5db5a0 (per-constant creator, no dedup; 0.0/1.0 may be skipped under flags 0x7f7140/0x7f7148),
  C2 = 0x5e9bf0 (deduplicating creator: lookup in table [0x788890] at 0x5e9c38),
  PK = new il2floatpacket number (0x5db6aa / 0x5e9c94 calls with the incremented counter 0x7f7190).
python trace3.py SRC TAG [--renderer TU_OBJ] [--module M]  -> trace/TAG.e3, trace/TAG.out"""
from pathlib import Path
import sys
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
def reg(n):
    return int(gdb.parse_and_eval('$' + n)) & 0xffffffff
def cstr(a):
    x = bytes(inf.read_memory(a, 64))
    return x.split(b'\0')[0].decode('latin-1')
seq = [0]
def ev(*f):
    seq[0] += 1
    EV.write('%%d\t' %% seq[0] + '\t'.join(str(x) for x in f) + '\n')
def fl(bits):
    return '%%g' %% S.unpack('<f', S.pack('<I', bits))[0]
def stack(sp, n=48, k=6):
    m = bytes(inf.read_memory(sp, 4 * n))
    out = []
    for j in range(n):
        v = S.unpack_from('<I', m, 4 * j)[0]
        if 0x401000 <= v < 0x7a0000:
            out.append('%%x' %% v)
            if len(out) >= k:
                break
    return ','.join(out)
class C1(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        n = u(sp + 4)
        t = u(n) & 0x7ff
        ev('C1', '%%x' %% n, '%%x' %% t, fl(u(n + 0xc)), '%%x' %% u(n + 0xc), u(0x7f7140), u(0x7f7144), u(0x7f7148), stack(sp))
        return False
class C2(gdb.Breakpoint):
    def stop(self):
        sp = reg('esp')
        ctx = u(sp + 4)
        n = u(sp + 8)
        t = u(n) & 0x7ff
        ev('C2', '%%x' %% ctx, '%%x' %% n, '%%x' %% t, fl(u(n + 0xc)), '%%x' %% u(n + 0xc), '%%x' %% u(0x788890), stack(sp))
        return False
class Look(gdb.Breakpoint):
    def stop(self):
        ev('LK', reg('eax'))
        return False
class Pk(gdb.Breakpoint):
    def __init__(self, loc, w):
        gdb.Breakpoint.__init__(self, loc)
        self.w = w
    def stop(self):
        sp = reg('esp')
        ev('PK', self.w, u(sp + 4))
        return False
class Pass(gdb.Breakpoint):
    def __init__(self, loc, kind):
        gdb.Breakpoint.__init__(self, loc)
        self.kind = kind
    def stop(self):
        sp = reg('esp')
        try:
            name = cstr(u(u(sp + 4)))
        except Exception:
            name = '?'
        ev(self.kind, name)
        return False
class Mark(gdb.Breakpoint):
    def __init__(self, loc, name):
        gdb.Breakpoint.__init__(self, loc)
        self.name = name
    def stop(self):
        ev('M', self.name)
        return False
C1('*0x5db5a0')
Mark('*0x5d0910', 'RESET')
C2('*0x5e9bf0')
Look('*0x5e9c3d')
Pk('*0x5db6aa', 'c1')
Pk('*0x5e9c94', 'c2')
Pass('*0x531e70', 'P')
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
    gs = T.OUT / (tag + '.gdb3')
    gs.write_text(GDB % {'events': str(T.OUT / (tag + '.e3'))})
    r = T.run_compiler(['C:/msys64/mingw64/bin/gdb.exe', '-batch', '-x', str(gs), '--args', T.tool(env, 'mcpcom.exe')] + args,
                       env=env, cwd=str(src.parent), capture_output=True, text=True, errors='replace')
    (T.OUT / (tag + '.out')).write_text(r.stdout + r.stderr)
    print('gdb rc', r.returncode, 'events', sum(1 for _ in open(T.OUT / (tag + '.e3'))))


if __name__ == '__main__':
    main()
