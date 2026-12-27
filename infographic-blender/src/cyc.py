# cyc.py: Cycles side: scene, camera, light, instancing
import bpy, math, os, numpy as np; from mathutils import Matrix, Vector, Quaternion; from common import *; import air
def reset(): bpy.ops.wm.read_factory_settings(use_empty=True); return bpy.context.scene
def setup(sc, W, H, spp, denoise=True, bounces=3, threads=8):
    r = sc.render; r.engine = 'CYCLES'; p = bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type = 'OPTIX'; p.get_devices()
    for d in p.devices: d.use = d.type == 'OPTIX'
    c = sc.cycles; c.device = 'GPU'; c.samples = spp; c.use_adaptive_sampling = False; c.use_denoising = denoise; c.denoiser = 'OPENIMAGEDENOISE'; c.denoising_use_gpu = True; c.denoising_input_passes = 'RGB_ALBEDO_NORMAL'; c.denoising_prefilter = 'FAST'; c.max_bounces = bounces; c.diffuse_bounces = bounces; c.glossy_bounces = 2; c.transparent_max_bounces = 8; c.caustics_reflective = c.caustics_refractive = False; c.sample_clamp_indirect = 40; c.use_auto_tile = False
    r.use_persistent_data = True; r.resolution_x, r.resolution_y = W, H; r.resolution_percentage = 100; r.film_transparent = True; r.threads_mode = 'FIXED'; r.threads = threads; r.use_compositing = False; r.use_sequencer = False
    i = r.image_settings; i.file_format = 'OPEN_EXR'; i.color_mode = 'RGBA'; i.color_depth = '16'; i.exr_codec = 'ZIP'; sc.view_settings.view_transform = 'Standard'
def camera(sc):
    cam = bpy.data.cameras.new('cam'); o = bpy.data.objects.new('cam', cam); sc.collection.objects.link(o); sc.camera = o; cam.sensor_fit = 'VERTICAL'; cam.angle_y = math.radians(36); cam.clip_start = .02; cam.clip_end = 3e7; o.rotation_mode = 'QUATERNION'; return o
def aim(o, c): r, u, f = basis(c); o.location = Vector(c['pos'] - O); o.rotation_quaternion = Matrix(((r[0], u[0], -f[0]), (r[1], u[1], -f[1]), (r[2], u[2], -f[2]))).to_quaternion()
class Light:
    def __init__(s, sc, w=512, h=256):
        L = bpy.data.lights.new('sun', 'SUN'); L.angle = math.radians(.9); s.o = bpy.data.objects.new('sun', L); s.o.rotation_mode = 'QUATERNION'; sc.collection.objects.link(s.o); s.L = L
        wd = bpy.data.worlds.new('sky'); sc.world = wd; n = wd.node_tree.nodes; e = n.new('ShaderNodeTexEnvironment'); s.im = [bpy.data.images.new(f'sky{i}', w, h, float_buffer=True, alpha=True) for i in range(2)]; [x.colorspace_settings.__setattr__('name', 'Non-Color') for x in s.im]; e.image = s.im[0]; s.en = e; s.wd = wd; bg = next(x for x in n if x.type == 'BACKGROUND'); wd.node_tree.links.new(e.outputs[0], bg.inputs[0]); s.wh = (w, h); s.last = None; s.east = air.east(w, h)
    def backdrop(s, W, H, k):
        """camera rays that miss everything read a picture stretched over the view (k = wider than the frame)"""
        from nodes import T, V; t = T(s.wd.node_tree); N = s.wd.node_tree.nodes; out = next(x for x in N if x.type == 'OUTPUT_WORLD'); bg = next(x for x in N if x.type == 'BACKGROUND'); s.bd = [bpy.data.images.new(f'backdrop{i}', W, H, float_buffer=True, alpha=True) for i in range(2)]; [x.colorspace_settings.__setattr__('name', 'Non-Color') for x in s.bd]
        d = V(t, N.new('ShaderNodeTexCoord').outputs['Generated'], True); s.ax = [N.new('ShaderNodeCombineXYZ') for _ in range(3)]; q = [t.vm('DOT_PRODUCT', d, V(t, a.outputs[0], True)) for a in s.ax]; ky = math.tan(math.radians(18)) * k; kx = ky * W / H; uv = t.xyz(q[0] / q[2] * (.5 / kx) + .5, q[1] / q[2] * (.5 / ky) + .5, 0.); im = s.bn = N.new('ShaderNodeTexImage'); im.image = s.bd[0]; im.extension = 'EXTEND'; t.put(im.inputs[0], uv); b2 = N.new('ShaderNodeBackground'); s.wd.node_tree.links.new(im.outputs[0], b2.inputs[0]); mx = N.new('ShaderNodeMixShader'); lp = N.new('ShaderNodeLightPath'); L = s.wd.node_tree.links; L.new(lp.outputs['Is Camera Ray'], mx.inputs[0]); L.new(bg.outputs[0], mx.inputs[1]); L.new(b2.outputs[0], mx.inputs[2]); L.new(mx.outputs[0], out.inputs[0])
    def behind(s, c, a):
        for n, v in zip(s.ax, basis(c)): [n.inputs[i].__setattr__('default_value', float(v[i])) for i in range(3)]
        s.bd.reverse(); s.bd[0].pixels.foreach_set(np.ascontiguousarray(a, np.float32).ravel()); s.bd[0].update(); s.bn.image = s.bd[0]
    def set(s, c, boost=1., warm=(1, 1, 1), fill=1., east=0.):
        k = tuple(np.round(c['sun'], 4)) + (round(c['pos'][2] / 50), round(fill, 2), round(east, 2))
        e = air.sun_rgb(c) * boost * np.array(warm); m = max(e.max(), 1e-6); s.L.energy = float(m); s.L.color = [float(x) for x in e / m]; s.o.rotation_quaternion = Vector(c['sun']).to_track_quat('Z', 'Y')
        if k != s.last: s.last = k; a = air.sky_env(c, *s.wh); h = s.wh[1] // 2; a[:h, :, :3] *= air.LOW * fill; a[h:, :, :3] *= air.HIGH * fill; a[..., :3] += east * s.east; a[..., 3] = 1; s.im.reverse(); s.im[0].pixels.foreach_set(a.ravel()); s.im[0].update(); s.en.image = s.im[0]
def tri_mesh(name, V, T, mat=None, attrs=None, smooth=True, link=None):
    me = bpy.data.meshes.new(name); V = np.asarray(V, np.float32); T = np.asarray(T, np.int32); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(T.size); me.loops.foreach_set('vertex_index', T.ravel()); me.polygons.add(len(T)); me.polygons.foreach_set('loop_start', np.arange(0, T.size, 3, dtype=np.int32)); me.update(calc_edges=True); me.polygons.foreach_set('use_smooth', np.full(len(T), smooth))
    for k, a in (attrs or {}).items(): a = np.asarray(a, np.float32); at = me.attributes.new(k, 'FLOAT' if a.ndim == 1 else 'FLOAT_VECTOR', 'POINT'); at.data.foreach_set('value' if a.ndim == 1 else 'vector', a.ravel())
    if mat: me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    if link: link.objects.link(o)
    return o
class Instances:
    """a cloud of points whose every point carries: which object, where, turn (quaternion), size, and any extra attributes for the shader. Rewritten each frame from numpy"""
    def __init__(s, sc, name, objs, extra=()):
        s.lib = bpy.data.collections.new(name + '_lib')
        for i, o in enumerate(objs): o.name = f'{name}_{i:04d}'; s.lib.objects.link(o)
        s.me = bpy.data.meshes.new(name); s.o = bpy.data.objects.new(name, s.me); sc.collection.objects.link(s.o); s.n = -1; s.extra = extra
        g = bpy.data.node_groups.new(name, 'GeometryNodeTree'); I = g.interface; I.new_socket('Geometry', in_out='INPUT', socket_type='NodeSocketGeometry'); I.new_socket('Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry'); N = g.nodes; L = g.links
        gi, go, ip, ci = N.new('NodeGroupInput'), N.new('NodeGroupOutput'), N.new('GeometryNodeInstanceOnPoints'), N.new('GeometryNodeCollectionInfo'); ci.inputs['Collection'].default_value = s.lib; ci.inputs['Separate Children'].default_value = True; ci.inputs['Reset Children'].default_value = True
        def at(nm, ty): n = N.new('GeometryNodeInputNamedAttribute'); n.data_type = ty; n.inputs['Name'].default_value = nm; return n.outputs['Attribute']
        L.new(gi.outputs[0], ip.inputs['Points']); L.new(ci.outputs[0], ip.inputs['Instance']); ip.inputs['Pick Instance'].default_value = True; L.new(at('idx', 'INT'), ip.inputs['Instance Index']); L.new(at('rot', 'QUATERNION'), ip.inputs['Rotation']); L.new(at('scl', 'FLOAT_VECTOR'), ip.inputs['Scale']); L.new(ip.outputs[0], go.inputs[0]); s.o.modifiers.new('inst', 'NODES').node_group = g
    def set(s, pos, idx, rot, scl, **ex):
        n = len(pos); me = s.me
        if n != s.n:
            me.clear_geometry(); me.vertices.add(n); s.n = n
            for k, ty in (('idx', 'INT'), ('rot', 'QUATERNION'), ('scl', 'FLOAT_VECTOR')) + tuple((k, 'FLOAT_VECTOR' if np.ndim(v) == 2 else 'FLOAT') for k, v in ex.items()):
                if k not in me.attributes: me.attributes.new(k, ty, 'POINT')
        me.vertices.foreach_set('co', np.asarray(pos, np.float32).ravel()); A = me.attributes; A['idx'].data.foreach_set('value', np.asarray(idx, np.int32)); A['rot'].data.foreach_set('value', np.asarray(rot, np.float32).ravel()); A['scl'].data.foreach_set('vector', np.asarray(scl, np.float32).ravel())
        for k, v in ex.items(): v = np.asarray(v, np.float32); A[k].data.foreach_set('vector' if v.ndim == 2 else 'value', v.ravel())
        me.update(); s.o.update_tag()
def qz(a): a = np.asarray(a, float) / 2; z = np.zeros_like(a); return np.stack([np.cos(a), z, z, np.sin(a)], -1)
def qx(a): a = np.asarray(a, float) / 2; z = np.zeros_like(a); return np.stack([np.cos(a), np.sin(a), z, z], -1)
def qy(a): a = np.asarray(a, float) / 2; z = np.zeros_like(a); return np.stack([np.cos(a), z, np.sin(a), z], -1)
def qmul(a, b): w, x, y, z = np.moveaxis(a, -1, 0); W, X, Y, Z = np.moveaxis(b, -1, 0); return np.stack([w * W - x * X - y * Y - z * Z, w * X + x * W + y * Z - z * Y, w * Y - x * Z + y * W + z * X, w * Z + x * Y - y * X + z * W], -1)
def qrot(q, v): u = q[..., 1:]; t = 2 * np.cross(u, v); return v + q[..., :1] * t + np.cross(u, t)
def set_mesh(me, V, T, paint=None, mats=None):
    """rewrite a mesh; paint per vertex picks the material slot through mats = {paint: slot}"""
    me.clear_geometry(); V = np.asarray(V, np.float32); T = np.asarray(T, np.int32); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.ravel()); me.loops.add(T.size); me.loops.foreach_set('vertex_index', T.ravel()); me.polygons.add(len(T)); me.polygons.foreach_set('loop_start', np.arange(0, T.size, 3, dtype=np.int32)); me.polygons.foreach_set('use_smooth', np.ones(len(T), bool))
    if mats is not None: lut = np.zeros(32, np.int32); [lut.__setitem__(k, v) for k, v in mats.items()]; me.polygons.foreach_set('material_index', lut[paint[T[:, 0]]])
    me.update(calc_edges=True)
