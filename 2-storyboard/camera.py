# Общая камера, солнце и волна огней для трёх версий: 450 кадров, 30 к/с, один кадр без склеек. Пишет data/camera.csv.
# Система: метры, X восток, Y север, Z вверх, ноль — центр основания куба на земле; центр Земли (0,0,-R).
import numpy as np, math
from scipy.interpolate import PchipInterpolator as P
R = 6371000.0; S = 1440.0; FOV = 36.0; N = 450; FPS = 30.0
HERO = np.array([719.75, -719.80, 1441.42])      # голова крайнего человека на крыше, юго-восточный угол
CUBE = np.array([95.0, 60.0, 575.0]); EARTH = np.array([0.0, 0.0, -R])
key = lambda *kv: P([k for k, _ in kv], [v for _, v in kv])
ld = key((0, math.log(1.75)), (1.15, math.log(2.15)), (1.9, math.log(5.5)), (2.7, math.log(42)), (3.5, math.log(400)), (4.25, math.log(2700)), (5.0, math.log(4000)), (8.4, math.log(4500)),
         (9.2, math.log(26000)), (9.9, math.log(9.0e5)), (10.7, math.log(1.05e7)), (11.4, math.log(1.6e7)), (15, math.log(1.75e7)))
az = key((0, 133), (1.15, 135), (2.7, 137), (5.0, 143), (8.4, 156), (9.6, 172), (10.7, 180), (15, 180))
el = key((0, -4), (1.15, -1), (2.7, 3), (4.25, 11), (5.0, 13), (8.4, 17), (9.2, 21), (9.6, 26), (9.9, 34), (10.3, 56), (10.7, 76), (11.4, 85), (15, 86))
OFF = key((0, 0), (8.5, 0), (9.2, 9), (9.75, 9), (15, 9))                                  # градусов выше цели: виден горизонт и закат
SA = key((0, 205), (8.3, 205), (9.0, 262), (9.5, 312), (9.9, 330), (10.4, 345), (11.4, 360), (15, 360))
SE = key((0, 13), (8.3, 11.5), (9.0, 7), (9.5, 1.5), (9.9, -11), (10.4, -44), (11.4, -85), (15, -85))
HOLD = 10.0
def ss(a, b, x): x = min(1, max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x)
def frame(f):
    t = f / FPS; d = math.exp(ld(t)); a, e = math.radians(az(t)), math.radians(el(t))
    dr = np.array([math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e)])
    w = ss(math.log(700), math.log(4300), math.log(d)); A = HERO * (1 - w) + CUBE * w        # от чего отсчитана камера
    pos = A + dr * d; dh = HERO - pos; Lh = np.linalg.norm(dh); dc = CUBE - pos; Lc = np.linalg.norm(dc); fi = math.acos(min(1, dh @ dc / Lh / Lc))
    m = ss(3.7, 5.0, t); g = math.radians(HOLD) * ss(1.75, 2.9, t) * (1 - m) + fi * m        # человек и угол крыши держатся в верхней трети, пока куб не вошёл целиком
    T = pos + (dh / Lh * math.sin(fi - g) + dc / Lc * math.sin(g)) / math.sin(fi) * (Lh * (1 - m) + Lc * m)
    k = ss(9.9, 11.0, t); up = np.array([0, 0, 1.0]) * (1 - k) + np.array([0, 1.0, 0]) * k
    fw = T - pos; L = np.linalg.norm(fw); fw /= L; ec = EARTH - pos; ec /= np.linalg.norm(ec); th = math.acos(min(1, fw @ ec))
    rt = np.cross(fw, up); rt /= np.linalg.norm(rt); u2 = np.cross(rt, fw); q = ss(9.8, 11.15, t)
    o = math.radians(OFF(t)) * (1 - q) - th * q * (1 if ec @ u2 < 0 else -1)                   # от «чуть выше куба» к центру Земли: куб всё время в кадре
    fw = fw * math.cos(o) + u2 * math.sin(o); T = pos + fw * (L * (1 - q) + np.linalg.norm(EARTH - pos) * q)
    if t < 11.4: sa, se = math.radians(SA(t)), math.radians(SE(t)); s = np.array([math.sin(sa) * math.cos(se), math.cos(sa) * math.cos(se), math.sin(se)])
    else:                                                                                    # солнце за Землёй, в конце выглядывает у восточного края
        back = -(pos - EARTH) / np.linalg.norm(pos - EARTH); east = np.array([1.0, 0, 0]); lim = math.asin(R / np.linalg.norm(pos - EARTH))
        ang = lim * 1.03 * ss(12.3, 14.75, t); s = back * math.cos(ang) + (east + np.array([0, .22, 0])) / np.linalg.norm([1, .22]) * math.sin(ang)
    s /= np.linalg.norm(s)
    x = min(1, max(0, (t - 12.2) / 1.85)); wave = 1.45 * (x ** 1.7 / (x ** 1.7 + (1 - x) ** 1.35 + 1e-9)) if x < 1 else math.pi   # радиус волны огней, радианы дуги от куба
    count = int(round(min(8294400000, max(1, (d / 2.2) ** 3.0554)))) if t < 6.8 else 8294400000                               # счётчик людей
    return dict(f=f, t=t, pos=pos, T=T, up=up / np.linalg.norm(up), sun=s, d=d, wave=wave, count=count)
if __name__ == '__main__':
    with open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)), 'camera.csv'), 'w', newline='\n') as o:
        o.write('frame,t,cam_x,cam_y,cam_z,target_x,target_y,target_z,up_x,up_y,up_z,fov_vertical_deg,sun_x,sun_y,sun_z,wave_rad,counter\n')
        for f in range(N):
            q = frame(f); o.write(','.join([str(f), f'{q["t"]:.5f}'] + [f'{v:.6f}' for v in (*q['pos'], *q['T'])] + [f'{v:.8f}' for v in q['up']] + [f'{FOV}'] + [f'{v:.8f}' for v in q['sun']] + [f'{q["wave"]:.6f}', str(q['count'])]) + '\n')
    print('camera.csv готов')
