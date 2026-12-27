// Things that are made once at the start: toy people as 3D distance fields, dunes, outline of the number, the district, tables for the air
import * as THREE from 'three';
import { glsl } from '/glsl.js';
import { R_E } from '/cam.js';

export const mat = async (name, uniforms, defines = {}, extra = {}) => new THREE.RawShaderMaterial({ glslVersion: THREE.GLSL3, vertexShader: await glsl('quad'), fragmentShader: await glsl(name, defines), uniforms, depthTest: false, depthWrite: false, ...extra });
const v3 = a => new THREE.Vector3(...a);

export async function bakePeople(R) {
  const u = { uWhat: { value: 0 }, uVar: { value: 0 }, uSlice: { value: 0 }, uLo: { value: 0 }, uHi: { value: 0 }, uDim: { value: 0 } }, m = await mat('bake', u);
  const kinds = [{ n: 16, dim: [96, 112, 120], lo: [-.24, -.30, -.27], hi: [.24, .30, .29] }, { n: 8, dim: [96, 272, 80], lo: [-.24, -.20, -.02], hi: [.24, .20, 1.34] }], out = [];
  for (const [w, k] of kinds.entries()) for (const full of [true, false]) {
    const [x, y, z] = k.dim, rt = new THREE.WebGL3DRenderTarget(x, y, z * k.n, { format: full ? THREE.RGBAFormat : THREE.RedFormat, type: THREE.HalfFloatType, depthBuffer: false, generateMipmaps: false, minFilter: full ? THREE.LinearFilter : THREE.LinearMipmapNearestFilter, magFilter: THREE.LinearFilter });
    if (!full) rt.texture.mipmaps = []; rt.texture.generateMipmaps = !full;                       // mips are needed from the start so that storage is allocated for them
    u.uWhat.value = w; u.uLo.value = v3(k.lo); u.uHi.value = v3(k.hi); u.uDim.value = v3(k.dim);
    R.noMips = true;
    for (let v = 0; v < k.n; v++) for (let s = 0; s < z; s++) { u.uVar.value = v; u.uSlice.value = s; rt.texture.generateMipmaps = !full && v === k.n - 1 && s === z - 1; R.draw(m, rt, v * z + s); }
    out.push(rt.texture);
  }
  return { tHead: out[0], tHeadD: out[1], tBody: out[2], tBodyD: out[3] };
}
export async function bakeDunes(R, n = 2048) {
  const mk = (type, mip) => new THREE.WebGLRenderTarget(n, n, { format: THREE.RGBAFormat, type, depthBuffer: false, wrapS: THREE.RepeatWrapping, wrapT: THREE.RepeatWrapping, generateMipmaps: mip, minFilter: mip ? THREE.LinearMipmapLinearFilter : THREE.NearestFilter, magFilter: mip ? THREE.LinearFilter : THREE.NearestFilter, anisotropy: 8 });
  const a = mk(THREE.FloatType, false), b = mk(THREE.HalfFloatType, true), u = { tH: { value: null }, uPass: { value: 0 }, uN: { value: n } }, m = await mat('dune', u); R.draw(m, a); u.tH.value = a.texture; u.uPass.value = 1; R.draw(m, b); a.dispose(); return b.texture;
}
// exact distance to an outline: two passes of the lower envelope of parabolas
function edt(f, w, h) {
  const INF = 1e12, N = Math.max(w, h), v = new Int32Array(N), z = new Float64Array(N + 1), g = new Float64Array(N), d = new Float64Array(N);
  const one = n => { let k = 0; v[0] = 0; z[0] = -INF; z[1] = INF; for (let q = 1; q < n; q++) { let s; for (; ;) { s = ((g[q] + q * q) - (g[v[k]] + v[k] * v[k])) / (2 * q - 2 * v[k]); if (s <= z[k]) k--; else break; } k++; v[k] = q; z[k] = s; z[k + 1] = INF; } k = 0; for (let q = 0; q < n; q++) { while (z[k + 1] < q) k++; d[q] = (q - v[k]) ** 2 + g[v[k]]; } };
  for (let x = 0; x < w; x++) { for (let y = 0; y < h; y++) g[y] = f[y * w + x]; one(h); for (let y = 0; y < h; y++) f[y * w + x] = d[y]; }
  for (let y = 0; y < h; y++) { for (let x = 0; x < w; x++) g[x] = f[y * w + x]; one(w); for (let x = 0; x < w; x++) f[y * w + x] = d[x]; }
}
export function bakeText(text = '8 300 000 000', em = 265) {
  const c = document.createElement('canvas'), g = c.getContext('2d', { willReadFrequently: true }), font = p => `800 ${p}px UnbX`; g.font = font(100); const m = g.measureText(text), w1 = m.width / 100 * em, cap = m.actualBoundingBoxAscent / 100 * em, dsc = m.actualBoundingBoxDescent / 100 * em, pad = 14;
  const W = 4096, sc = W / (w1 + 2 * pad), H = Math.ceil((cap + dsc + 2 * pad) * sc); c.width = W; c.height = H; g.font = font(em * sc); g.textAlign = 'center'; g.textBaseline = 'alphabetic'; g.fillStyle = '#fff'; g.fillText(text, W / 2, H - (pad + dsc) * sc);
  const px = g.getImageData(0, 0, W, H).data, A = new Float64Array(W * H), B = new Float64Array(W * H), INF = 1e10;
  for (let i = 0; i < W * H; i++) { const a = px[i * 4 + 3] / 255; A[i] = a >= 1 ? 0 : a <= 0 ? INF : Math.max(0, .5 - a) ** 2; B[i] = a <= 0 ? 0 : a >= 1 ? INF : Math.max(0, a - .5) ** 2; }
  edt(A, W, H); edt(B, W, H); const o = new Float32Array(W * H); for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const i = y * W + x; o[(H - 1 - y) * W + x] = (Math.sqrt(A[i]) - Math.sqrt(B[i])) / sc; }
  const t = new THREE.DataTexture(o, W, H, THREE.RedFormat, THREE.FloatType); t.minFilter = t.magFilter = THREE.LinearFilter; t.needsUpdate = true;
  return { tex: t, size: new THREE.Vector4((w1 + 2 * pad) / 2, H / sc, pad + dsc, 1), width: w1, cap };
}
export function rng(seed) { let s = seed >>> 0; return () => { s = (s + 0x6D2B79F5) >>> 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }; }
export function makeCity() {                                              // plain towers on a street grid around the big one
  const r = rng(20261224), L = []; let guard = 0;
  while (L.length < 58 && guard++ < 6000) {
    const a = r() * 6.283, d = 115 + 600 * Math.pow(r(), .8), gx = Math.round(Math.cos(a) * d / 62) * 62 + (r() - .5) * 10, gy = Math.round(Math.sin(a) * d / 62) * 62 + (r() - .5) * 10, dd = Math.hypot(gx, gy); if (dd < 105 || dd > 700) continue; const wx = gx - 1390, wy = gy - 1033; if (wx > -900 && wy > -900) continue; const NRd = .5 * wx - .866 * wy; if (NRd > 1230 - 260 && .866 * wx + .5 * wy > -1500) continue;
    const hx = 13 + r() * 12, hy = 13 + r() * 12; if (L.some(q => Math.hypot(q[0] - gx, q[1] - gy) < 58)) continue;
    const h = Math.max(60, Math.min(350, 60 + 290 * Math.pow(r(), 1.7) * (1.15 - .75 * dd / 700) + (dd < 260 ? 45 * r() : 0))); const reach = (-720 - wy) / .906, sx = wx + (-720 - wy) * .466; if (sx + hx > -745 && h + 12 > reach * .222) continue; if (wx + hx > -790) continue; L.push([gx, gy, (r() < .7 ? .12 : .9) + (r() - .5) * .05, h, hx, hy, r(), r()]);
  }
  const n = 64, o = new Float32Array(n * 2 * 4); L.forEach((q, i) => { o.set(q.slice(0, 4), i * 4); o.set(q.slice(4), (n + i) * 4); }); const t = new THREE.DataTexture(o, n, 2, THREE.RGBAFormat, THREE.FloatType); t.needsUpdate = true; return { tex: t, n: L.length };
}
export async function bakeAir(R, dust, old) {
  const o = { format: THREE.RGBAFormat, type: THREE.FloatType, depthBuffer: false, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter };
  const s = old || { tr: new THREE.WebGLRenderTarget(256, 64, o), ms: new THREE.WebGLRenderTarget(32, 32, o), u: { uWhat: { value: 0 }, tTr: { value: null }, uDust: { value: 0 }, uE0: { value: v3([1, 1, 1]) } } }; if (!old) s.m = await mat('lut', s.u);
  s.u.uDust.value = dust; s.u.uWhat.value = 0; s.u.tTr.value = null; R.draw(s.m, s.tr); s.u.uWhat.value = 1; s.u.tTr.value = s.tr.texture; R.draw(s.m, s.ms); s.dust = dust; return s;
}
// the same air on the processor: colour of the sunlight at a height
export function sunColor(h, mu, dust) {
  const od = [0, 0, 0], RT = R_E + 1e5, r0 = R_E + h, b = r0 * mu, d = -b + Math.sqrt(b * b - r0 * r0 + RT * RT), N = 200; if (mu < -Math.sqrt(1 - (R_E / r0) ** 2)) return [0, 0, 0];
  for (let i = 0; i < N; i++) { const x0 = (i / N) ** 2, x1 = ((i + 1) / N) ** 2, t = d * (x0 + x1) / 2, H = Math.sqrt(r0 * r0 + 2 * r0 * mu * t + t * t) - R_E, a = Math.exp(-H / 8000), m = Math.exp(-H / 1200), k = Math.exp(-H / 1700) * dust, z = Math.max(0, 1 - Math.abs(H - 25000) / 15000), dt = d * (x1 - x0); [[5.802, .650, 1], [13.558, 1.881, 1.02], [33.1, .085, 1.06]].forEach((c, j) => od[j] += (c[0] * 1e-6 * a + 4e-6 * m + c[1] * 1e-6 * z + c[2] * k) * dt); }
  return od.map(x => Math.exp(-x));
}

export async function bakeNoise(R, n = 1024) { const t = new THREE.WebGLRenderTarget(n, n, { format: THREE.RGBAFormat, type: THREE.HalfFloatType, depthBuffer: false, wrapS: THREE.RepeatWrapping, wrapT: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, anisotropy: 8 }); R.draw(await mat('noise', { uN: { value: n } }), t); return t.texture; }

export async function bakeWeather(R, U, w = 4096) { const t = new THREE.WebGLRenderTarget(w, w / 2, { format: THREE.RGBAFormat, type: THREE.HalfFloatType, depthBuffer: false, wrapS: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, anisotropy: 8 }), m = await mat('weather', { uENU: U.uENU, tLand: U.tLand, uSz: { value: new THREE.Vector2(w, w / 2) } }); t.scissorTest = true; for (let y = 0; y < w / 2; y += 128) { t.scissor.set(0, y, w, 128); R.draw(m, t); } return t.texture; }
