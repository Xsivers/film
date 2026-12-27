# crowd.py: 8 294 400 000 people. A block of 40 x 40 x 10 = 16 000 different figures is one mesh; 45 663 instances of it make the outer part of the cube,
# the inside, where no eye reaches, is filled with 29 546 larger blocks of 256 000 simple figures (three balls each: legs, body, head).
# The corner block, where the camera starts, is made of separate animated figures (heads, eyes, bodies, arms on their own joints); the hero takes the last cell.
from common import *; from cyc import *; import people, mats, pickle, bpy, time; from nodes import *
BX, BY, BZ = 40, 40, 10; NBLK = BX * BY * BZ
def table(seed=11):
    """who stands in cell (i % 40, j % 40, k % 10): the same person for every level of detail"""
    r = np.random.default_rng(seed); n = NBLK; j, i, k = np.meshgrid(np.arange(BY), np.arange(BX), np.arange(BZ)); i, j, k = [x.transpose(1, 0, 2).ravel() if 0 else x.ravel() for x in (i, j, k)]
    c = i + BX * j + BX * BY * k; o = np.argsort(c); i, j, k = i[o], j[o], k[o]; f = r.random(n) < .5; kid = r.random(n) < .2
    hm = np.array([0, 1, 5, 6, 9, 10, 11, 12, 14, 15]); wm = np.array([.15, .12, .09, .09, .06, .19, .11, .09, .06, .04]); hf = np.array([2, 3, 4, 7, 8, 13, 5, 11, 10, 15]); wf = np.array([.13, .15, .10, .05, .10, .15, .08, .11, .09, .04]); hk = np.array([0, 1, 2, 5, 6, 7, 8, 10, 11, 12]); wk = np.array([.11, .10, .10, .08, .08, .10, .08, .15, .11, .09])
    P = lambda a, w: r.choice(a, n, p=w / w.sum()); h = np.where(kid, P(hk, wk), np.where(f, P(hf, wf), P(hm, wm))); bm = np.array([0, 1, 3, 4, 5, 6, 7]); bw = np.array([.24, .17, .09, .13, .11, .16, .10]); bf = np.array([0, 1, 2, 3, 4, 5, 6, 7]); fw = np.array([.15, .13, .24, .10, .11, .09, .12, .06]); b = np.where(np.isin(h, [2, 3, 4, 7, 8, 13]), P(bf, fw), P(bm, bw)); b[h == 12] = 1; b[(h == 13) & (b == 7)] = 3
    arm = np.array([0, 0, 1, 0, 2, 1, 0, 1])[b]; arm = np.where((b == 0) & (r.random(n) < .55), 1, arm); pose = r.choice(5, n, p=[.80, .055, .055, .045, .045]); H = np.where(kid, r.uniform(1.05, 1.36, n), r.uniform(1.45, 1.72, n)); yaw = np.radians(35 + r.uniform(-30, 30, n))
    hs = np.where(kid, .82 + .10 * (H - 1.05) / .31, np.clip(H / 1.62, .93, 1.055)); top = np.array([.225, .235, .215, .215, .275, .255, .265, .215, .22, .20, .225, .295, .25, .225, .235, .265])[h]; hc = H - top * hs; bz = (hc - .165 * hs) / (people.HC - .165); bxy = np.where(kid, .80 + .1 * (H - 1.05) / .31, .5 * bz + .5)
    return dict(i=i, j=j, k=k, head=h, body=b, arm=arm, pose=pose, H=H, yaw=yaw, hs=hs, hc=hc, bz=bz, bxy=bxy, ph=r.uniform(0, 2 * np.pi, (n, 3)), sp=r.uniform(.7, 1.3, n), eye=r.integers(0, 90, n), dx=r.uniform(-.018, .018, (n, 2)), kid=kid)
def phone_mesh(): v, f = [], []; b = np.array([[x, y, z] for x in (-.036, .036) for y in (-.005, .005) for z in (-.075, .075)]); t = np.array([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]]); return b.astype(np.float32), t, np.full(8, people.DARK, np.uint8)
def coarse(L):
    """third level: a third of the triangles, for the people behind the first rows"""
    from people import decimate
    for k, l in L.items():
        if 3 in l or k.startswith('eye'): continue
        V_, T_, P_ = l[2]; R = [[], [], []]; o = 0
        for q in np.unique(P_):
            t = T_[P_[T_[:, 0]] == q]; u, ix = np.unique(t, return_inverse=True); t = ix.reshape(-1, 3)
            if len(t) > 8:
                me = bpy.data.meshes.new('t'); me.from_pydata(V_[u].tolist(), [], t.tolist()); ob = bpy.data.objects.new('t', me); bpy.context.scene.collection.objects.link(ob); m = ob.modifiers.new('d', 'DECIMATE'); m.ratio = max(.30, 6 / len(t)); dg = bpy.context.evaluated_depsgraph_get(); e = ob.evaluated_get(dg).to_mesh(); e.calc_loop_triangles(); v = np.array([x.co[:] for x in e.vertices], np.float32); t = np.array([x.vertices[:] for x in e.loop_triangles], np.int32); ob.to_mesh_clear(); bpy.data.objects.remove(ob); bpy.data.meshes.remove(me)
            else: v = V_[u]
            if len(t): R[0].append(v); R[1].append(t + o); R[2].append(np.full(len(v), q, np.uint8)); o += len(v)
        l[3] = tuple(np.concatenate(x) for x in R)
def parts_of(P, s, t=None, cam=None, lively=True):
    """joints: for persons s (indices into the table) gives per part: library name index source, position relative to the feet, quaternion, scale. t in seconds animates"""
    n = len(s); yaw = P['yaw'][s]; bz, bxy, hs, hc = P['bz'][s], P['bxy'][s], P['hs'][s], P['hc'][s]; ph, sp = P['ph'][s], P['sp'][s]; pose = P['pose'][s]; T = 0. if t is None else t; k = 1. if t is not None else 0.
    lean = k * .022 * np.sin(ph[:, 0] + T * 1.7 * sp); nod = k * .015 * np.sin(ph[:, 1] + T * 1.3 * sp); bob = k * .006 * np.sin(ph[:, 2] + T * 2.4 * sp); q = qmul(qmul(qz(yaw), qy(lean)), qx(nod)); at = lambda v: qrot(q, v)
    z = np.zeros(n); out = []; yr = z if cam is None else np.clip((np.arctan2(cam[:, 0], -cam[:, 1]) - yaw + np.pi) % (2 * np.pi) - np.pi, -.7, .7) * .85; pi = z if cam is None else np.clip(np.arctan2(cam[:, 2] - hc, np.hypot(cam[:, 0], cam[:, 1])), -.35, .5) * .7
    qh = qmul(q, qmul(qmul(qz(yr + k * .05 * np.sin(ph[:, 1] * 2 + T * .8)), qx(-pi)), qy(k * .05 * np.sin(ph[:, 2] + T * 1.1 * sp)))); nk = np.stack([z, z + .012, hc - .17 * hs + bob], -1); hp = at(nk) + qrot(qh, np.stack([z, z - .012, .17 * hs], -1)); S = np.stack([hs] * 3, -1)
    out.append(('head', P['head'][s], hp, qh, S)); out.append(('eye', None, hp, qh, S)); out.append(('body', P['body'][s], at(np.stack([z, z, bob * .3], -1)), q, np.stack([bxy, bxy, bz], -1)))
    a = P['arm'][s]; sh = np.stack([.150 * bxy, z, 1.0 * bz], -1); sa = np.stack([.5 * (bxy + bz)] * 3, -1); wav = k * .24 * np.sin(ph[:, 0] + T * 2 * np.pi * 2.1 * sp)
    for side, sg in (('L', 1), ('R', -1)):
        up = (pose == (1 if sg > 0 else 2)) | (pose == 3) | ((pose == 4) & (sg > 0)); swing = .12 + .05 * np.sin(ph[:, 1]) + k * .03 * np.sin(ph[:, 1] + T * 1.9 * sp); rx = .10 * np.sin(ph[:, 2] * 3); ql = qmul(qy(-sg * swing), qx(rx)); qu = qmul(qz(np.where(pose == 4, -1.15, .1) * sg), qy(sg * np.where(pose == 4, 0, wav - .10))); qa = np.where(up[:, None], qu, ql); v = np.where(up, np.where(a == 1, 4, 3), a); out.append(('arm' + side, v, at(sh * np.array((sg, 1, 1))), qmul(q, qa), sa))
    ip = np.nonzero(pose == 4)[0]; W = people.WH + np.array((0, -.012, .105)); pp = at(sh)[ip] + qrot(qmul(q, qz(z - 1.15))[ip], W[None] * sa[ip]); out.append(('phone', ip, pp, qmul(q, qx(z - .15))[ip], sa[ip])); return out
def plain(P, s, ft):
    """the simplest person, 14 triangles: a head and a body. For those who stand so deep inside that nobody can see them"""
    n = len(s); hs, hc, w = P['hs'][s], P['hc'][s], P['bxy'][s]; a = P['yaw'][s][:, None] + np.arange(3) * 2 * np.pi / 3; z = np.zeros((n, 3)); lo = np.stack([np.cos(a) * .24 * w[:, None], np.sin(a) * .19 * w[:, None], z + .04], -1); hi = lo * (.80, .80, 0) + np.stack([z, z, z + (hc - .15 * hs)[:, None]], -1)
    o = np.array([(1, 0, 0), (0, 1, 0), (-1, 0, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)]) * (.125, .135, .150); hd = o[None] * hs[:, None, None] + np.stack([0 * hc, 0 * hc, hc], -1)[:, None]; V_ = np.concatenate([lo, hi, hd], 1) + ft[s][:, None]
    t = np.array([(i, (i + 1) % 3, 3 + (i + 1) % 3) for i in range(3)] + [(i, 3 + (i + 1) % 3, 3 + i) for i in range(3)] + [(6 + i, 6 + (i + 1) % 4, 10) for i in range(4)] + [(6 + (i + 1) % 4, 6 + i, 11) for i in range(4)]); T_ = (t[None] + (np.arange(n) * 12)[:, None, None]).reshape(-1, 3).astype(np.int32)
    return V_.reshape(-1, 3).astype(np.float32), T_, (s[:, None] * 16. + np.array([people.TOP] * 6 + [people.HAIR] * 6)).ravel().astype(np.float32)
class Crowd:
    def __init__(s, sc, full=True, log=print, gloss=True):
        t0 = time.time(); s.gloss = gloss; s.P = P = table(); Lb = pickle.load(open(ROOT + '/cache/people.pkl', 'rb'))
        if 3 not in Lb['head00']: coarse(Lb); pickle.dump(Lb, open(ROOT + '/cache/people.pkl', 'wb'))
        Lb['phone'] = {1: phone_mesh(), 2: phone_mesh()}; s.names = sorted(Lb); s.ix = {n: i for i, n in enumerate(s.names)}
        def objs(lod, m, tag):
            R = []
            for n in s.names: V_, T_, p_ = Lb[n][lod]; q = V_.copy(); q[:, 0] = abs(q[:, 0]); bl = np.exp(-((q - np.array((.108, -.125, -.052)))**2 / np.array((.034, .05, .026))**2).sum(1)) if n.startswith('head') else np.zeros(len(V_)); R.append(tri_mesh(tag + n, V_, T_, m, {'paint': p_, 'blush': bl}))
            return R
        nm = mats.near_mat(); s.near = Instances(sc, 'near', objs(1, nm, 'n_')); s.inner = Instances(sc, 'inner', objs(2, nm, 'i_'))
        edge = (P['i'] >= BX - 9) | (P['j'] < 9) | (P['k'] == BZ - 1); hero = (P['i'] == BX - 1) & (P['j'] == 0) & (P['k'] == BZ - 1); s.sel = np.nonzero(edge & ~hero)[0]; inn = np.nonzero(~edge)[0]
        s.org = np.array([-20., 0., -18. + 1.8]); s.place(s.inner, inn, None, None); s.block(sc, Lb)
        x, y, z = np.meshgrid(np.arange(NX // BX), np.arange(NY // BY), np.arange(NZ // BZ), indexing='ij'); m = ~((x == NX // BX - 1) & (y == 0) & (z == NZ // BZ - 1))
        shell = (x == NX // BX - 1) | (y == 0) | (z == NZ // BZ - 1); big = ~shell & (x < 68) & (y < 89); org = lambda q: np.stack([x[q] * 20. - 1440, y[q] * 16., z[q] * 18. - 1440 + 1.8], -1).astype(np.float32)
        pts = org(m & ~big if full else m & shell); s.points(sc, pts, s.blk, 'blocks'); n = len(pts) * NBLK; tr = len(pts) * s.ntri
        if full: q = org(big & (x % 4 == 0) & (y % 4 == 1)); s.points(sc, q, s.balls(sc), 'inside', True); n += len(q) * 16 * NBLK; log('inside', len(q), 'blocks of', 16 * NBLK, 'simple figures')
        s.count = n + len(s.sel) + len(inn) + 1; log('people', f'{s.count:,}'.replace(',', ' '), 'blocks', len(pts), 'separate', len(s.sel), 'triangles', f'{tr:,}', 'built in', round(time.time() - t0, 1), 's')
    def feet(s, k): P = s.P; return s.org + np.stack([(P['i'][k] + .5) * CX + P['dx'][k, 0], (P['j'][k] + .5) * CY + P['dx'][k, 1], P['k'][k] * CZ], -1)
    def place(s, I, sel, t, cam):
        P = s.P; ft = s.feet(sel); pos, idx, rot, scl, cell, lz = [], [], [], [], [], []; cw = np.stack([P['i'][sel] + NX - BX, P['j'][sel], P['k'][sel] + NZ - BZ], -1).astype(np.float32); shut = np.zeros(len(sel), int) if t is None else ((t * 30 * .97 + P['eye'][sel]) % 90 < 4).astype(int)
        for nm, v, p, q, sc_ in parts_of(P, sel, t, None if cam is None else cam - ft):
            if nm == 'phone': a, i = v, np.full(len(v), s.ix['phone'])
            else:
                a = np.arange(len(sel)); lut = {'head': 'head%02d', 'body': 'body%02d', 'armL': 'arm%dL', 'armR': 'arm%dR', 'eye': 'eye%d'}[nm]; tab = np.array([s.ix.get(lut % q_, 0) for q_ in range(16)]); i = tab[shut if nm == 'eye' else v]
            pos.append(ft[a] + p); idx.append(i); rot.append(q); scl.append(sc_); cell.append(cw[a]); lz.append(ft[a, 2])
        I.set(np.concatenate(pos), np.concatenate(idx), np.concatenate(rot), np.concatenate(scl), cell=np.concatenate(cell), lz=np.concatenate(lz))
    def animate(s, f, cam): s.place(s.near, s.sel, f / 30, np.asarray(cam)[None])
    def block(s, sc, Lb):
        P = s.P; al = np.arange(NBLK); ft = np.stack([(P['i'] + .5) * CX + P['dx'][:, 0], (P['j'] + .5) * CY + P['dx'][:, 1], P['k'] * CZ], -1); V_, T_, A_ = [], [], []; o = 0
        front = (P['j'] <= 3) | (P['i'] >= BX - 4) | (P['k'] == BZ - 1); deep = (P['j'] >= 7) & (P['i'] <= BX - 8) & (P['k'] < BZ - 1)          # rows that can be seen well; the others are coarser and have no eyes; from the eighth row on only plain figures
        for nm, v, p, q, sc_ in parts_of(P, al):
            who = v if nm == 'phone' else al; var = np.zeros(len(who), int) if nm in ('phone', 'eye') else v; lut = {'head': 'head%02d', 'body': 'body%02d', 'armL': 'arm%dL', 'armR': 'arm%dR', 'eye': 'eye%d', 'phone': 'phone'}[nm]
            for x in np.unique(var):
                for lod in (2, 3):
                    w = np.nonzero((var == x) & (front[who] == (lod == 2)) & ~deep[who])[0]
                    if not len(w) or (lod == 3 and nm in ('eye', 'phone')): continue
                    m, tr, pt = Lb[lut % x if '%' in lut else lut][lod]; r = qrot(q[w][:, None], (m[None] * sc_[w][:, None]).astype(np.float64)) + (ft[who[w]] + p[w])[:, None]; V_.append(r.reshape(-1, 3).astype(np.float32)); T_.append((tr[None] + (o + np.arange(len(w)) * len(m))[:, None, None]).reshape(-1, 3).astype(np.int32)); A_.append((who[w][:, None] * 16. + pt[None]).ravel().astype(np.float32)); o += len(w) * len(m)
        v, t, a = plain(P, np.nonzero(deep)[0], ft); V_.append(v); T_.append(t + o); A_.append(a); mt = s.block_mat()
        V_, T_, A_ = np.concatenate(V_), np.concatenate(T_), np.concatenate(A_); s.ntri = len(T_); s.blk = tri_mesh('block', V_, T_, mt, {'pid': A_}); del V_, T_, A_
    def block_mat(s):
        m, t = material('block'); pid = t.floor(t.attr('pid') + .5); c = t.floor(pid / 16. + .001); paint = pid - c * 16.; k = t.floor(c / 1600. + .0001); c2 = c - k * 1600.; j = t.floor(c2 / 40. + .001); i = c2 - j * 40.
        L = V(t, t.n.new('ShaderNodeObjectInfo').outputs['Location'], True); b = t.floor((L + (1440., 0., 1438.2)) * (1 / .5, 1 / .4, 1 / 1.8) + (.5, .5, .5)); cell = b + t.xyz(i, j, k); pos = t.geo(); lz = L[2] + k * 1.8; s.nodeT = t
        G = t.group(mats.person(), dict(cell=cell, paint=paint, height=pos[2] - lz, sector=mats.sector(t, cell))); d = t.new('ShaderNodeBsdfDiffuse', {0: G['color']}, None); gl = t.new('ShaderNodeBsdfGlossy', {'Color': (1, 1, 1), 'Roughness': G['rough']}, None); lw = t.new('ShaderNodeFresnel', {'IOR': 1.42}) * .28; mx = t.new('ShaderNodeMixShader', {0: lw}, None); t.l.new(d.outputs[0], mx.inputs[1]); t.l.new(gl.outputs[0], mx.inputs[2]); t.l.new((mx if s.gloss else d).outputs[0], t.outn.inputs[0]); return m
    def balls(s, sc):
        """256 000 figures of three balls as one cloud of points: a fifteenth of the memory of the simplest triangles"""
        P = s.P; ft = np.stack([(P['i'] + .5) * CX + P['dx'][:, 0], (P['j'] + .5) * CY + P['dx'][:, 1], P['k'] * CZ], -1); k = P['H'] / 1.62; z = np.zeros(NBLK); v = np.concatenate([ft + np.stack([z, z, h], -1) for h in (.26 * k, .80 * k, P['hc'])]); r = np.concatenate([.20 * k, .235 * k, .145 * P['hs']]); d = np.array([(x * 20., y * 16., 0.) for x in range(4) for y in range(4)])
        me = bpy.data.meshes.new('balls'); q = (v[None] + d[:, None]).reshape(-1, 3).astype(np.float32); me.vertices.add(len(q)); me.vertices.foreach_set('co', q.ravel()); me.attributes.new('rad', 'FLOAT', 'POINT').data.foreach_set('value', np.tile(r, 16).astype(np.float32)); return bpy.data.objects.new('balls', me)
    def points(s, sc, pts, ob, nm, cloud=False):
        """an object whose points carry copies of another one"""
        col = bpy.data.collections.new(nm + '_lib'); col.objects.link(ob); pm = bpy.data.meshes.new(nm); pm.vertices.add(len(pts)); pm.vertices.foreach_set('co', pts.ravel()); po = bpy.data.objects.new(nm, pm); sc.collection.objects.link(po)
        g = bpy.data.node_groups.new(nm, 'GeometryNodeTree'); I = g.interface; I.new_socket('Geometry', in_out='INPUT', socket_type='NodeSocketGeometry'); I.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry'); N = g.nodes; gi, go, ip, oi = N.new('NodeGroupInput'), N.new('NodeGroupOutput'), N.new('GeometryNodeInstanceOnPoints'), N.new('GeometryNodeObjectInfo'); oi.inputs['Object'].default_value = ob; oi.inputs['As Instance'].default_value = not cloud; src = oi.outputs['Geometry']
        if cloud: mp, sm, at = N.new('GeometryNodeMeshToPoints'), N.new('GeometryNodeSetMaterial'), N.new('GeometryNodeInputNamedAttribute'); at.data_type = 'FLOAT'; at.inputs['Name'].default_value = 'rad'; g.links.new(at.outputs['Attribute'], mp.inputs['Radius']); g.links.new(src, mp.inputs['Mesh']); g.links.new(mp.outputs[0], sm.inputs['Geometry']); sm.inputs['Material'].default_value = mats.simple('inside', (.5, .4, .3), .8); src = sm.outputs[0]
        g.links.new(gi.outputs[0], ip.inputs['Points']); g.links.new(src, ip.inputs['Instance']); g.links.new(ip.outputs[0], go.inputs[0]); po.modifiers.new('g', 'NODES').node_group = g
def slabs(sc, mat):
    """800 slabs of 6 cm with a small chamfer, and the plinth under the first floor"""
    V_, F_ = [], []; c = .008; prof = [(-.06, c), (-.06 + c, 0), (-c, 0), (0, c)]
    for k in range(NZ):
        z = 1.8 * (k + 1) - 1440; b = len(V_)
        for dz, inn in prof: V_ += [(-1440 + inn, inn, z + dz), (-inn, inn, z + dz), (-inn, 1440 - inn, z + dz), (-1440 + inn, 1440 - inn, z + dz)]
        F_.append((b, b + 3, b + 2, b + 1)); F_.append((b + 12, b + 13, b + 14, b + 15))
        for r in range(3): F_ += [(b + r * 4 + i, b + r * 4 + (i + 1) % 4, b + r * 4 + 4 + (i + 1) % 4, b + r * 4 + 4 + i) for i in range(4)]
    b = len(V_); V_ += [(-1440, 0, -1440), (0, 0, -1440), (0, 1440, -1440), (-1440, 1440, -1440), (-1440, 0, -1438.25), (0, 0, -1438.25), (0, 1440, -1438.25), (-1440, 1440, -1438.25)]; F_ += [(b + i, b + (i + 1) % 4, b + 4 + (i + 1) % 4, b + 4 + i) for i in range(4)]
    me = bpy.data.meshes.new('slabs'); me.from_pydata(V_, [], F_); me.materials.append(mat); o = bpy.data.objects.new('slabs', me); sc.collection.objects.link(o); return o
