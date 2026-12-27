# air.py: tables of the atmosphere, made once per start
from common import *; import gl
_L = {}
def sure(make, name):
    """a table is read back, checked and sent to the card again as plain data; an empty one is made anew"""
    for i in range(6):
        t, d = make()
        if np.isfinite(d).all() and np.abs(d[..., :3]).mean() > 1e-9: return gl.tex((t.width, t.height), t.format, d)
        print('empty', name, 'made again', flush=True)
    raise RuntimeError('empty ' + name)
def table(src, size, smp=None): t = gl.tex(size, 'RGBA32F'); gl.Compute(src, {'img': 'RGBA32F'}, {k: '2D' for k in smp or {}}).run(size, {'img': t}, smp or {}); return t, gl.read(t)
def luts():
    if not _L:
        a = sure(lambda: table('lut_tr.glsl', (256, 64)), 'air table 1'); _L.update(tTr=a, tMs=sure(lambda: table('lut_ms.glsl', (32, 32), {'tTr': a}), 'air table 2'))
    return dict(_L)
def land():
    if 'land' not in _L: _L['land'] = None; d = np.fromfile(DATA + '/land_8192x4096.raw', np.uint8).reshape(4096, 8192); t = gl.tex((8192, 4096), 'R8', d.astype(np.float32) / 255); t.extend_mode_x('REPEAT'); _L['land'] = t
    return _L['land']
def cam_u(c, W, H):
    r, u, f = basis(c); k = math.tan(math.radians(c['fov'] / 2)); return dict(uRes=(W, H, k * W / H, k), uR=r, uU=u, uF=f, uPc=c['pos'] / 1000, uSun=c['sun'], uEx=E_ax, uNx=N_ax, uUx=U_ax)
E0 = 20.; _E = {}
SAND = (.53, .345, .185)
def sky_env(c, w=512, h=256, tag=''):
    """radiance from every direction at the camera: float array, row 0 at the bottom (Blender's order); with a tag also the texture"""
    if 's' not in _E: _E['s'] = gl.Compute('envmap.glsl', {'img': 'RGBA32F'}, {'tTr': '2D', 'tMs': '2D'}, ['uRes', 'uPc', 'uSun', 'uAlb', 'uE0'])
    if 't' + tag not in _E: _E['t' + tag] = gl.tex((w, h), 'RGBA32F')
    s, t = _E['s'], _E['t' + tag]; s.set(uRes=(w, h), uPc=c['pos'] / 1000, uSun=c['sun'], uAlb=SAND, uE0=E0); 
    for i in range(6):
        s.run((w, h), {'img': t}, luts()); a = gl.read(t)
        if np.isfinite(a).all() and (a[..., :3].mean() > 1e-7 or c['sun'][2] < -.1): break
        print('empty sky, made again', flush=True)
    else: raise RuntimeError('empty sky')
    return (a, t) if tag else a
def sun_rgb(c, h=1.0):
    """irradiance of the direct sun at altitude h km"""
    r = 6371 + h; mu = c['sun'][2]; H = math.sqrt(6471**2 - 6371**2); rho = math.sqrt(h * (2 * 6371 + h)); d = -r * mu + math.sqrt(max(r * r * mu * mu + (6471 - r) * (6471 + r), 0)); a = 6471 - r; u = (d - a) / (rho + H - a); v = rho / H
    if 'tr' not in _E: _E['tr'] = gl.read(luts()['tTr'])
    x = np.clip(u, 0, 1) * 255; y = np.clip(v, 0, 1) * 63; i, j = int(min(x, 254)), int(min(y, 62)); fx, fy = x - i, y - j; q = _E['tr']; t = (q[j, i] * (1 - fx) + q[j, i + 1] * fx) * (1 - fy) + (q[j + 1, i] * (1 - fx) + q[j + 1, i + 1] * fx) * fy; s = mu + math.sqrt(h * (2 * 6371 + h)) / r; return t[:3] * E0 * float(ss(-.0052, .0052, s))
LOW, HIGH = np.array([.50, .50, .56]), np.array([.95, 1.0, 1.12])          # what the ground and the sky of the picture above are worth as lamps
EAST = np.array([1.55, 1.26, 1.06])
def sphere(w, h): az = (.5 - (np.arange(w) + .5) / w) * 2 * np.pi; el = ((np.arange(h) + .5) / h - .5) * np.pi; return np.stack([np.cos(el)[:, None] * np.cos(az), np.cos(el)[:, None] * np.sin(az), np.repeat(np.sin(el)[:, None], w, 1)], -1), (np.cos(el) * np.pi / h * 2 * np.pi / w)[:, None]
def east(w, h):
    """sunlit sand and bright haze opposite the shaded wall: a wide warm glow that comes from the east, a little from below"""
    D, _ = sphere(w, h); n = np.array([1., 0., -.25]); return (np.maximum(D @ (n / np.linalg.norm(n)), 0) ** 2)[..., None] * EAST
def shade_gain(c, w=256, h=128):
    """how much more light the shaded wall gets from this glow than it had when the crowd was photographed"""
    a = sky_env(c, w, h, 'e')[0][..., :3].astype(float); a[:h // 2] *= LOW; a[h // 2:] *= HIGH; D, dw = sphere(w, h); k = (np.maximum(D[..., 0], 0) * dw)[..., None]; o = (a * k).sum((0, 1)); return 1 + (east(w, h) * k).sum((0, 1)) / o
