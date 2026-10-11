"""Build BareList from ordinary source; never use the historical library as a build input."""
import argparse, json, subprocess
from pathlib import Path
import build as historical

SOURCE = 'recon/libs/barelist/BareList.cpp'
FLAGS = ['/nologo','/G5','/MT','/W3','/GX','/O2','/DWIN32','/DNDEBUG','/D_WINDOWS']


def build(root, out):
    root, out = Path(root).resolve(), Path(out).resolve()
    source = root / SOURCE
    if not source.is_file(): raise FileNotFoundError(source)
    out.mkdir(parents=True, exist_ok=True)
    (out/'Release').mkdir(exist_ok=True)
    env = historical.toolchain_env('msvc5_sp3',None)
    obj = out/'Release/BareList.obj'
    args = [historical.tool(env,'cl'),*FLAGS,'/Irecon/libs/misc/common','/Fo'+str(obj),'/c',SOURCE]
    p = subprocess.run(args,cwd=root,env=env,capture_output=True,text=True,errors='replace')
    (out/'compile.log').write_text(p.stdout+p.stderr)
    if p.returncode: raise RuntimeError('BareList source compilation failed: '+p.stdout+p.stderr)
    p = subprocess.run([historical.tool(env,'lib'),'/nologo','/out:BareList.lib',r'.\Release\BareList.obj'],
                       cwd=out,env=env,capture_output=True,text=True,errors='replace')
    (out/'archive.log').write_text(p.stdout+p.stderr)
    if p.returncode: raise RuntimeError('BareList source archive failed: '+p.stdout+p.stderr)
    return {'object':str(obj),'library':str(out/'BareList.lib'),'flags':FLAGS}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    ap.add_argument('--out',type=Path,required=True)
    a=ap.parse_args();print(json.dumps(build(a.root,a.out),indent=1))


if __name__=='__main__': main()
