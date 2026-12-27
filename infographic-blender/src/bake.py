# bake.py: photographs the crowd once, person by person, for the wide shots: from the real scene (8.3 billion figures, path traced), sun and sky apart,
# then unrolls the photographs into face-space pictures: walls 1 person x 1/4 floor per texel. Run: blend.py -P src/bake.py -- spp
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *; import geo as G, air, bpy, time, OpenImageIO as oiio
a = sys.argv[sys.argv.index('--') + 1:]; SPP = int(a[0]) if a else 96; OUT = ROOT + '/cache/'; log = lambda *x: print(*x, flush=True)
SHOTS = {'wall': (150, 4.6, 2, 2), 'roof': (262, 7.0, 2, 1)}           # frame whose camera is used, zoom against 1080p, tiles
g = G.Geo(1920, 1080, SPP, 'A', 8, log, True, False); sc = g.sc; vl = bpy.context.view_layer; cy = sc.cycles; cy.use_denoising = False; sc.render.use_motion_blur = False; sc.render.film_transparent = True; g.cam.data.dof.use_dof = False
for n in ('sun', 'sky'): vl.lightgroups.add(name=n)
g.li.o.lightgroup = 'sun'; sc.world.lightgroup = 'sky'; sc.render.use_border = True; sc.render.use_crop_to_border = True
def shoot(name):
    f, zm, nx, ny = SHOTS[name]; c = row(f); W, H = round(1920 * zm), round(1080 * zm); sc.render.resolution_x, sc.render.resolution_y = W, H; g.li.set(c); g.crowd.animate(f, c['pos'] - O); g.hero.pose(f, c['pos'] - O); sc.frame_set(f)
    P = np.array([(x, y, z) for x in (-720, 720) for y in (-720, 720) for z in ((0, 1442) if name == 'wall' else (1440, 1442))], float); x, y, _ = project(P, c, W, H); x0, x1, y0, y1 = int(x.min()) - 4, int(x.max()) + 5, int(y.min()) - 4, int(y.max()) + 5; x0 = max(x0, 0); IM = {k: np.zeros((y1 - y0, x1 - x0, 3), np.float32) for k in ('sun', 'sky')}; log(name, 'picture', x1 - x0, 'x', y1 - y0)
    xs = np.linspace(x0, x1, nx + 1).round().astype(int); ys = np.linspace(y0, y1, ny + 1).round().astype(int)
    for i in range(nx):
        for j in range(ny):
            t = time.time(); r = sc.render; r.border_min_x, r.border_max_x = xs[i] / W, xs[i + 1] / W; r.border_min_y, r.border_max_y = 1 - ys[j + 1] / H, 1 - ys[j] / H; r.filepath = g.path; bpy.ops.render.render(write_still=True); b = oiio.ImageBuf(g.path)
            for k in range(b.nsubimages):
                u = oiio.ImageBuf(g.path, k, 0); nm = u.spec().channelnames[0]
                for q in IM:
                    if f'Combined_{q}' in nm: d = u.get_pixels(oiio.FLOAT)[..., :3]; h, w = ys[j + 1] - ys[j], xs[i + 1] - xs[i]; hh, ww = min(h, d.shape[0]), min(w, d.shape[1]); IM[q][ys[j] - y0:ys[j] - y0 + hh, xs[i] - x0:xs[i] - x0 + ww] = d[:hh, :ww]; sz = d.shape
            log(' tile', i, j, 'size', sz[:2], 'wanted', h, w, round(time.time() - t, 1), 's')
    return IM, (x0, y0, W, H), c
def pick(im, x, y):
    """bilinear; pixel centres at .5"""
    x, y = x - .5, y - .5; h, w = im.shape[:2]; x = np.clip(x, 0, w - 1.001); y = np.clip(y, 0, h - 1.001); i, j = x.astype(int), y.astype(int); u, v = (x - i)[..., None], (y - j)[..., None]; return (im[j, i] * (1 - u) + im[j, i + 1] * u) * (1 - v) + (im[j + 1, i] * (1 - u) + im[j + 1, i + 1] * u) * v
def unroll(IM, geom, c, at, rows, cols):
    """at(row numbers) -> world points; done in strips to stay small in memory"""
    x0, y0, W, H = geom; R = {k: np.zeros((rows, cols, 3), np.float16) for k in IM}
    for r in range(0, rows, 128):
        P = at(np.arange(r, min(r + 128, rows))); x, y, _ = project(P.reshape(-1, 3), c, W, H); sh = P.shape[:2]
        for k, im in IM.items(): R[k][r:r + sh[0]] = pick(im, (x - x0).reshape(sh).astype(np.float32), (y - y0).reshape(sh).astype(np.float32))
    return R
def save(name, D, c):
    es = air.sun_rgb(c); np.savez(OUT + f'face_{name}.npz', sun=D['sun'], sky=D['sky'], es=es); log('saved', name, D['sun'].shape, 'mean sun', (D['sun'][::7, ::7].astype(float).mean((0, 1)) / es).round(4), 'sky', D['sky'][::7, ::7].astype(float).mean((0, 1)).round(4))
def grid(u, v, f): U, V_ = np.meshgrid(u, v); return np.stack(f(U, V_), -1)
t0 = time.time(); IM, ge, c = shoot('wall'); zz = lambda r: (r + .5) * .45
save('S', unroll(IM, ge, c, lambda r: grid(-720 + .5 * (np.arange(2880) + .5), zz(r), lambda X, Z: (X, np.full_like(X, -720.), Z)), 3204, 2880), c)
save('E', unroll(IM, ge, c, lambda r: grid(-720 + .4 * (np.arange(3600) + .5), zz(r), lambda Y, Z: (np.full_like(Y, 720.), Y, Z)), 3204, 3600), c); del IM
IM, ge, c = shoot('roof'); save('R', unroll(IM, ge, c, lambda r: grid(-720 + (np.arange(1440) + .5), -720 + (r + .5), lambda X, Y: (X, Y, np.full_like(X, 1440.9))), 1440, 1440), c); g.close(); log('bake done', round(time.time() - t0), 's')
