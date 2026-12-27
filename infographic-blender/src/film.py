# film.py: one frame of the film: solid things (Cycles) + world (GLSL) + lights + lens + texts -> PNG
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *; import mem; mem.thrifty()
import gl, air, env, post, raster, labels, lights, look, time, bpy, OpenImageIO as oiio
XA, XB, XC = 80, 118, 297          # from XA the far parts of the walls (over 0.5-1 km away) are the photograph of the crowd, after XB all of it; from XC only planet and lights
T0, D0 = 119, 199                  # first frame with towers, with the big number
Q = dict(test=dict(a=12, b=16, s=6, m=16), draft=dict(a=16, b=24, s=8, m=20), final=dict(a=20, b=64, s=12, m=24))
def part(f): return 'A' if f <= XB else 'B' if f < XC else 'C'
S01 = lambda a, b, f: float(ss(a, b, f))
class Film:
    def __init__(s, W, H, quality='test', pt='A', threads=8, log=print, full=True, geo=True):
        q = Q[quality]; s.W, s.H, s.q, s.pt, s.log = W, H, q, pt, log; t = time.time(); s.geo = None
        if pt != 'C' and geo: import geo as G; s.G = G; s.geo = G.Geo(W, H, q['a' if pt == 'A' else 'b'], pt, threads, log, full)
        s.env = env.Env(W, H, 2048 if pt == 'A' else 4096); s.post = post.Post(W, H); s.F = raster.Flat(W, H, 16); s.S = raster.Flat(W, H, 4); s.pts = raster.GPUOffScreen(W, H, format='RGBA16F'); s.L = {}
        if pt != 'C':
            import solids; s.env.towers(s.geo.boxes if s.geo else solids.shadow_boxes())
        log('ready', round(time.time() - t, 1), 's')
    def light(s, k): 
        if k not in s.L: s.L[k] = dict(flash=lights.Flashes, stars=lights.Stars, city=lights.Cities, dot=lights.Dot, spark=lights.Sparks)[k](s.W, s.H, s.pts)
        return s.L[k]
    def points(s, f, ev):
        first = [True]
        def go(k, gain, **kw):
            if gain > 0: s.light(k).draw(f, gain / ev, clear=first[0], **kw); first[0] = False
        if 86 < f < 292 and s.pt != 'C': go('flash', 2.3 * S01(86, 100, f) * (1 - S01(262, 290, f)))
        go('stars', 1.25 * S01(279, 292, f) * (1 - .35 * S01(434, 446, f)))
        br = 1 + .10 * math.sin((f - 330) / 30 * 2 * math.pi * .8); bu = math.exp(-max(f - 366, 0) / 5.) if f >= 366 else 0.
        go('dot', (.55 * S01(270, 284, f) + .45 * S01(284, 300, f)) * br * (1 + 5 * bu) * (1 - .82 * S01(368, 392, f)), size=.75 + .25 * S01(284, 300, f) + 2.2 * bu + .35 * S01(320, 334, f) * (1 - S01(366, 376, f)))
        if f >= 366: go('city', .85 * (1 + .40 * S01(418, 446, f)))
        if 366 <= f <= 421: go('spark', .50)
        return s.pts.texture_color if not first[0] else None
    def frame(s, f, path=None):
        t0 = time.time(); g = d = None; W, H = s.W, s.H; ev = float(look.EV(f)); moon = S01(284, 292, f) * 1.6e-4 * float(look.EV(320) / look.EV(min(f, 320))); sky = bh = None; S_ = s.geo is not None and s.pt == 'A' and f < XA; B = s.pt == 'B'
        if S_: foc, ap = s.G.dof(f); sky = gl.read(s.env.run(f, 8, wide=1.12)); sky = .25 * (sky[::2, ::2] + sky[1::2, ::2] + sky[::2, 1::2] + sky[1::2, 1::2]); sky[..., 3] = 1; bh = s.env.lens_sky(1.12, ap / foc / math.tan(math.radians(18)) * H / 2 if f < 72 else 0.)
        if s.geo and not (B and f < T0): g, d = s.geo.render(f, sky)
        t1 = time.time()
        if s.pt != 'C' and f >= XA and not s.env.faces: s.env.load_faces()
        if B or f >= XA: s.env.number(f)
        fast = 105 <= f <= 142 or 255 <= f <= 296; ns = s.q['m' if fast else 's']; ns = round(ns * float(np.interp(f, [108, 118], [.5, .7]))) if fast and s.pt == 'A' else round(np.interp(f, [286, 300, 312], [s.q['m'], .7 * s.q['m'], s.q['s']])) if f > 286 else ns; src = s.env.run(f, ns, geo=g, dist=d, moon=moon, sun_disc=1 if f < 300 else .02, mode=int(S_), behind=bh, solid=1 - S01(114, 118.5, f) if s.pt == 'A' else 1., far=S01(XA, 92, f) if s.pt == 'A' else 0., cube=f >= XA and s.pt != 'C', wave=S01(108, 135, f), tint=S01(82, 124, f), sat=1 + .15 * S01(118, 150, f), glow=float(look.GLOW(f)), ev=ev, front=S01(364, 368, f) * (1 - S01(404, 420, f)))
        pts = s.points(f, ev); sun = None
        if f >= 288:
            u = lights.sun_state(f)
            if u and u['vis'] > 0: k = u['vis'] * float(look.SUN(f)); sun = ((*u['xy'], k / ev, 1.), u['col'])
        labels.draw(s.F, s.S, f); txt = s.F.draw(); sh = s.post.soft(s.S.draw())
        out = s.post.run(src, pts, txt, sh, ev=ev, frame=f, sun=sun, wb=look.WB(f), look=look.LK(f), bloom=look.BLOOM(f), shade=(.012, .02, .045, 1.25)); a = gl.read(out)[::-1, :, :3]; im = (a.clip(0, 1) * 255 + .5).astype(np.uint8)
        if path: b = oiio.ImageBuf(oiio.ImageSpec(W, H, 3, oiio.UINT8)); b.set_pixels(oiio.ROI(), np.ascontiguousarray(im)); b.write(path)
        mem.clean(); s.log('F%04d' % f, mem.mb(), 'cycles %.1f' % (t1 - t0), 'rest %.2f' % (time.time() - t1)); return im
    def close(s):
        if s.geo: s.geo.close()
