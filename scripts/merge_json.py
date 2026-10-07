"""Git merge driver for keyed JSON indexes (recon/provenance.json): three-way merge by key.

Registered by .gitattributes (`recon/provenance.json merge=jsonkeys`) plus, once per clone:
  git config merge.jsonkeys.driver "python scripts/merge_json.py %O %A %B"
Keys added on either side are kept, keys deleted on one side (unchanged on the other) are dropped,
equal edits merge, and a value changed differently on both sides is a real conflict: the driver then
leaves ours in place, prints the paths and exits 1 so git reports the conflict.
"""
import json, sys


def merge(o, a, b, path, conflicts):
    if isinstance(a, dict) and isinstance(b, dict):
        base = o if isinstance(o, dict) else {}
        out = {}
        for k in list(a) + [k for k in b if k not in a]:
            if k in a and k in b:
                out[k] = merge(base.get(k), a[k], b[k], path + '/' + k, conflicts)
            elif k in a:
                if not (k in base and base[k] == a[k]):     # unless deleted on theirs
                    out[k] = a[k]
            elif not (k in base and base[k] == b[k]):       # unless deleted on ours
                out[k] = b[k]
        return out
    if a == b or b == o:
        return a
    if a == o:
        return b
    conflicts.append(path)
    return a


def main(base_path, ours_path, theirs_path):
    load = lambda p: json.load(open(p, encoding='utf-8'))
    raw = open(ours_path, encoding='utf-8').read()
    conflicts = []
    merged = merge(load(base_path), json.loads(raw), load(theirs_path), '', conflicts)
    indent = 1 if raw.startswith('{\n "') else 2
    with open(ours_path, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(merged, f, indent=indent, ensure_ascii=False)
        f.write('\n')
    if conflicts:
        print('merge_json: conflicting values at', ', '.join(conflicts), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(*sys.argv[1:4]))
