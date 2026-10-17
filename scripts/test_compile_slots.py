"""build.compile_slot caps concurrent compiler processes machine-wide: python scripts/test_compile_slots.py"""
import os, subprocess, sys, threading, time, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build

HOLD = '''
import os, sys, time
sys.path.insert(0, sys.argv[1])
import build
with build.compile_slot():
    open(sys.argv[2], 'a').write('in %f\\n' % time.time()); time.sleep(0.6)
    open(sys.argv[2], 'a').write('out %f\\n' % time.time())
'''


@unittest.skipUnless(os.name == 'nt', 'Windows byte-range locks')
class CompileSlots(unittest.TestCase):
    def test_threads_never_exceed_the_cap(self):
        os.environ['BLOOD2_COMPILE_SLOTS'] = '2'
        active, peak, lock = [0], [0], threading.Lock()

        def work():
            with build.compile_slot():
                with lock:
                    active[0] += 1; peak[0] = max(peak[0], active[0])
                time.sleep(0.2)
                with lock:
                    active[0] -= 1
        ts = [threading.Thread(target=work) for _ in range(6)]
        for t in ts: t.start()
        for t in ts: t.join()
        self.assertEqual(peak[0], 2)

    def test_processes_share_the_cap(self):
        import tempfile
        log = os.path.join(tempfile.mkdtemp(), 'slots.log')
        env = dict(os.environ, BLOOD2_COMPILE_SLOTS='1')
        ps = [subprocess.Popen([sys.executable, '-c', HOLD, os.path.dirname(os.path.abspath(__file__)), log], env=env)
              for _ in range(3)]
        for p in ps: self.assertEqual(p.wait(), 0)
        events = sorted((float(t), k) for k, t in (l.split() for l in open(log)))
        depth = peak = 0
        for _, k in events:
            depth += 1 if k == 'in' else -1; peak = max(peak, depth)
        self.assertEqual(peak, 1)


if __name__ == '__main__':
    unittest.main()
