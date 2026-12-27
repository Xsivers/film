# common.py: data, camera, coordinates, small maths. World = brief's metres; Scene = World - O (origin at the hero's corner of the roof: best float precision there)
import numpy as np, os, math
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/'); DATA = os.path.dirname(ROOT) + '/data'
O = np.array([720., -720., 1440.])
R_E = 6371000.0
LAT0, LON0 = math.radians(24.75), math.radians(55.35)
RT = np.array([0.866, 0.5, 0.]); NR = np.array([0.5, -0.866, 0.])
E_ax = np.array([-math.sin(LON0), math.cos(LON0), 0.])
N_ax = np.array([-math.sin(LAT0) * math.cos(LON0), -math.sin(LAT0) * math.sin(LON0), math.cos(LAT0)])
U_ax = np.array([math.cos(LAT0) * math.cos(LON0), math.cos(LAT0) * math.sin(LON0), math.sin(LAT0)])
NX, NY, NZ = 2880, 3600, 800; CX, CY, CZ = .5, .4, 1.8
LAYERS = [('Океания', 5, '#46D6C5'), ('Сев. Америка', 37, '#78A8FF'), ('Лат. Америка', 65, '#BE78FF'), ('Европа', 72, '#FFD65C'), ('Африка', 152, '#FF5C5C'), ('Азия', 469, '#FF963C')]
def srgb2lin(c): c = np.asarray(c, float); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def lin2srgb(c): c = np.clip(np.asarray(c, float), 0, None); return np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-9) ** (1 / 2.4) - .055)
def hexc(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)])
REG_LIN = [srgb2lin(hexc(h)) for _, _, h in LAYERS]          # index = region id of cities.bin as well (0 Oceania .. 5 Asia)
_r = np.array([[float(x) for x in l.split(',')] for l in open(DATA + '/camera.csv').read().split('\n')[1:] if l])
NF = len(_r)
def row(f):
    """camera row at a (fractional) frame, linear between neighbours"""
    f = min(max(f, 0), NF - 1); i = int(math.floor(f)); j = min(i + 1, NF - 1); a = f - i; r = _r[i] * (1 - a) + _r[j] * a
    return dict(pos=r[2:5], tgt=r[5:8], up=r[8:11] / np.linalg.norm(r[8:11]), fov=r[11], sun=r[12:15] / np.linalg.norm(r[12:15]), wave=r[15], counter=r[16])
def basis(c):
    """right, up, forward of the camera"""
    f = c['tgt'] - c['pos']; f /= np.linalg.norm(f); r = np.cross(f, c['up']); r /= np.linalg.norm(r); return r, np.cross(r, f), f
def project(p, c, W=1920, H=1080):
    """world point(s) -> pixel x, y, depth"""
    r, u, f = basis(c); d = np.asarray(p, float) - c['pos']; z = d @ f; k = H / 2 / math.tan(math.radians(c['fov'] / 2)); return W / 2 + k * (d @ r) / z, H / 2 - k * (d @ u) / z, z
def ss(a, b, x): t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def lerp(a, b, t): return a + (b - a) * t
def latlon_dir(lat, lon):
    """unit vector in world axes (X east, Y north, Z up at the cube) of a place on the globe, degrees"""
    la, lo = np.radians(lat), np.radians(lon); e = np.stack([np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.sin(la)], -1); return np.stack([e @ E_ax, e @ N_ax, e @ U_ax], -1)

def shutter(f):
    """share of a frame the shutter stays open: half, as in cinema; half of that when the camera falls back, less still at its fastest (a person moves ten times his own width between two pictures there), so that people stay people and do not turn into streaks"""
    return .5 - .26 * float(ss(48, 62, f)) - .09 * float(ss(78, 88, f)) + .35 * float(ss(105, 134, f))
