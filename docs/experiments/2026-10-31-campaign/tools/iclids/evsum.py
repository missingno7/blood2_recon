"""OURS diagnostic (lane opus-iclids): summarise a trace.py event log.
python evsum.py TAG [--routine N] [--ids a,b,c] [--passes] [--between PASS1 PASS2]
Events: A idx ptr stack | F idx ptr opcode stack | S idx ptr opcode | P/Q passname ret | M PRE2/PRE3."""
import sys, argparse
from pathlib import Path
LANE = Path(__file__).resolve().parents[1]


def load(tag):
    ev = []
    for line in open(LANE / 'trace' / (tag + '.events'), encoding='latin-1'):
        f = line.rstrip('\n').split('\t')
        ev.append(f)
    return ev


def routines(ev):
    """split into routines: each routine = events from its first alloc of id 0 (fresh table) .. next."""
    marks = [i for i, e in enumerate(ev) if e[1] == 'M' and e[2] == 'PRE2']
    out = []
    for k, m in enumerate(marks):
        # start: walk back to the previous PRE3 marker (or 0)
        start = 0
        for j in range(m, -1, -1):
            if ev[j][1] == 'M' and ev[j][2] == 'PRE3':
                start = j + 1
                break
        end = len(ev)
        for j in range(m, len(ev)):
            if ev[j][1] == 'M' and ev[j][2] == 'PRE3':
                end = j
                break
        out.append((start, m, end))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tag')
    ap.add_argument('--routine', type=int, default=0)
    ap.add_argument('--ids', default='')
    ap.add_argument('--passes', action='store_true')
    ap.add_argument('--full', action='store_true')
    ap.add_argument('--from-pre2', action='store_true')
    a = ap.parse_args()
    ev = load(a.tag)
    rs = routines(ev)
    print('routines (start, PRE2, PRE3):', rs)
    s, m, e = rs[a.routine]
    if a.from_pre2:
        s = m
    ids = set(int(x) for x in a.ids.split(',') if x)
    cur = 'pre'
    stats = []
    for e_ in ev[s:e]:
        k = e_[1]
        if k == 'P':
            cur = e_[2]
            stats.append([cur, 0, 0, [], []])
            if a.full:
                print('== PASS', cur)
        elif k == 'M':
            print('== MARK', e_[2])
            stats.append([e_[2], 0, 0, [], []])
        elif k in 'AF':
            if not stats:
                stats.append(['pre', 0, 0, [], []])
            i = int(e_[2])
            if k == 'A':
                stats[-1][1] += 1
                stats[-1][3].append(i)
            else:
                stats[-1][2] += 1
                stats[-1][4].append(i)
            if a.full or (ids and i in ids):
                print(' ', e_[0], k, i, e_[3], e_[4] if len(e_) > 4 else '', e_[5] if len(e_) > 5 else '')
        elif k == 'S' and (a.full or (ids and int(e_[2]) in ids)):
            print(' ', e_[0], 'S', e_[2], 'op', e_[4])
    if a.passes:
        for name, na, nf, al, fl in stats:
            if na or nf:
                print('%-40s alloc %4d free %4d' % (name, na, nf))
                print('    F:', ' '.join(map(str, fl[:400])))
                print('    A:', ' '.join(map(str, al[:400])))


if __name__ == '__main__':
    main()
