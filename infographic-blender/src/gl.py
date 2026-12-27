# gl.py: thin layer over Blender's gpu module: compute shaders written as plain GLSL files, float textures from/to numpy, additive point and triangle raster
import gpu, numpy as np, os, re
from gpu.types import GPUShaderCreateInfo, GPUStageInterfaceInfo, GPUTexture, GPUUniformBuf, Buffer, GPUOffScreen, GPUBatch, GPUVertFormat, GPUVertBuf, GPUIndexBuf
gpu.init()
HERE = os.path.dirname(os.path.abspath(__file__)) + '/glsl/'
CH = {'RGBA32F': 4, 'RGBA16F': 4, 'R32F': 1, 'R16F': 1, 'RG16F': 2, 'RG32F': 2, 'R8': 1, 'RGBA8': 4, 'R11F_G11F_B10F': 3}
def tex(size, fmt='RGBA16F', data=None, repeat=False, linear=True):
    if data is not None: data = np.ascontiguousarray(data, np.float32).ravel(); t = GPUTexture(size, format=fmt, data=Buffer('FLOAT', (data.size,), data))
    else: t = GPUTexture(size, format=fmt)
    t.filter_mode(linear); t.extend_mode('REPEAT' if repeat else 'EXTEND'); return t
def read(t):
    barrier(); n = CH[t.format]; return np.array(t.read(), dtype=np.float32, copy=False).reshape((t.height, t.width, n) if n > 1 else (t.height, t.width)).copy()
_b = None
def barrier():
    """tells the card that a picture written by one program will be read by the next one. Blender's Python has no call for it, so the driver is asked directly; without it a table was sometimes read before it was written"""
    global _b
    if _b is None:
        try: import ctypes; g = ctypes.windll.opengl32; g.wglGetProcAddress.restype = ctypes.c_void_p; g.wglGetProcAddress.argtypes = [ctypes.c_char_p]; a = g.wglGetProcAddress(b'glMemoryBarrier'); _b = ctypes.WINFUNCTYPE(None, ctypes.c_uint)(a) if a else (lambda x: None)
        except Exception: _b = lambda x: None
    _b(0xFFFFFFFF)
def include(src): return re.sub(r'//#include (\S+)', lambda m: include(open(HERE + m[1], encoding='utf-8').read()), src)
class Compute:
    """images: {name: format}, samplers: {name: '2D'|'3D'}; uniforms: name -> slot in one block of vec4"""
    def __init__(s, *a, **k): s.args = a, k; s.name = str(a[0])[:24]; s.make(*a, **k); s.data = np.zeros((s.n, 4), np.float32); s.proved = False
    def make(s, src, images, samplers=None, uniforms=(), defs=None, local=(8, 8, 1), n=96):
        if src.endswith('.glsl'): src = open(HERE + src, encoding='utf-8').read()
        ci = GPUShaderCreateInfo(); ci.typedef_source(f'struct UB {{ vec4 v[{n}]; }};'); ci.uniform_buf(0, 'UB', 'U'); s.n = n; s.u = {}; k = 0; txt = ''
        for nm in uniforms:
            nm, _, c = nm.partition(':'); c = int(c or 1); s.u[nm] = (k, c); txt += f'#define {nm} U.v[{k}]\n' if c == 1 else f'#define {nm}(i) U.v[{k}+(i)]\n'; k += c
        assert k <= n, k; s.known = set(samplers or {})
        for i, (nm, f) in enumerate(images.items()):
            q = {'READ', 'WRITE'} if f.endswith('+') else {'WRITE'}; f = f.rstrip('+'); d3 = f.endswith('#3'); f = f.replace('#3', ''); ci.image(i, f, 'FLOAT_3D' if d3 else 'FLOAT_2D', nm, qualifiers=q)
        for i, (nm, d) in enumerate((samplers or {}).items()): ci.sampler(i, 'FLOAT_' + d, nm)
        for a, b in (defs or {}).items(): ci.define(a, str(b))
        ci.local_group_size(*local); ci.compute_source(txt + include(src)); s.local = local; s.sh = gpu.shader.create_from_info(ci)
    def set(s, **kw):
        for k, v in kw.items(): i, c = s.u[k]; a = np.atleast_1d(np.asarray(v, np.float32)); a = a.reshape(c, -1) if c > 1 else a.reshape(1, -1); s.data[i:i + c, :a.shape[1]] = a
    def run(s, size, images, samplers=None, tile=0):
        """now and then the driver hands over a program that runs without an error and draws nothing (one start in thirty). So the first run of every program goes over a marked picture; if the mark is still there, the program is compiled again"""
        for i in range(6):
            if not s.proved: [t.clear(format='FLOAT', value=(-777.,) * 4) for t in images.values()]
            s.go(size, images, samplers, tile)
            if s.proved or all((read(t) != -777.).any() for t in images.values()): s.proved = True; return
            print('a graphics program that draws nothing, compiled again:', s.name, flush=True); s.make(*s.args[0], **s.args[1])
        raise RuntimeError('graphics program draws nothing: ' + s.name)
    def go(s, size, images, samplers=None, tile=0):
        """tile > 0: the picture is computed in squares of this size with a stop after each, so Windows never thinks that the video card hangs"""
        s.sh.bind(); gx, gy, gz = [-(-a // b) for a, b in zip((*size, 1, 1)[:3], s.local)]
        for k, t in images.items(): s.sh.image(k, t)
        for k, t in (samplers or {}).items():
            if k in s.known: s.sh.uniform_sampler(k, t)          # a name the program does not know would be bound to slot -1 and spoil the bindings of others: then the sky came out black
        if not tile: ub = GPUUniformBuf(Buffer('FLOAT', (s.n * 4,), s.data.ravel())); s.sh.uniform_block('U', ub); gpu.compute.dispatch(s.sh, gx, gy, gz); barrier(); return
        w = GPUTexture((1, 1), format='R32F'); q = tile // s.local[0]
        for y in range(0, gy, q):
            for x in range(0, gx, q): s.set(uOff=(x * s.local[0], y * s.local[1])); ub = GPUUniformBuf(Buffer('FLOAT', (s.n * 4,), s.data.ravel())); s.sh.uniform_block('U', ub); gpu.compute.dispatch(s.sh, min(q, gx - x), min(q, gy - y), 1); barrier(); w.clear(format='FLOAT', value=(1.,)); w.read(); s.sh.bind()
