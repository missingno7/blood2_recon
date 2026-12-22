"""Run every test of the repository: each test class in its own process, eight at a time.

  python scripts/run_tests.py [NAME...]        all tracked test files, or only the classes whose module.class contains a NAME

unittest itself lists the classes, so one that inherits from a shared fixture is not missed. The publication and
clean build tests build whole trees; each runs in a process of its own."""
import json, os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ONE_BY_ONE = ('PromotionPublishTests', 'CleanBuildTests')
SLOW = 60                                       # seconds; a class above this is listed with its time
LIST = """import json, sys, unittest
out = {}
def walk(suite):
    for t in suite:
        if isinstance(t, unittest.TestSuite): walk(t)
        else: out.setdefault(type(t).__name__, []).append(t.id().split('.')[-1])
sys.argv = sys.argv[:1]
walk(unittest.defaultTestLoader.loadTestsFromName(%r))
print(json.dumps(out))"""


def jobs_of(rel):
    """[(label, directory, command)] of the test file REL."""
    path = ROOT / rel
    base = [sys.executable, '-B']
    r = subprocess.run(base + ['-c', LIST % path.stem], cwd=path.parent, capture_output=True, text=True)
    classes = json.loads(r.stdout.splitlines()[-1]) if r.returncode == 0 and r.stdout.strip() else {}
    if not classes:                             # a plain script, or a file that does not load: its own run reports it
        return [(rel, path.parent, base + [str(path)])]
    names = []
    for c, tests in classes.items():
        names += ['%s.%s.%s' % (path.stem, c, t) for t in tests] if c in ONE_BY_ONE else ['%s.%s' % (path.stem, c)]
    return [(n, path.parent, base + ['-m', 'unittest', n]) for n in names]


def main(wanted):
    start = time.time()
    listed = subprocess.run(['git', 'ls-files'], cwd=ROOT, capture_output=True, text=True, check=True).stdout.split('\n')
    files = [f for f in listed if re.search(r'(^|/)test_[^/]*\.py$', f)]
    with ThreadPoolExecutor(min(8, max(2, (os.cpu_count() or 4) // 3))) as pool:
        jobs = [j for js in pool.map(jobs_of, files) for j in js if not wanted or any(w in j[0] for w in wanted)]
        jobs.sort(key=lambda j: not any(c in j[0] for c in ONE_BY_ONE))         # the long ones first

        def run(job):
            t = time.time()
            p = subprocess.run(job[2], cwd=job[1], capture_output=True, text=True)
            return job[0], p.returncode, time.time() - t, p.stderr
        total = failed = 0
        for done in as_completed([pool.submit(run, j) for j in jobs]):
            label, code, seconds, err = done.result()
            ran = re.search(r'^Ran (\d+) test', err, re.M)
            total += int(ran[1]) if ran else 0
            failed += bool(code)
            if code:
                print('FAILED %s\n%s' % (label, err[-1500:]), flush=True)
            elif seconds > SLOW:
                print('%4.0f s %s' % (seconds, label), flush=True)
    print('%d files, %d processes, %d tests, %d failed, %.0f s' % (len(files), len(jobs), total, failed, time.time() - start))
    return bool(failed) or not jobs


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
