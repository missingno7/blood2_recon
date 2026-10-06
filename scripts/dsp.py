"""Developer Studio 5.0 .dsp parser.

Usage: python scripts/dsp.py PROJECT.dsp [CONFIG]
  Without CONFIG: list configurations.  With CONFIG (e.g. "Release AddOn"): print effective
  settings and the ordered source list as JSON.

Effective per-file flags follow msdev semantics: project "# ADD CPP" line, then a per-file block's
"# ADD CPP" options are appended and "# SUBTRACT CPP" options removed; PROP Exclude_From_Build 1
excludes the file for that configuration.
"""
import json, os, re, shlex, sys


def _split(opts):
    return shlex.split(opts, posix=False)


class Dsp:
    def __init__(self, path):
        self.path = path
        self.dir = os.path.dirname(os.path.abspath(path))
        text = open(path, encoding='latin-1').read().replace('\\\n', ' ')
        self.lines = text.splitlines()
        m = re.search(r'Name="([^"]+)"', self.lines[0])
        self.name = m.group(1)
        self.targtype = re.search(r'# TARGTYPE "([^"]+)"', text).group(1)
        self.configs = {}      # short config name -> {cpp, rsc, link, props}
        self.files = []        # [{path, group, per_config: {cfg: {add_cpp, sub_cpp, add_rsc, exclude}}}]
        self._parse()

    def _cfgname(self, s):
        m = re.search(r'"\$\(CFG\)" == "[^"]* - Win32 ([^"]+)"', s)
        return m.group(1) if m else None

    def _parse(self):
        cur = None            # active config inside !IF blocks
        in_target = False
        group = []
        fileent = None
        for ln in self.lines:
            s = ln.strip()
            if s.startswith('# Begin Target'):
                in_target, cur = True, None
                continue
            if s.startswith(('!IF', '!ELSEIF')):
                cur = self._cfgname(s)
                if not in_target and cur and cur not in self.configs:
                    self.configs[cur] = {'cpp': [], 'rsc': [], 'link': [], 'link_sub': [], 'cpp_sub': [], 'props': {}}
                continue
            if s.startswith('!ENDIF'):
                cur = None
                continue
            if not in_target:
                if cur is None:
                    continue
                c = self.configs[cur]
                if s.startswith('# ADD CPP '):
                    c['cpp'] = _split(s[len('# ADD CPP '):])
                elif s.startswith('# SUBTRACT CPP '):
                    c['cpp_sub'] = _split(s[len('# SUBTRACT CPP '):])
                elif s.startswith('# ADD RSC '):
                    c['rsc'] = _split(s[len('# ADD RSC '):])
                elif s.startswith('# ADD LINK32 '):
                    c['link'] = _split(s[len('# ADD LINK32 '):])
                elif s.startswith('# SUBTRACT LINK32 '):
                    c['link_sub'] = _split(s[len('# SUBTRACT LINK32 '):])
                elif s.startswith('# PROP ') and not s.startswith('# PROP BASE'):
                    k, _, v = s[len('# PROP '):].partition(' ')
                    c['props'][k] = v.strip().strip('"')
                continue
            if s.startswith('# Begin Group'):
                group.append(re.search(r'"([^"]*)"', s).group(1))
            elif s.startswith('# End Group'):
                group.pop()
            elif s.startswith('# Begin Source File'):
                fileent = {'path': None, 'group': '/'.join(group), 'per_config': {}}
                cur = None
            elif s.startswith('SOURCE=') and fileent is not None:
                fileent['path'] = s[len('SOURCE='):].strip().strip('"')
            elif s.startswith('# End Source File'):
                self.files.append(fileent)
                fileent, cur = None, None
            elif fileent is not None:
                key = cur or '*'
                pc = fileent['per_config'].setdefault(key, {})
                if s.startswith('# ADD CPP '):
                    pc['add_cpp'] = _split(s[len('# ADD CPP '):])
                elif s.startswith('# SUBTRACT CPP '):
                    pc['sub_cpp'] = _split(s[len('# SUBTRACT CPP '):])
                elif s.startswith('# ADD RSC '):
                    pc['add_rsc'] = _split(s[len('# ADD RSC '):])
                elif s.startswith('# PROP Exclude_From_Build'):
                    pc['exclude'] = s.split()[-1] == '1'

    def sources(self, cfg):
        """Ordered (abs_path, kind, cpp_flags|rsc_flags) for a config, honoring exclusions."""
        c = self.configs[cfg]
        out = []
        for f in self.files:
            p = os.path.normpath(os.path.join(self.dir, f['path']))
            ext = os.path.splitext(p)[1].lower()
            ov = dict(f['per_config'].get('*', {}))
            ov.update(f['per_config'].get(cfg, {}))
            if ov.get('exclude'):
                continue
            if ext in ('.c', '.cpp', '.cxx'):
                flags = [x for x in c['cpp'] if x not in c['cpp_sub']]
                if 'add_cpp' in ov:
                    # a per-file /Yc or /Yu replaces the project-level PCH mode
                    if any(x.startswith(('/Yc', '/Yu', '/YX')) for x in ov['add_cpp']):
                        flags = [x for x in flags if not x.startswith(('/Yc', '/Yu', '/YX'))]
                    flags = flags + ov['add_cpp']
                if 'sub_cpp' in ov:
                    flags = [x for x in flags if x not in ov['sub_cpp']]
                out.append((p, 'cpp', flags))
            elif ext == '.rc':
                flags = list(c['rsc'])
                extra = ov.get('add_rsc', [])
                i = 0
                while i < len(extra):   # per-file ADD RSC is additive; /l replaces the project's /l
                    if extra[i] == '/l' and '/l' in flags:
                        flags[flags.index('/l') + 1] = extra[i + 1]; i += 2; continue
                    flags.append(extra[i]); i += 1
                out.append((p, 'rc', flags))
            elif ext in ('.lib', '.obj'):
                out.append((p, 'lib', []))
        return out


def main(argv):
    d = Dsp(argv[0])
    if len(argv) == 1:
        print(d.name, d.targtype)
        for k in d.configs:
            print('  ', k)
        return
    cfg = argv[1]
    print(json.dumps({'name': d.name, 'config': cfg, 'settings': d.configs[cfg],
                      'sources': [(os.path.relpath(p, d.dir), k, f) for p, k, f in d.sources(cfg)]}, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
