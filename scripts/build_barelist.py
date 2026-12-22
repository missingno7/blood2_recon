"""Build BareList from ordinary source; never use the historical library as a build input."""
import argparse, hashlib, json, subprocess
from pathlib import Path
import build as historical
import suites

SOURCE = suites.migrated_path(suites.LEGACY_BARELIST_SOURCE)
FLAGS = ['/nologo','/G5','/MT','/W3','/GX','/O2','/DWIN32','/DNDEBUG','/D_WINDOWS']
HEADER = suites.migrated_path(suites.LEGACY_BARELIST_HEADER)


def _hash(data):
    return hashlib.sha256(data).hexdigest()


def measurement_inputs(root, out):
    """Only the reviewed, one-header source is eligible for in-run reuse."""
    source = root / suites.migrated_path(suites.LEGACY_BARELIST_SOURCE, root)
    header = root / suites.migrated_path(suites.LEGACY_BARELIST_HEADER, root)
    expected = ('53488f222a23efcb810a701edc3d8b8dbc1dcd3339ce32c81e8e819579c71bc8',
                '54df1e6d2f9dcd852bd76ce605fa369bb5407bac41deb91566c7a45ed88cc3b3')
    local = source.with_name(header.name)
    if (local != header and local.exists()) or tuple(_hash(p.read_bytes()) for p in (source, header)) != expected:
        return None
    env = historical.toolchain_env('msvc5_sp3', None)
    if any(env.get(k) for k in ('CL', '_CL_', 'LINK', '_LINK_', 'B2_CL_DIR', 'B2_LINK_DIR')):
        return None
    tools = tuple(Path(historical.tool(env, name)).resolve() for name in ('cl', 'lib'))
    dependencies = sorted({p for tool in tools for p in tool.parent.iterdir()
                           if p.is_file() and p.suffix.lower() in ('.exe', '.dll')})
    return _hash(json.dumps([str(root), str(out), expected, FLAGS, [str(p) for p in tools],
                             [(str(p), _hash(p.read_bytes())) for p in dependencies], env],
                            sort_keys=True).encode())


def archive_identity(out):
    """Compare every archive byte except archive and ordinary COFF timestamps."""
    data = bytearray((out / 'BareList.lib').read_bytes())
    obj = (out / 'Release/BareList.obj').read_bytes()
    if not data.startswith(b'!<arch>\n') or obj[:2] != b'\x4c\x01':
        return None
    offset, members = 8, 0
    while offset < len(data):
        body = offset + 60
        if data[body - 2:body] != b'`\n':
            return None
        size = int(data[offset + 48:offset + 58])
        end = body + size
        if size < 0 or end > len(data):
            return None
        data[offset + 16:offset + 28] = b' ' * 12
        if bytes(data[offset:offset + 16]).rstrip() not in (b'/', b'//'):
            if data[body:end] != obj:
                return None
            data[body + 4:body + 8] = b'\0' * 4
            members += 1
        offset = end + (size & 1)
    if members == 1 and offset == len(data):
        return _hash(data)


class MeasurementBuilds:
    """Reuse after two independent builds agree for exactly the same active inputs."""
    def __init__(self, root, out, rebuild=False):
        self.root, self.out = Path(root).resolve(), Path(out).resolve()
        self.rebuild = rebuild
        self.previous = None
        self.verified = False
        self.builds = self.reuses = 0

    def identity(self):
        try:
            return archive_identity(self.out)
        except (OSError, ValueError):
            return None

    def inputs(self):
        if not self.rebuild:
            try:
                return measurement_inputs(self.root, self.out)
            except OSError:
                pass  # The regular build still diagnoses missing or inaccessible inputs.
        return None

    def ensure(self):
        key = self.inputs()
        if key and self.verified and self.previous == (key, self.identity()):
            self.reuses += 1
            return
        build(self.root, self.out)
        self.builds += 1
        identity = self.identity() if key and self.inputs() == key else None
        self.verified = identity is not None and self.previous == (key, identity)
        self.previous = (key, identity) if identity is not None else None


def build(root, out):
    root, out = Path(root).resolve(), Path(out).resolve()
    rel = suites.migrated_path(suites.LEGACY_BARELIST_SOURCE, root)
    header = suites.migrated_path(suites.LEGACY_BARELIST_HEADER, root)
    source = root / rel
    if not source.is_file(): raise FileNotFoundError(source)
    out.mkdir(parents=True, exist_ok=True)
    (out/'Release').mkdir(exist_ok=True)
    env = historical.toolchain_env('msvc5_sp3',None)
    obj = out/'Release/BareList.obj'
    args = [historical.tool(env,'cl'),*FLAGS,'/I'+Path(header).parent.as_posix(),'/Fo'+str(obj),'/c',rel]
    p = subprocess.run(args,cwd=root,env=env,capture_output=True,text=True,errors='replace')
    (out/'compile.log').write_text(subprocess.list2cmdline(args) + '\n' + p.stdout + p.stderr)
    if p.returncode: raise RuntimeError('BareList source compilation failed: '+p.stdout+p.stderr)
    args = [historical.tool(env,'lib'),'/nologo','/out:BareList.lib',r'.\Release\BareList.obj']
    p = subprocess.run(args,cwd=out,env=env,capture_output=True,text=True,errors='replace')
    (out/'archive.log').write_text(subprocess.list2cmdline(args) + '\n' + p.stdout + p.stderr)
    if p.returncode: raise RuntimeError('BareList source archive failed: '+p.stdout+p.stderr)
    return {'object':str(obj),'library':str(out/'BareList.lib'),'flags':FLAGS}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    ap.add_argument('--out',type=Path,required=True)
    a=ap.parse_args();print(json.dumps(build(a.root,a.out),indent=1))


if __name__=='__main__': main()
