"""Seed pass (managers): extract the layout drafts of build/seedpass/managers/layouts/*.h into a table
with per-field provenance, and check every declared '+0x..' offset against the compiler.

Usage:
  python scripts/seed_mgr_layouts.py [--json build/seedpass/managers/evidence/layouts.json]

For every struct/class of the drafts, members documented as 'TYPE NAME; // +0xOFF ...' are collected
with their evidence tags ([STRICT fn ...], [INIT], [TRACK]) and name-source tags ((A) AVP2, (J) Jupiter,
(S) Shogo Mac/Linux symbol, (R) released original, (W) Server.dll worker draft, (ours)). A program
printing offsetof() of each member is compiled with the Blood II toolchain and the staging include
path, so 'compiled_offset' is the offset the strictly matching code was built with. Tracker
corroboration ([TRACK]: scripts/seed_mgr_fields.py --propagate JSONs in build/seedpass/managers/evidence)
is attached for CServerMgr (Server.dll, Client.exe) and CClientMgr (Client.exe).
"""
import argparse, json, os, re, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
MGR = os.path.join(ROOT, 'build', 'seedpass', 'managers')
HEADERS = ['servermgr_lt1.h', 'netmgr_lt1.h', 'clientmgr_lt1.h']
TRACK = {'CServerMgr': ['servermgr_fields_Server.json', 'servermgr_fields_Client.json'],
         'CClientMgr': ['clientmgr_fields_Client.json']}

MEMBER = re.compile(r'^\s+([A-Za-z_][\w<>\*\s,]*?[\s\*])\*?\s*(m_\w+|sd)(\[[^\]]*\])*\s*;\s*//\s*\+(?:0x)?([0-9a-fA-F]+)\s*(.*)$')
OPEN = re.compile(r'^\s*(?:typedef\s+)?(?:class|struct)\s+(\w+)(?:\s*:\s*public\s+\w+)?\s*$')


def parse(header):
    text = open(os.path.join(MGR, 'layouts', header), encoding='latin1').read().split('\n')
    out = []
    cur = None
    depth = 0
    for i, line in enumerate(text):
        m = OPEN.match(line)
        if not cur and m and i + 1 < len(text) and text[i + 1].strip().startswith('{'):
            cur = {'name': m.group(1), 'header': header, 'fields': []}
            out.append(cur); depth = 0; continue
        if cur:
            code = line.split('//')[0]
            depth += code.count('{') - code.count('}')
            if depth == 0 and '}' in code:
                td = re.match(r'^\s*}\s*(\w+)\s*;', line)
                if td:
                    cur['typedef'] = td.group(1)
                cur = None; continue
        if cur and depth == 1:
            mm = MEMBER.match(line)
            if mm and not mm.group(2).startswith('m_Unk'):
                comment = mm.group(5)
                # continuation comment lines
                k = i + 1
                while k < len(text) and re.match(r'^\s+//', text[k]):
                    comment += ' ' + text[k].strip()[2:].strip(); k += 1
                cur['fields'].append({'member': mm.group(2), 'type': ' '.join(mm.group(1).split()),
                                      'declared_offset': int(mm.group(4), 16), 'comment': comment,
                                      'evidence': re.findall(r'\[(STRICT[^\]]*|INIT[^\]]*|TRACK[^\]]*)\]', comment),
                                      'name_source': re.findall(r'\((A|J|S|R|W|ours|A,J|J,A|A,S|A,J,W|A,S|R/S)\)', comment)})
    return out


def compiled_offsets(structs):
    eng = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    env = toolchain_env(eng['modules']['Server.dll']['toolchain'], None)
    incs = []
    for d in ['build/seedpass/managers/layouts', 'build/seedpass/managers/src', 'build/seedpass/managers/patched_misc'] + eng['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d)]
    lines = ['#define protected public', '#define private public', '#include <stdio.h>', '#include <stddef.h>',
             '#include "clientmgr_lt1.h"', 'int main() {']
    for s in structs:
        t = s.get('typedef') or s['name']
        for f in s['fields']:
            lines.append('printf("%s %s %%d\\n", (int)offsetof(%s, %s));' % (s['name'], f['member'], t, f['member']))
    lines.append('return 0; }')
    os.makedirs(os.path.join(MGR, 'layoutcheck'), exist_ok=True)
    src = os.path.join(MGR, 'layoutcheck', 'offsets.cpp')
    open(src, 'w').write('\n'.join(lines) + '\n')
    exe = src[:-4] + '.exe'
    r = subprocess.run([tool(env, 'cl'), '/nologo', '/W1', '/D', 'WIN32', '/D', '_MBCS'] + incs +
                       ['/Fe' + exe, '/Fo' + src[:-4] + '.obj', src, '/link', '/FORCE:UNRESOLVED'],
                       env=env, capture_output=True, text=True, errors='replace', cwd=os.path.dirname(src))
    if not os.path.exists(exe):
        raise SystemExit(r.stdout[-3000:])
    r = subprocess.run([exe], capture_output=True, text=True)
    out = {}
    for line in r.stdout.splitlines():
        a, b, c = line.split()
        out[(a, b)] = int(c)
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(MGR, 'evidence', 'layouts.json'))
    a = ap.parse_args(argv)
    structs = []
    for h in HEADERS:
        structs += parse(h)
    offs = compiled_offsets(structs)
    track = {}
    for cls, files in TRACK.items():
        for f in files:
            p = os.path.join(MGR, 'evidence', f)
            if os.path.exists(p):
                for off, v in json.load(open(p))['fields'].items():
                    track.setdefault(cls, {}).setdefault(int(off, 16), []).append('%s: %d fns' % (f.split('_')[-1][:-5], v['n_functions']))
    bad = 0
    for s in structs:
        for f in s['fields']:
            f['compiled_offset'] = offs.get((s['name'], f['member']))
            f['offset_ok'] = f['compiled_offset'] == f['declared_offset']
            bad += not f['offset_ok']
            f['tracker'] = track.get(s['name'], {}).get(f['declared_offset'], [])
            f['proof'] = ('STRICT' if any(e.startswith('STRICT') for e in f['evidence']) else
                          'INIT' if any(e.startswith('INIT') for e in f['evidence']) else
                          'TRACK' if f['tracker'] or any(e.startswith('TRACK') for e in f['evidence']) else 'NONE')
            f['declared_offset'] = '%#x' % f['declared_offset']
            if f['compiled_offset'] is not None:
                f['compiled_offset'] = '%#x' % f['compiled_offset']
        n = len(s['fields'])
        print('%-18s %-16s %3d fields: STRICT %3d INIT %3d TRACK %3d NONE %3d' % (
            s['name'], s['header'], n, sum(f['proof'] == 'STRICT' for f in s['fields']), sum(f['proof'] == 'INIT' for f in s['fields']),
            sum(f['proof'] == 'TRACK' for f in s['fields']), sum(f['proof'] == 'NONE' for f in s['fields'])))
    print('declared vs compiled offset mismatches:', bad)
    json.dump({'_doc': __doc__.split('\n\n')[0], 'structs': structs}, open(a.json, 'w'), indent=1)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
