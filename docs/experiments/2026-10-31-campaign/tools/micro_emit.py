"""OURS (lane sonnet-order): VC5 emission-order micro controls (diagnostic only, not game source).
usage: python -B micro_emit.py   -> prints the object emission order of small TUs under /O2 and /O1."""
from pathlib import Path
import sys, os, re, tempfile, shutil
ROOT = next(str(p) for p in Path(os.path.abspath(__file__)).parents if (p / 'AGENTS.md').is_file())  # repository root, wherever this tool is copied
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'scripts'))
import suites, coff
from build import toolchain_env, tool, run_compiler

CASES = {
 'static_before_entry': '''
extern int ext(int);
static int helper(int n) { if(n<=0) return 0; return ext(n) + ext(n+1) + ext(n+2) + ext(n*3); }
int entry_a(int n) { return helper(n) + ext(n); }
int entry_b(int n) { return ext(n) * 2 + helper(n+1); }
''',
 'static_after_entry_proto': '''
extern int ext(int);
static int helper(int n);
int entry_a(int n) { return helper(n) + ext(n); }
int entry_b(int n) { return ext(n) * 2 + helper(n+1); }
static int helper(int n) { if(n<=0) return 0; return ext(n) + ext(n+1) + ext(n+2) + ext(n*3); }
''',
 'extern_before_entry': '''
extern int ext(int);
int helper(int n) { if(n<=0) return 0; return ext(n) + ext(n+1) + ext(n+2) + ext(n*3); }
int entry_a(int n) { return helper(n) + ext(n); }
''',
 'inline_before_entry': '''
extern int ext(int);
inline int helper(int n) { if(n<=0) return 0; return ext(n) + ext(n+1) + ext(n+2) + ext(n*3); }
int entry_a(int n) { return helper(n) + ext(n); }
int entry_b(int n) { return ext(n) * 2 + helper(n+1); }
''',
 'static_before_entry_big': '''
extern int ext(int);
static int helper(int n) { int s=0; for(int i=0;i<n;i++){ s+=ext(i); s+=ext(i+1); s+=ext(i+2);} if(s>100) return ext(s); return s+ext(n); }
int entry_a(int n) { return helper(n) + ext(n); }
int entry_b(int n) { return ext(n) * 2 + helper(n+1); }
''',
 'two_static_one_entry': '''
extern int ext(int);
static int h1(int n) { int s=0; for(int i=0;i<n;i++){ s+=ext(i); s+=ext(i+1); s+=ext(i+2);} return s; }
static int h2(int n) { int s=0; for(int i=0;i<n;i++){ s+=ext(i*2); s+=ext(i+5); s+=ext(i+7);} return s; }
int pub_first(int n) { return ext(n); }
int entry_a(int n) { return h2(n) + h1(n); }
''',
}


def run(name, text, flags):
    man = suites.manifest('engine', ROOT)
    env = toolchain_env(man['modules']['Client.exe']['toolchain'], None)
    d = tempfile.mkdtemp(prefix='emitmicro_')
    s = os.path.join(d, 'm.cpp'); open(s, 'w').write(text)
    obj = os.path.join(d, 'm.obj')
    r = run_compiler([tool(env, 'cl')] + flags.split() + ['/c', '/Fo' + obj, s], env=env, cwd=d, capture_output=True, text=True)
    if r.returncode:
        print(name, 'ERR', r.stdout[-500:]); shutil.rmtree(d, ignore_errors=True); return
    o = coff.CoffObj(open(obj, 'rb').read())
    fn = sorted((sy['section'], sy['value'], sy['name']) for sy in o.symbols
                if sy['type'] == 0x20 and sy['section'] > 0 and sy['class'] in (2, 3))
    print('%-28s %-18s %s' % (name, flags, ' < '.join(re.sub(r'^\?|@@.*$', '', n) for _, _, n in fn)))
    shutil.rmtree(d, ignore_errors=True)


for name, text in CASES.items():
    for flags in ('/nologo /MT /O2', '/nologo /MT /O1'):
        run(name, text, flags)
