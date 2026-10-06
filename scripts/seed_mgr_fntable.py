"""Seed pass (managers): name the ClientDE / ServerDE / CommonLT ... function-table targets of Blood II
engine modules from the released AppHeaders declaration order (function-pointer members).

Usage:
  python scripts/seed_mgr_fntable.py [--json build/seedpass/managers/evidence/fntables.json]

1. Member offsets: a tiny program including the released AppHeaders is compiled and linked with the
   Blood II toolchain (VC5 SP3) and prints offsetof() of every function-pointer member '(*Name)(' of
   the interface class (so padding, the CSBase vtable pointer etc. come from the compiler, not from
   counting). Full declaration text is kept as the signature.
2. Table fills: in the image, every 'mov dword ptr [reg + disp], imm32' whose imm32 is a .text address
   inside the filler range (Client.exe 0x6e04..0x7546 for ClientDE, located by the coordinator; the
   other ranges are located here by searching the densest such runs) gives slot disp -> target RVA.
3. Alignment: slot offset == member offset. Anchors: targets whose atlas name is an original
   RETURN_ERROR / string_ref name '<Interface>::<Member>' must agree with the member at that slot
   (counted: agree / conflict). A table whose anchors all agree names every other slot as
   evidence_class 'appheaders_fnptr_member' (means "implements Interface::Member").
Output rows: module, rva, size, name, signature, evidence_class, confidence, slot, anchors.
"""
import argparse, collections, json, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_IMM

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
APP = os.path.join(ROOT, 'assets', 'blood2src', 'AppHeaders')
OUT = os.path.join(ROOT, 'build', 'seedpass', 'managers', 'fntable')

# interface class, header, module, filler range (None = search)
TABLES = [
    ('ClientDE', 'client_de.h', 'Client.exe', (0x6e04, 0x7546)),
    ('ServerDE', 'server_de.h', 'Server.dll', None),
    ('ServerDE', 'server_de.h', 'Client.exe', None),
]


def class_body(text, cls):
    m = re.search(r'\bclass\s+%s\b[^{;]*\{' % cls, text)
    i = m.end(); d = 1; j = i
    while d:
        if text[j] == '{':
            d += 1
        elif text[j] == '}':
            d -= 1
        j += 1
    return text[i:j - 1]


def fnptr_members(header, cls):
    text = open(os.path.join(APP, header), encoding='latin1').read()
    body = class_body(text, cls)
    body = re.sub(r'//[^\n]*', '', body)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    out = []
    for m in re.finditer(r'([^;{}]*?\(\s*\*\s*(\w+)\s*\)\s*\([^;]*?\))\s*;', body, flags=re.S):
        out.append((m.group(2), ' '.join(m.group(1).split())))
    return out


def member_offsets(cls, header, names):
    os.makedirs(OUT, exist_ok=True)
    src = os.path.join(OUT, 'offs_%s.cpp' % cls)
    lines = ['#define protected public', '#define private public', '#include <stdio.h>', '#include <stddef.h>',
             '#include "basedefs_de.h"', '#include "%s"' % header, 'int main() {']
    for n in names:
        lines.append('printf("%s %%d\\n", (int)offsetof(%s, %s));' % (n, cls, n))
    lines += ['printf("__sizeof %%d\\n", (int)sizeof(%s));' % cls, 'return 0; }']
    open(src, 'w').write('\n'.join(lines) + '\n')
    env = toolchain_env('msvc5_sp3', None)
    exe = src[:-4] + '.exe'
    r = subprocess.run([tool(env, 'cl'), '/nologo', '/I', APP, '/I', os.path.join(ROOT, 'assets', 'blood2src', 'Misc'),
                        '/Fe' + exe, '/Fo' + src[:-4] + '.obj', src], env=env, capture_output=True, text=True,
                       errors='replace', cwd=OUT)
    if r.returncode:
        raise SystemExit(r.stdout[-3000:])
    r = subprocess.run([exe], capture_output=True, text=True)
    offs = {}
    for line in r.stdout.splitlines():
        k, v = line.split()
        offs[k] = int(v)
    return offs


def fills(module, lo, hi):
    pe = pefile.PE(os.path.join(ROOT, 'assets', 'b2.1', module), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    tlo, thi = ts.VirtualAddress, ts.VirtualAddress + ts.Misc_VirtualSize
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    code = pe.get_data(lo, hi - lo)
    out = []
    for i in md.disasm(code, lo):
        if i.mnemonic == 'mov' and len(i.operands) == 2 and i.operands[0].type == X86_OP_MEM \
                and i.operands[1].type == X86_OP_IMM and not i.operands[0].mem.index:
            v = (i.operands[1].imm & 0xffffffff) - base
            if tlo <= v < thi:
                out.append((i.operands[0].mem.disp, v, i.reg_name(i.operands[0].mem.base), i.address))
    return out


def find_filler(module, min_run=25):
    """Densest run of 'mov [reg+disp], offset code' (same base register, increasing disp)."""
    pe = pefile.PE(os.path.join(ROOT, 'assets', 'b2.1', module), fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    allf = fills(module, ts.VirtualAddress, ts.VirtualAddress + ts.Misc_VirtualSize)
    runs, cur = [], []
    for f in allf:
        if cur and (f[3] - cur[-1][3] > 16 or f[2] != cur[-1][2]):
            runs.append(cur); cur = []
        cur.append(f)
    if cur:
        runs.append(cur)
    return [r for r in runs if len(r) >= min_run]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(ROOT, 'build', 'seedpass', 'managers', 'evidence', 'fntables.json'))
    a = ap.parse_args(argv)
    atlas = collections.defaultdict(dict)
    for f in json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']:
        atlas[f['module']][int(f['rva'], 16)] = f
    result = {'tables': [], 'named_functions': []}
    for cls, header, module, rng in TABLES:
        mem = fnptr_members(header, cls)
        offs = member_offsets(cls, header, [n for n, _ in mem])
        by_off = {offs[n]: (n, sig) for n, sig in mem}
        cands = [fills(module, *rng)] if rng else find_filler(module)
        best = None
        for run in cands:
            # score: original-name anchors that agree with the member at the slot
            hits = sum(1 for d, v, r, at in run if d in by_off and atlas[module].get(v, {}).get('name') == '%s::%s' % (cls, by_off[d][0]))
            if not best or hits > best[0]:
                best = (hits, run)
        if not best:
            continue
        run = best[1]
        agree, conflict, rows = [], [], []
        for d, v, reg, at in run:
            if d not in by_off:
                continue
            n, sig = by_off[d]
            want = '%s::%s' % (cls, n)
            af = atlas[module].get(v, {})
            an = af.get('name')
            anchor = None
            original = af.get('name_evidence') in ('return_error_fnname', 'string_ref')
            if an and original and an.endswith('::' + n) and an.split('::')[0] == cls:
                agree.append((d, v, an)); anchor = 'agree'
            elif an and original and '::' in an and an.split('::')[0] == cls:
                conflict.append((d, v, an, n)); anchor = 'conflict:%s' % an
            rows.append({'module': module, 'rva': '%#x' % v, 'size': af.get('size'), 'name': want,
                         'signature': sig, 'slot': '%#x' % d, 'fill_insn': '%#x' % at,
                         'atlas_name': an, 'anchor': anchor})
        # A copy-pasted RETURN_ERROR name in the original (e.g. IsSoundDone printing GetSoundDuration)
        # shows up as an isolated conflict; the table alignment stays high with >= 10 agreeing anchors.
        conf = 'high' if len(agree) >= 10 and len(conflict) <= 2 else ('medium' if len(agree) > 3 * len(conflict) else 'low')
        for r in rows:
            r['evidence_class'] = 'appheaders_fnptr_member'
            r['confidence'] = 'medium' if str(r['anchor']).startswith('conflict') else conf
            r['name_status'] = ('original_return_error_name' if r['anchor'] == 'agree' else
                                'previously_unnamed' if not r['atlas_name'] else
                                'agrees_with_atlas' if r['atlas_name'] == r['name'] else 'differs_from_atlas')
        # a target used by several slots (shared stubs) only names "implements" for each slot
        tcount = collections.Counter(r['rva'] for r in rows)
        for r in rows:
            r['shared_target_slots'] = tcount[r['rva']]
            if tcount[r['rva']] > 1:
                r['confidence'] = 'low'
        info = {'interface': cls, 'header': header, 'module': module,
                'filler': ['%#x' % run[0][3], '%#x' % run[-1][3]], 'members': len(mem), 'slots_filled': len(rows),
                'anchors_agree': len(agree), 'anchors_conflict': len(conflict),
                'conflicts': [{'slot': '%#x' % d, 'rva': '%#x' % v, 'atlas': an, 'member': n} for d, v, an, n in conflict],
                'unnamed_before': sum(1 for r in rows if not r['atlas_name'])}
        result['tables'].append(info)
        result['named_functions'] += rows
        for r in rows:
            if r['name_status'] == 'differs_from_atlas':
                print('   differs', r['slot'], r['rva'], r['atlas_name'], '->', r['name'])
        print('%s %s: filler %s..%s, %d members, %d slots filled, anchors agree %d conflict %d, previously unnamed %d' % (
            module, cls, info['filler'][0], info['filler'][1], len(mem), len(rows), len(agree), len(conflict), info['unnamed_before']))
        for c in info['conflicts']:
            print('   conflict', c)
    os.makedirs(os.path.dirname(a.json), exist_ok=True)
    json.dump(result, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
