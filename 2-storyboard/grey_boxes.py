# Раскадровка из простых форм: проверка камеры, слоёв, надписей и волны огней. python -X utf8 grey_boxes.py out.jpg [кадры]
import sys, math, numpy as np
import os; HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/'); DATA = HERE + '/../3-code/data'; sys.path.insert(0, HERE)
from camera import frame, R, S, HERO, EARTH, FOV
from PIL import Image, ImageDraw, ImageFont
W, H = 960, 540; F = (H / 2) / math.tan(math.radians(FOV / 2)); FB = DATA + '/font/Unbounded-ExtraBold.ttf'; FS = DATA + '/font/Unbounded-SemiBold.ttf'
C = [(70, 214, 197), (120, 168, 255), (190, 120, 255), (255, 214, 92), (255, 92, 92), (255, 150, 60)]
NM = ['Океания', 'Сев. Америка', 'Лат. Америка', 'Европа', 'Африка', 'Азия']; FL = [5, 37, 65, 72, 152, 469]
lat0, lon0 = math.radians(24.75), math.radians(55.35)
E = np.array([-math.sin(lon0), math.cos(lon0), 0]); Nn = np.array([-math.sin(lat0) * math.cos(lon0), -math.sin(lat0) * math.sin(lon0), math.cos(lat0)]); U = np.array([math.cos(lat0) * math.cos(lon0), math.cos(lat0) * math.sin(lon0), math.sin(lat0)])
a = np.fromfile(DATA + '/cities.bin', dtype=np.uint32)[1:].reshape(-1, 4); ll = a[:, :3].copy().view(np.float32).reshape(-1, 3); reg = a[:, 3]
la, lo = np.radians(ll[:, 0].astype(float)), np.radians(ll[:, 1].astype(float)); d3 = np.stack([np.cos(la) * np.cos(lo), np.cos(la) * np.sin(lo), np.sin(la)], 1)
CT = np.stack([d3 @ E, d3 @ Nn, d3 @ U], 1); ARC = np.arccos(np.clip(CT[:, 2], -1, 1)); CP = CT * R + EARTH; POP = ll[:, 2]
def draw(f):
    q = frame(f); p = q['pos']; fw = q['T'] - p; fw /= np.linalg.norm(fw); rt = np.cross(fw, q['up']); rt /= np.linalg.norm(rt); up = np.cross(rt, fw)
    def pr(P):
        v = np.asarray(P, float) - p; z = v @ fw; return (W / 2 + F * (v @ rt) / z, H / 2 - F * (v @ up) / z, z)
    day = max(0, min(1, (q['sun'][2] + .1) * 4)); im = Image.new('RGB', (W, H), tuple(int(c * (.15 + .85 * day)) for c in ((150, 176, 205) if q['d'] < 2e5 else (6, 8, 16)))); dr = ImageDraw.Draw(im)
    h = np.linalg.norm(p - EARTH); c = EARTH - p                               # диск Земли
    ys, xs = np.mgrid[0:H:4, 0:W:4]; D = fw[None, None] * F + (xs[..., None] + 2 - W / 2) * rt - (ys[..., None] + 2 - H / 2) * up; D /= np.linalg.norm(D, axis=-1, keepdims=True)
    b = D @ c; disc = b * b - (c @ c - R * R); hit = (disc > 0) & (b > 0); PH = D * (b - np.sqrt(np.maximum(disc, 0)))[..., None] + p; nn = (PH - EARTH) / R; lit = np.clip(nn @ q['sun'] * 2 + .1, 0, 1) if h > R + 3e5 else np.full(b.shape, day)
    g = np.asarray(im).copy(); big = np.repeat(np.repeat(hit, 4, 0), 4, 1); L = np.repeat(np.repeat(lit, 4, 0), 4, 1)[..., None]; col = np.array([196, 168, 122]) * L + np.array([10, 14, 26]) * (1 - L); sx = pr(p + q['sun'] * 1e9); g = np.where(big[..., None], col, g).astype(np.uint8); im = Image.fromarray(g); dr = ImageDraw.Draw(im)
    if sx[2] > 0 and 0 < sx[0] < W and 0 < sx[1] < H and not big[int(sx[1]), int(sx[0])]: dr.ellipse([sx[0] - 9, sx[1] - 9, sx[0] + 9, sx[1] + 9], fill=(255, 240, 160))
    if q['d'] < 6e5:
        def poly(pts, fill):
            z = [pr(k) for k in pts]
            if all(k[2] > .05 for k in z): dr.polygon([k[:2] for k in z], fill=fill)
        def clip(pts):                                                         # отсечь то, что за камерой
            o = []; n = len(pts)
            for i in range(n):
                A, B = np.array(pts[i], float), np.array(pts[(i + 1) % n], float); za, zb = (A - p) @ fw - .3, (B - p) @ fw - .3
                if za >= 0: o.append(A)
                if za * zb < 0: o.append(A + (B - A) * za / (za - zb))
            return o
        s = S / 2; top = S; dk = lambda c, k: tuple(int(v * k * (.35 + .65 * day)) for v in c)
        tw = [(-1390, -1033, 0, 45), (-1390, -1033, 828, 6)]; A, B = pr(tw[0][:3]), pr(tw[1][:3])
        if A[2] > 0 and q['d'] > 900: w0, w1 = F * 45 / A[2], F * 5 / B[2]; dr.polygon([(A[0] - w0, A[1]), (A[0] + w0, A[1]), (B[0] + w1, B[1]), (B[0] - w1, B[1])], fill=dk((120, 130, 145), 1))
        if clip([(-s, -s, S), (s, -s, S), (s, s, S), (-s, s, S)]): poly(clip([(-s, -s, S), (s, -s, S), (s, s, S), (-s, s, S)]), dk(C[0], 1.0))
        for i in range(6):
            bot = top - FL[i] * 1.8
            for a0, a1, k in (((-s, -s), (s, -s), .92), ((s, -s), (s, s), .5)):
                q4 = clip([(*a0, bot), (*a1, bot), (*a1, top), (*a0, top)])
                if len(q4) > 2: poly(q4, dk(C[i], k))
            top = bot
        if q['d'] < 1300:                                                       # этажи и люди у края
            for k in range(0, 260 if q['d'] > 40 else 14):
                for a0, a1 in (((-s, -s), (s, -s)), ((s, -s), (s, s))):
                    A = np.array([*a0, S - 1.8 * k]); B = np.array([*a1, S - 1.8 * k]); c2 = clip([A, B])
                    if len(c2) >= 2: dr.line([pr(c2[0])[:2], pr(c2[1])[:2]], fill=(235, 235, 235), width=1)
            if q['d'] < 60:
                for k in range(0, 12):
                    for j in range(60, -1, -1):
                        for (x, y) in ((s - .25 - .5 * j, -s + .2), (s - .25, -s + .2 + .4 * j)):
                            hgt = 1.2 + .5 * ((j * 7 + k * 3) % 5) / 5; A, B = pr((x, y, S - 1.8 * k)), pr((x, y, S - 1.8 * k + hgt))
                            if A[2] > .4 and B[2] > .4: w = F * .2 / A[2]; hh = w * .62; dr.rounded_rectangle([A[0] - w, B[1], A[0] + w, A[1]], radius=max(1, w * .6), fill=C[min(5, k // 5)], outline=(40, 40, 40)); dr.ellipse([A[0] - hh, B[1] - hh * .4, A[0] + hh, B[1] + hh * 1.6], fill=(236, 190, 150), outline=(40, 40, 40))
        def txt(P, s_m, t, col, fnt=FB, anchor='lm'):
            z = pr(P)
            if z[2] > 0:
                px = int(F * s_m / z[2])
                if 8 < px < 400: dr.text(z[:2], t, font=ImageFont.truetype(fnt, px), fill=col, anchor=anchor)
        RT, NR = np.array([.866, .5, 0]), np.array([.5, -.866, 0])            # плоскость надписей: вправо и к камере
        top = S
        for i in range(6):
            mid = top - FL[i] * .9; top -= FL[i] * 1.8; yl = 1500 - 215 * i
            if 156 + i * 7 <= f < 262:
                e = RT * 990 + np.array([0, 0, mid]); l = RT * 1190 + np.array([0, 0, yl]); dr.line([pr(e)[:2], pr(l)[:2]], fill=C[i], width=2); txt(l + RT * 25, 120, NM[i], C[i], FS)
        if 208 <= f < 278: txt(NR * 1230 + np.array([0, 0, 118]), 265, '8 300 000 000', (255, 255, 255), FB, 'mm')
        if 176 <= f < 262: txt(RT * -1720 + NR * 200 + np.array([0, 0, 930]), 128, '828 м', (255, 255, 255), FS, 'mm'); dr.line([pr(RT * -1050)[:2], pr(RT * -1050 + np.array([0, 0, S]))[:2]], fill=(255, 255, 255), width=2); txt(RT * -1090 + np.array([0, 0, 1040]), 128, '1440 м', (255, 255, 255), FS, 'rm')
    if q['d'] > 3e5:                                                           # огни городов
        v = CP - p; z = v @ fw; vis = (z > 0) & (np.einsum('ij,ij->i', CT, -v) > 0); x = (W / 2 + F * (v @ rt) / z)[vis]; y = (H / 2 - F * (v @ up) / z)[vis]; on = ARC[vis] < q['wave']; near = (q['wave'] - ARC[vis]) < .12
        g = np.asarray(im).astype(float); acc = np.zeros((H, W, 3)); ok = on & (x >= 0) & (x < W) & (y >= 0) & (y < H); cc = np.where(near[ok][:, None], np.array(C)[reg[vis][ok]], np.array([255, 206, 130])); np.add.at(acc, (y[ok].astype(int), x[ok].astype(int)), cc * (np.minimum(1, (POP[vis][ok] / 2e5) ** .45) * .9 + .06)[:, None]); im = Image.fromarray(np.clip(g + acc, 0, 255).astype(np.uint8)); dr = ImageDraw.Draw(im)
        A = pr((0, 0, 0)); k = 5 if f < 366 else 0
        if k: dr.ellipse([A[0] - 3, A[1] - 3, A[0] + 3, A[1] + 3], fill=(255, 190, 90)); dr.ellipse([A[0] - 16, A[1] - 16, A[0] + 16, A[1] + 16], outline=(255, 255, 255))
        if 334 <= f < 366: dr.text((A[0] + 26, A[1]), 'все мы', font=ImageFont.truetype(FS, 30), fill=(255, 255, 255), anchor='lm')
    if 6 <= f < 206: dr.text((W / 2, H - 52), f'{q["count"]:,}'.replace(',', ' '), font=ImageFont.truetype(FB, 46), fill=(255, 255, 255), anchor='mm', stroke_width=2, stroke_fill=(30, 40, 60))
    dr.text((8, 6), f'{f}  {q["t"]:.2f} s  d {q["d"]:,.0f} m', fill=(255, 255, 0), stroke_width=2, stroke_fill=(0, 0, 0), font_size=18); return im
if __name__ == '__main__':
    L = [int(x) for x in sys.argv[2].split(',')] if len(sys.argv) > 2 else [0, 30, 45, 60, 75, 90, 105, 120, 135, 150, 180, 215, 250, 262, 272, 282, 292, 300, 310, 320, 335, 350, 368, 376, 386, 398, 412, 428, 440, 449]
    n = 5; w, h = 480, 270; M = Image.new('RGB', (n * w, -(-len(L) // n) * h))
    for i, f in enumerate(L): M.paste(draw(f).resize((w, h), Image.LANCZOS), (i % n * w, i // n * h))
    M.save(sys.argv[1], quality=88); print(sys.argv[1], M.size)
