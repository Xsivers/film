# env.py: runs the environment shader for a frame
from common import *; import gl, air
NCAM = 12
# clouds: cover from, cover to, streak threshold, thickness; thicker while we fly through them
_K = [0, 255, 264, 270, 278, 284, 449]; _V = np.array([(.05, .30, .12, .40), (.05, .30, .12, .40), (.0, .30, .10, .50), (-.10, .28, .06, .55), (-.06, .30, .10, .50), (.02, .30, .12, .45), (.02, .30, .12, .45)])
TE = np.array([(0.405, 1.610, 1.081, 1.), (0.814, 1.109, 1.297, 1.), (0.974, 0.854, 1.153, 1.), (1.262, 1.262, 0.880, 1.), (0.764, 0.548, 0.401, 1.), (0.845, 0.845, 0.312, 1.), (1., 1., 1., 1.)])          # correction of each layer on the shaded wall, found by tests/calib.py: the finished picture must show the colour of the layer there too
SG = lambda f: np.array([np.interp(f, [292, 299, 306, 314, 322, 330], q) for q in ((1., .66, .42, .42, .70, 1.), (1., .50, .30, .32, .62, 1.), (1., .52, .34, .36, .66, 1.))])          # while the eye opens for the night, the edge of the day is held back: it would burn out to white
def CP(f): return [np.interp(f, _K, _V[:, i]) for i in range(4)]
def atlas(a):
    """picture with six halved copies stacked on its right side"""
    a = a.astype(np.float32); h, w = a.shape[:2]; R = np.zeros((h, w * 3 // 2, 4), np.float16); R[:, :w, :3] = a; y = 0; b = a
    for k in range(1, 7):
        q = b[:b.shape[0] // 2 * 2, :b.shape[1] // 2 * 2]; b = .25 * (q[::2, ::2] + q[1::2, ::2] + q[::2, 1::2] + q[1::2, 1::2]); H_, W_ = int(h * 2.**-k + 1e-6), int(w * 2.**-k + 1e-6); y = int(h * (1 - 2.**(1 - k)) + .01); H2 = min(H_, b.shape[0], h - y); R[y:y + H2, w:w + min(W_, b.shape[1]), :3] = b[:H2, :W_]
    return R
def blue(n=128):
    """blue noise: white noise, again and again freed of its slow part and made uniform"""
    fn = f'{ROOT}/cache/blue{n}.npy'
    if os.path.exists(fn): return np.load(fn)
    x = np.random.default_rng(5).random((n, n)); q = np.fft.fftfreq(n); g = np.exp(-(np.hypot(q[:, None], q[None]) * 2 * np.pi * 1.6)**2 / 2)
    for i in range(160): y = np.fft.ifft2(np.fft.fft2(x) * (1 - g)).real; o = np.argsort(y.ravel()); x = np.empty(n * n); x[o] = (np.arange(n * n) + .5) / (n * n); x = x.reshape(n, n)
    np.save(fn, x.astype(np.float32)); return x.astype(np.float32)
class Env:
    def __init__(s, W, H, fine=4096):
        s.W, s.H = W, H; s.t = gl.tex((W, H), 'RGBA32F'); L = air.luts(); s.smp = dict(tTr=L['tTr'], tMs=L['tMs'], tLand=air.land(), tBn=gl.tex((128, 128), 'R16F', blue()))
        D = gl.Compute('dunes.glsl', {'img': 'RGBA16F'}, {}, ['uMap']); s.hi = (-.1, -.5, 9.); s.ho = (-4., 9., 44.); n = fine; s.tHi, s.tHo = gl.tex((n, n), 'RGBA16F'), gl.tex((n, n), 'RGBA16F')
        K = gl.Compute('void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); if(p.x<32&&p.y<32) imageStore(img,p,texelFetch(src,p*(textureSize(src,0).x/32)+15,0)); }', {'img': 'RGBA32F'}, {'src': '2D'}); probe = gl.tex((32, 32), 'RGBA32F')
        for t, m in ((s.tHi, s.hi), (s.tHo, s.ho)):
            for i in range(6):
                D.set(uMap=(*m, n)); D.run((n, n), {'img': t}); K.run((32, 32), {'img': probe}, {'src': t}); q = gl.read(probe)[..., 0]
                if np.isfinite(q).all() and q.std() > 1e-6: break
                print('empty desert, made again', flush=True)
            else: raise RuntimeError('empty desert')
        z = gl.tex((2, 2), 'R16F', np.zeros(4)); s.smp.update(tHi=s.tHi, tHo=s.tHo, tNum=z, tAo=z, **{k: z for k in ('tSs', 'tSk', 'tEs', 'tEk', 'tRs', 'tRk')}); s.faces = False; s.T = np.ones((8, 4)); s.zero = gl.tex((W, H), 'RGBA16F'); s.zero.clear(format='FLOAT', value=(0, 0, 0, 0)); s.far = gl.tex((W, H), 'RG32F'); s.far.clear(format='FLOAT', value=(1e9, 0))
        sm = {k: '2D' for k in ('tSkB', 'tBn', 'tTr', 'tMs', 'tLand', 'tHi', 'tHo', 'tNum', 'tAo', 'tSky', 'tGeo', 'tDist', 'tSs', 'tSk', 'tEs', 'tEk', 'tRs', 'tRk')}
        s.c = gl.Compute('env.glsl', {'img': 'RGBA32F'}, sm, ['uRes', 'uN', f'uCam:{NCAM * 4}', 'uSun', 'uMoon', 'uMo', 'uAg', 'uEx', 'uNx', 'uUx', 'uE1', 'uE2', 'uE3', 'uHi', 'uHo', 'uNt', 'uTw:72', 'uDg', 'uTx', 'uAo', 'uE0', 'uEs', 'uWs', 'uWe', 'uCl', 'uLe', 'uCd', 'uCp', 'uMd', 'uSk', 'uWv', 'uGl', 'uDu', 'uWf', 'uTi:8', 'uTe:7', 'uFe', 'uSg', 'uGb', 'uOff'], n=192)
        w = np.array([.83, .55, 0]); w /= np.linalg.norm(w); s.c.set(uEx=E_ax, uNx=N_ax, uUx=U_ax, uE1=w, uE2=(-w[1], w[0], 0), uE3=(0, 0, 1), uHi=s.hi, uHo=s.ho, uE0=(air.E0, .55), uNt=0, uDg=0, uTx=(1, 1), uAo=(1, 1)); s.tw = []
    def load_faces(s):
        for f in 'SER':
            z = np.load(f'{ROOT}/cache/face_{f}.npz'); es = z['es'].astype(np.float32); M = 0.
            for q, k in (('sun', 's'), ('sky', 'k')):          # one picture at a time: the arrays are as large as all other data together
                a = z[q].astype(np.float32)
                if f == 'S' and q == 'sun': a = np.minimum(a, 2.4, out=a)
                if f == 'R': m = (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4; m = (np.roll(m, 1, 0) + np.roll(m, -1, 0) + np.roll(m, 1, 1) + np.roll(m, -1, 1)) / 4; a = np.minimum(a, 1.6 * m.repeat(2, 0).repeat(2, 1) + .35 * a.mean((0, 1)))          # single glints (sun in glossy hair) would be stretched into dashes on the roof seen at a low angle
                if f != 'E': M = M + a[::3, ::3] / (es * air.E0 / air.sun_rgb(row(150)) if q == 'sun' else air.E0)
                a /= es if q == 'sun' else air.E0; a = atlas(a); w_, h_ = a.shape[1], a.shape[0]; a = np.ascontiguousarray(a[..., :3]); s.smp[f't{f}{k}'] = gl.tex((w_, h_), 'R11F_G11F_B10F', a); del a
            if f != 'E': s.__dict__['m' + f] = np.asarray(M, np.float32)
        # colour of every layer as a share of its light: photograph against the brief
        T = np.ones((8, 4)); lum = lambda c: c @ np.array([.2126, .7152, .0722]); z = 0; H = s.mS.shape[0]; wb = np.array([.98, 1., 1.12])
        for i, (_, n, _) in enumerate(LAYERS): a_, b_ = int((800 - z - n + .5) / 801 * H), int((800 - z) / 801 * H); z += n; m = s.mS[max(a_, 0):max(b_, a_ + 1)].mean((0, 1)) * wb; t = REG_LIN[i] * .92 + .03; T[i, :3] = np.clip((t / lum(t)) / (m / lum(m)), .3, 3.) ** .60
        m = s.mR.mean((0, 1)) * wb; t = REG_LIN[0] * .92 + .03; T[6, :3] = np.clip((t / lum(t)) / (m / lum(m)), .3, 3.) ** .55; T[3, :3] *= (1.46, 1.28, .98); s.T = T; s.c.set(uTe=TE); print('layer tints', T[:7, :3].round(2).tolist()); s.faces = True; s.es0 = s.skyE(row(150)); s.c.set(uFe=air.shade_gain(row(150))); del s.mS, s.mR
    def skyE(s, c):
        """light of the sky on flat ground (sun of irradiance 1) and the sky picture for the reflections"""
        g = dict(c); g['pos'] = np.array([0, 0, 5.]); a, t = air.sky_env(g, 256, 128, 'g'); v = (np.arange(128) + .5) / 128 * np.pi - np.pi / 2; up = v > 0; s.smp['tSky'] = t; return (a[up][..., :3] * (np.sin(v[up]) * np.cos(v[up]))[:, None, None]).sum((0, 1)) * (np.pi / 128) * (2 * np.pi / 256) / air.E0
    def number(s, f):
        """mask of the digits for shadows, dust, darkening of the sand"""
        if not hasattr(s, 'nt'): import numtex; s.nt = numtex.NumTex(); s.smp['tAo'], s.ao = s.nt.ao()
        import solids; on = f >= 200; m, top = s.nt.mask(f) if on else (s.smp['tNum'], 260.); s.smp['tNum'] = m; dust = float(on and f < 262) * (1 - float(ss(236, 262, f))); s.c.set(uDg=(float(on), 1230., solids.DEPTH, top), uTx=(s.nt.W, top), uAo=(*s.ao, float(ss(208, 214, f))), uDu=(f, dust, 1310., solids.DEPTH / 2))
    def lens_sky(s, wide, r):
        """the picture just computed (wide = wider than the view), seen through the open lens: r = radius of the disc in pixels"""
        if not hasattr(s, 'dc'): s.dc = gl.Compute('disc.glsl', {'img': 'RGBA16F'}, {'src': '2D'}, ['uRes']); s.tB = gl.tex((s.W, s.H), 'RGBA16F')
        s.dc.set(uRes=(s.W, s.H, wide, r)); s.dc.run((s.W, s.H), {'img': s.tB}, {'src': s.t}); return s.tB
    def towers(s, tw): a = np.zeros((72, 4)); a[:len(tw)] = tw; s.c.set(uTw=a, uNt=len(tw))
    def run(s, f, spp=8, open_=None, geo=None, dist=None, moon=0., sun_disc=1., clouds=1., clear=1., lens=(0, 0), wide=1., mode=0, solid=1., cube=False, wave=0., sat=1., glow=0., ev=1., far=0., front=0., tint=0., behind=None):
        c = row(f); k = math.tan(math.radians(c['fov'] / 2)) * wide; C = []; open_ = shutter(f) if open_ is None else open_
        for i in range(NCAM): q = row(f + ((i + .5) / NCAM - .5) * open_); r, u, w = basis(q); C += [np.r_[q['pos'] / 1000, 0], np.r_[r, 0], np.r_[u, 0], np.r_[w, 0]]
        Es = s.skyE(c)
        S_ = air.sun_rgb(c, .7) / air.E0; ws = max(-c['sun'][1], 0) * S_ * np.array([.42, .20, .09]) / np.pi + Es * .10 / np.pi; we = Es * np.array([.20, .13, .09]) / np.pi + S_ * .02 / np.pi; s.Es, s.Sun = Es, S_
        cd = np.array([0, 0, 720.]) - c['pos']; cd /= np.linalg.norm(cd); md = np.array([-.62, .42, .66]); md /= np.linalg.norm(md)
        s.c.set(uRes=(s.W, s.H, k * s.W / s.H, k), uN=(spp, NCAM, 4000. * sun_disc, f), uCam=np.array(C), uSun=c['sun'], uMoon=md, uMo=(np.array([.62, .80, 1.]) + (1 - float(ss(302, 322, f))) * np.array([.05, .12, .80])) * moon, uAg=np.array([.13, .36, 1.]) * moon * .0040 * float(ss(304, 321, f)), uEs=Es, uWs=ws, uWe=we, uCl=(clouds, clear * float(ss(258, 266, f)), math.cos(math.radians(4.5)), math.cos(math.radians(17))), uLe=lens, uCd=cd, uCp=CP(f), uMd=(mode, solid, cube, far), uSk=Es / s.es0 if s.faces else 1., uWv=(f / 30, wave, sat), uGl=(1., .56, .20, glow), uWf=(c['wave'], front, float(np.interp(f, [264, 280, 300, 316], [1., .48, .48, 1.])), float(np.interp(f, [264, 280, 290, 297], [0., .040, .040, 0.])))); gb = float(np.interp(f, [287, 294, 300, 308, 316, 326], [0., .06, .11, .12, .07, 0.])); s.c.set(uSg=SG(f), uGb=(*(np.array([1., .43, .15]) * gb / ev), .0085 if gb > 0 else 0.)); s.T[7] = tint; s.c.set(uTi=s.T); s.c.run((s.W, s.H), {'img': s.t}, {**s.smp, 'tSkB': behind or s.zero, 'tGeo': geo or s.zero, 'tDist': dist or s.far}, tile=256); return s.t
