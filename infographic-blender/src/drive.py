# drive.py from to width height quality out: plain Python outside Blender. Finds missing frames, waits while BUSY.txt exists, starts Blender part by part, repeats after a stop
import sys, os, subprocess, time
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
a, b, W, H = [int(x) for x in sys.argv[1:5]]; q, out = sys.argv[5], os.path.abspath(sys.argv[6]).replace('\\', '/'); ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/'); BUSY = 'BUSY.txt'; os.makedirs(out, exist_ok=True)
assert out.lower().startswith(ROOT.lower()) or os.environ.get('ANYWHERE'), 'output only inside ' + ROOT
kind = 'final' if q == 'final' else 'draft' if q == 'draft' else 'test'; part = lambda f: 'A' if f <= 118 else 'B' if f < 297 else 'C'; bad = 0
for k in ('people.pkl', 'hero.pkl', 'face_S.npz', 'face_E.npz', 'face_R.npz'): assert os.path.exists(f'{ROOT}/cache/{k}'), f'cache/{k} is missing: see README.md'
def log_killed(t1, done):
    """a launch that was stopped by force could not write its line to runs.csv: it is written here"""
    fn = ROOT + '/runs.csv'; T = [l.split(',')[0] for l in open(fn, encoding='utf-8')] if os.path.exists(fn) else []
    if done and not any(t[:2] == '20' and time.mktime(time.strptime(t, '%Y-%m-%d %H:%M:%S')) >= t1 - 2 for t in T): open(fn, 'a', encoding='utf-8').write(f"{time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(t1))},{kind},{W},{H},{q},{done[0]},{done[-1]},{len(done)},{time.time() - t1:.0f},GPU,8\n")
miss = lambda: [f for f in range(a, b + 1) if not os.path.exists(f'{out}/f{f:04d}.png')]; t0 = time.time(); said = False
while miss() and bad < 4:
    if os.path.exists(BUSY):
        if not said: print('BUSY.txt exists: waiting for the video card', flush=True); said = True
        time.sleep(15); continue
    said = False; m = miss(); p = part(m[0]); L = [f for f in m if part(f) == p]; n = len(m); env = dict(os.environ, HEAVY='1', LIMIT=os.environ.get('LIMIT', '7200'), NEED=str({'A': (4500, 5300), 'B': (3500, 4500), 'C': (1600, 1900)}[p][W > 1000])); print(f'part {p}: {len(L)} frames, {n} left', flush=True)
    t1 = time.time(); r = subprocess.run([sys.executable, ROOT + '/src/blend.py', '-P', ROOT + '/src/job.py', '--', ','.join(map(str, L)), str(W), str(H), q, out, kind], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace'); T = [l for l in r.stdout.splitlines() if l.strip() and not l.startswith(('Fra:', 'Saved', 'Time:'))]; open(out + '/log.txt', 'a', encoding='utf-8').write('\n'.join(T) + '\n'); print('\n'.join(T[-3:]), flush=True); log_killed(t1, sorted(set(L) - set(miss()))); bad = bad + 1 if len(miss()) == n and not os.path.exists(BUSY) else 0
print(f'{b - a + 1 - len(miss())} of {b - a + 1} frames ready, {time.time() - t0:.0f} s'); sys.exit(1 if miss() else 0)
