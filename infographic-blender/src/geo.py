# geo.py: the solid things, path traced by Cycles: colour without air + distance from the camera, handed over to the video card
from common import *; from cyc import *; import bpy, gl, mem, time, mats, OpenImageIO as oiio
os.environ['CYCLES_CONCURRENT_STATES_FACTOR'] = '.22'          # fewer light paths in flight at once: 500 MB less, hardly slower
def dof(f):
    """focus distance and radius of the lens, metres; the lens closes while we leave"""
    c = row(f); foc = float(np.linalg.norm(c['pos'] - c['tgt'])) - .12; ap = float(.026 * (1 - ss(18, 60, f) * .90)); return foc, ap
def aov():
    """two extra pictures: distance from the camera and share of the pixel that is solid"""
    vl = bpy.context.view_layer
    for name in ('dist', 'cov'):
        if name not in [a.name for a in vl.aovs]: a = vl.aovs.add(); a.name = name; a.type = 'VALUE'
    for m in bpy.data.materials:
        t = m.node_tree
        if t is None or any(n.type == 'OUTPUT_AOV' for n in t.nodes): continue
        n = t.nodes.new('ShaderNodeOutputAOV'); n.aov_name = 'dist'; cd = t.nodes.new('ShaderNodeCameraData'); t.links.new(cd.outputs['View Distance'], n.inputs['Value']); n = t.nodes.new('ShaderNodeOutputAOV'); n.aov_name = 'cov'; n.inputs['Value'].default_value = 1.
STILL = 86
def samples(f, spp): return max(8, round(spp * float(np.interp(f, [58, 64, 82, 96, 116], [1., 1.2, 1.2, 1., .85]))))
def raw(f): return .25 * float(ss(72, 92, f))          # share of the picture that never sees the denoiser: it would iron the far crowd into plastic
def prefilter(f): return 'FAST' if f < 60 else 'NONE'          # small people: the denoiser must see every one of them, not a smoothed guide
def soft(f): return .11 * (1 - float(ss(60, 72, f))) if f >= 60 else 0.          # the change to raw guides at F60 is a tenth sharper: it comes in over twelve frames
def quality(f): return 'FAST'          # the small net: 300 MB less, no difference to be seen on the faces
SKY = 80       # before this frame the sky is seen through Cycles (soft edges out of focus), later it is laid under
class Geo:
    def __init__(s, W, H, spp, part, threads=8, log=print, full=True, blur=True):
        import solids; t0 = time.time(); s.W, s.H, s.part = W, H, part; s.spp = spp; s.posed = None; s.sc = sc = reset(); setup(sc, W, H, spp, True, 3 if part == 'A' else 3, threads); s.cam = camera(sc); s.li = Light(sc); r = sc.render; s.log = log
        if part == 'A':
            import herorig, crowd; s.hero = herorig.Hero(sc); s.crowd = crowd.Crowd(sc, full, log); crowd.slabs(sc, mats.simple('slab', (.60, .575, .53), .75)); s.count = s.crowd.count; s.li.backdrop(W // 2, H // 2, 1.12); s.towers, s.boxes = solids.towers(sc)
        else:
            s.towers, s.boxes = solids.towers(sc); s.digits, s.ink = solids.number(sc, mats.simple('digit', (.93, .94, .97), .38, .30, .22)); solids.key_number(s.digits); s.refl = solids.reflector(sc, s.digits); solids.light_ground(sc); m = mats.simple('cubeproxy', (.45, .33, .26), 1., spec=0.); h = 1440.; V_ = [(x, y, z) for z in (-1440., 0.) for x, y in ((-1440, 0), (0, 0), (0, 1440), (-1440, 1440))]; s.proxy = tri_mesh('proxy', V_, [(0, 1, 5), (0, 5, 4), (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7), (4, 5, 6), (4, 6, 7)], m, smooth=False, link=sc.collection); s.proxy.is_holdout = True
        if part == 'A': [o.cycles.__setattr__('use_motion_blur', False) for o in bpy.data.objects if o.type == 'MESH']          # only the camera moves while the shutter is open
        aov(); i = r.image_settings
        try: i.media_type = 'MULTI_LAYER_IMAGE'
        except Exception as e: log('media_type', e)
        i.file_format = 'OPEN_EXR_MULTILAYER'; i.color_depth = '16'; i.exr_codec = 'ZIP'; s.path = f'{ROOT}/cache/geo_{os.getpid()}.exr'; r.filepath = s.path; r.use_file_extension = False
        for k in range(NF): c = row(k); aim(s.cam, c); s.cam.keyframe_insert('location', frame=k); s.cam.keyframe_insert('rotation_quaternion', frame=k)
        s.key = (1., .30); solids.linear(s.cam); r.use_motion_blur = blur; r.motion_blur_shutter = .5; s.blur = blur; s.tG = gl.tex((W, H), 'RGBA16F', np.zeros(W * H * 4)); log('scene', part, 'ready in', round(time.time() - t0, 1), 's')
    def render(s, f, sky=None):
        sc = s.sc; c = row(f); sc.render.motion_blur_shutter = shutter(f); sc.render.film_transparent = sky is None;
        if sky is not None: s.li.behind(c, sky)
        q = 1 - float(ss(48, 84, f)) if s.part == 'A' else 0.; s.li.set(c, 1 + .10 * q * s.key[0], np.array([1., 1., 1.]) + q * s.key[0] * np.array([.05, .0, -.12]), 1 - q * s.key[1], float(ss(50, 70, f)) if s.part == 'A' else 0.); d = s.cam.data.dof          # close-up: warmer sun, less light from the sky
        if s.part == 'A':
            foc, ap = dof(f); d.use_dof = f < 72; [o.__setattr__('hide_render', f < 108) for o in s.towers]; d.focus_distance = foc; d.aperture_fstop = float(s.cam.data.lens / 1000 / (2 * ap)); g = min(f, STILL); cp = row(g)['pos'] - O
            if s.posed != g: s.posed = g; s.crowd.animate(g, cp); s.hero.light() if g >= 58 else None; s.hero.pose(g, cp)          # figures of a few pixels stand still: Cycles then keeps its tree of 518 400 blocks
            sc.cycles.samples = samples(f, s.spp); sc.cycles.denoising_prefilter = prefilter(f); sc.cycles.denoising_quality = quality(f)
        else:
            for o in s.digits: o.hide_render = f < 199
        t = time.time(); sc.frame_set(f); sc.render.filepath = s.path; bpy.ops.render.render(write_still=True); mem.clean(); s.t_render = time.time() - t; b = oiio.ImageBuf(s.path); C = b.get_pixels(oiio.FLOAT)
        X = {}; ns = raw(f) if s.part == 'A' else 0.
        for k in range(1, b.nsubimages):
            u = oiio.ImageBuf(s.path, k, 0); nm = u.spec().channelnames[0]
            if ns and 'Noisy' in nm: q = u.get_pixels(oiio.FLOAT)[..., :3]; m = q.max(-1, keepdims=True); q *= np.minimum(1, 8. / np.maximum(m, 1e-6)); C[..., :3] += ns * (q - C[..., :3])
            for q in ('dist', 'cov'):
                if f'.{q}.' in nm: X[q] = u.get_pixels(oiio.FLOAT)[..., 0]
        if s.part == 'A' and soft(f) > .002: e = np.pad(C, ((1, 1), (1, 1), (0, 0)), 'edge'); C = C * (1 - soft(f)) + soft(f) * (4 * e[1:-1, 1:-1] + 2 * (e[:-2, 1:-1] + e[2:, 1:-1] + e[1:-1, :-2] + e[1:-1, 2:]) + e[:-2, :-2] + e[2:, 2:] + e[:-2, 2:] + e[2:, :-2]) / 16
        a = X['cov'] if sky is not None else C[..., 3]; D = np.where(a > 1e-3, X['dist'] / np.maximum(X['cov'], 1e-3), 1e12) / 1000.; s.C, s.D = C, D
        return gl.tex((s.W, s.H), 'RGBA16F', C[::-1].clip(0, 6e4)), gl.tex((s.W, s.H), 'RG32F', np.stack([D, a], -1)[::-1])
    def close(s):
        try: os.remove(s.path)
        except OSError: pass
