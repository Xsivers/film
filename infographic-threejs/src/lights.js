// Everything that glows on the planet: three.js points for 237 907 cities, instanced sparks that fly home, the dot, the glare of the sun.
// Drawn additively into the HDR picture before the bloom.
import * as THREE from 'three';
import { glsl } from '/glsl.js';
import { rows, project, V, R_E } from '/cam.js';
import { rng } from '/bake.js';
import { key } from '/look.js';
const ss = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); }, v3 = a => new THREE.Vector3(...a);
export const LAYERS = ['#46D6C5', '#78A8FF', '#BE78FF', '#FFD65C', '#FF5C5C', '#FF963C'];
const lin = h => [1, 3, 5].map(i => { const c = parseInt(h.slice(i, i + 2), 16) / 255; return c <= .04045 ? c / 12.92 : ((c + .055) / 1.055) ** 2.4; });
// the sun as a character: it sets once and stays away; at the end it comes up slowly and flashes at F443
export const sunShow = f => f < 400 ? 1 - ss(307, 312, f) : f < 443 ? 1.35 * Math.pow(ss(431, 444, f), 1.6) : 1 + .30 * Math.exp(-(f - 443) / 2.2);
export async function makeLights(ren, U, W, H) {
  const a = await (await fetch('/data/cities.bin')).arrayBuffer(), n = new Uint32Array(a, 0, 1)[0], F = new Float32Array(a, 4), I = new Uint32Array(a, 4);
  const la0 = 24.75 * Math.PI / 180, lo0 = 55.35 * Math.PI / 180, E = [-Math.sin(lo0), Math.cos(lo0), 0], N = [-Math.sin(la0) * Math.cos(lo0), -Math.sin(la0) * Math.sin(lo0), Math.cos(la0)], Up = [Math.cos(la0) * Math.cos(lo0), Math.cos(la0) * Math.sin(lo0), Math.sin(la0)];
  const wave = rows.map(r => r.wave), on = arc => { let lo = 366, hi = 449; if (arc >= wave[449]) return 449; while (hi - lo > 1) { const m = (lo + hi) >> 1; if (wave[m] > arc) hi = m; else lo = m; } const w0 = wave[lo], w1 = wave[hi]; return w1 > w0 ? lo + Math.min(1, Math.max(0, (arc - w0) / (w1 - w0))) : hi; };
  const pos = new Float32Array(n * 3), dat = new Float32Array(n * 3), L = []; const r = rng(77);
  for (let i = 0; i < n; i++) {
    const la = F[i * 4] * Math.PI / 180, lo = F[i * 4 + 1] * Math.PI / 180, p = F[i * 4 + 2], g = I[i * 4 + 3], X = [Math.cos(la) * Math.cos(lo), Math.cos(la) * Math.sin(lo), Math.sin(la)], q = [V.dot(X, E), V.dot(X, N), V.dot(X, Up)];
    pos.set(q, i * 3); const arc = Math.acos(Math.min(1, Math.max(-1, q[2]))), t = on(arc); dat.set([p, g, t], i * 3); if (p > 3000 && arc > .02) L.push([Math.pow(p, .62), q, g, t, arc]);
  }
  const blend = { transparent: true, depthTest: false, depthWrite: false, blending: THREE.CustomBlending, blendEquation: THREE.AddEquation, blendSrc: THREE.OneFactor, blendDst: THREE.OneFactor, glslVersion: THREE.GLSL3 };
  const u = { uUp: { value: null }, uAlt: { value: 0 }, uR: { value: null }, uU: { value: null }, uF: { value: null }, uTan: { value: 0 }, uAsp: { value: W / H }, uPx: { value: H / 1080 }, uFr: { value: 0 }, uGain: { value: 1 }, uLay: { value: LAYERS.map(h => v3(lin(h))) }, tWeather: U.tWeather, uENU: U.uENU, uRes: { value: new THREE.Vector2(W, H) }, uWave: { value: 0 }, uWaveT: { value: 0 }, uSunV: { value: null } };
  const cg = new THREE.BufferGeometry(); cg.setAttribute('position', new THREE.BufferAttribute(pos, 3)); cg.setAttribute('dat', new THREE.BufferAttribute(dat, 3)); cg.boundingSphere = new THREE.Sphere(new THREE.Vector3(), 1e9);
  const cities = new THREE.Points(cg, new THREE.RawShaderMaterial({ ...blend, uniforms: u, vertexShader: await glsl('city_v'), fragmentShader: await glsl('city_f') })); cities.frustumCulled = false;
  // sparks: people who fly home in front of the wave, each to his own city
  const NS = 9000, S = 12, tot = L.reduce((s, x) => s + x[0], 0), cum = []; let c = 0; for (const x of L) cum.push(c += x[0]); const g = new THREE.InstancedBufferGeometry(), base = [], idx = []; for (let i = 0; i <= S; i++) base.push(i / S, -1, 0, i / S, 1, 0); for (let i = 0; i < S; i++) idx.push(2 * i, 2 * i + 1, 2 * i + 2, 2 * i + 1, 2 * i + 3, 2 * i + 2);
  const tg = new Float32Array(NS * 4), ex = new Float32Array(NS * 4); for (let i = 0; i < NS; i++) { const x = r() * tot; let lo = 0, hi = cum.length - 1; while (lo < hi) { const m = (lo + hi) >> 1; if (cum[m] < x) lo = m + 1; else hi = m; } const q = L[lo]; tg.set([...q[1], q[4]], i * 4); ex.set([q[2], q[3], r(), r()], i * 4); }
  g.setAttribute('position', new THREE.BufferAttribute(new Float32Array(base), 3)); g.setIndex(idx); g.setAttribute('tg', new THREE.InstancedBufferAttribute(tg, 4)); g.setAttribute('ex', new THREE.InstancedBufferAttribute(ex, 4)); g.instanceCount = NS;
  const sparks = new THREE.Mesh(g, new THREE.RawShaderMaterial({ ...blend, side: THREE.DoubleSide, uniforms: u, vertexShader: await glsl('spark_v'), fragmentShader: await glsl('spark_f') })); sparks.frustumCulled = false;
  const ug = { uRes: u.uRes, uPx: u.uPx, uDot: { value: new THREE.Vector4() }, uDotC: { value: v3([1, .56, .20]) }, uBurst: { value: 0 }, uSunP: { value: new THREE.Vector4() }, uSunC: { value: v3([1, 1, 1]) }, uLimb: { value: v3([0, 0, 0]) }, uDawn: { value: 0 }, uGhost: { value: 1 }, uPool: { value: 0 }, uFr: u.uFr }, glow = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), new THREE.RawShaderMaterial({ ...blend, uniforms: ug, vertexShader: await glsl('quad'), fragmentShader: await glsl('glow') })); glow.frustumCulled = false;
  // camera flashes in the crowd: place, moment, power
  const NF = 5200, fp = new Float32Array(NF * 3), fe = new Float32Array(NF * 2); for (let i = 0; i < NF; i++) { const s = r(), w = r() * 1440 - 720, z = Math.pow(r(), .85) * 1436 + 2; fp.set(s < .56 ? [w, -720.12, z] : s < .90 ? [720.12, w, z] : [720 - Math.pow(r(), 1.6) * 1400, -720 + Math.pow(r(), 1.6) * 1400, 1441.3], i * 3); fe.set([Math.floor(60 + r() * 205), .35 + 1.1 * Math.pow(r(), 3)], i * 2); }
  const fg = new THREE.BufferGeometry(); fg.setAttribute('position', new THREE.BufferAttribute(fp, 3)); fg.setAttribute('ex', new THREE.BufferAttribute(fe, 2)); fg.boundingSphere = new THREE.Sphere(new THREE.Vector3(), 1e9); const uf = { uP: { value: null }, uR: u.uR, uU: u.uU, uF: u.uF, uTan: u.uTan, uAsp: u.uAsp, uPx: u.uPx, uFr: u.uFr, uFlashK: { value: 1 } };
  const flashes = new THREE.Points(fg, new THREE.RawShaderMaterial({ ...blend, uniforms: uf, vertexShader: await glsl('flash_v'), fragmentShader: await glsl('flash_f') })); flashes.frustumCulled = false;
  const cam = new THREE.Camera(), sc = [cities, sparks, glow, flashes].map(m => { const s = new THREE.Scene(); s.add(m); return s; });
  return function draw(f, c, target) {
    u.uUp.value = v3(c.up); u.uAlt.value = c.alt; u.uR.value = v3(c.R); u.uU.value = v3(c.U); u.uF.value = v3(c.F); u.uTan.value = c.tanY; u.uFr.value = f; u.uWave.value = c.wave; u.uSunV.value = v3(c.sun);
    ren.setRenderTarget(target); if (f > 60 && f < 268) { uf.uP.value = v3(c.pos); uf.uFlashK.value = ss(60, 84, f) * (1 - ss(262, 268, f)); ren.render(sc[3], cam); } if (f < 276) { ren.setRenderTarget(null); return; } if (f > 366) { ren.render(sc[0], cam); if (f < 426) { const lag = rows[Math.max(366, Math.floor(f - 5))].wave; u.uWaveT.value = lag; ren.render(sc[1], cam); } }
    // the dot: the cube as one warm light
    const q = project(c, [0, 0, 700], W, H), k = ss(282, 291, f) * (1 - ss(366, 372, f)), beat = f > 316 ? 1 + .16 * Math.pow(Math.max(0, Math.sin((f - 318) / 30 * Math.PI * 1.55)), 3) : 1; ug.uDot.value.set(q[0], H - q[1], k * beat, Math.max(key(f, [281, 1.0], [294, 1.25], [320, 1.0], [366, 1.0]), Math.min(5, 1500 / Math.max(1, q[2]) * 540 / c.tanY / 6.5))); ug.uPool.value = ss(296, 304, f) * (1 - ss(322, 350, f)); ug.uBurst.value = f >= 366 && f < 392 ? f - 366 : -1;
    // the sun: how much of the disc is above the edge of the Earth, and what the air leaves of its colour
    const toE = V.mul(c.up, -1), cs = V.dot(toE, c.sun), th = Math.acos(Math.min(1, Math.max(-1, cs))), lim = Math.asin(Math.min(1, R_E / c.r)), sp = project(c, V.add(c.pos, V.mul(c.sun, 1e10)), W, H), ht = cs > 0 ? c.r * Math.sin(th) - R_E : 1e9; let vis = cs > 0 ? (f > 400 ? ss(-.03, .004, th - lim) : ss(-.0046, .0062, th - lim)) : 1; if (c.alt < 6e4) vis *= ss(1.2e4, 6e4, c.alt); if (sp[2] < 0) vis = 0; vis *= sunShow(f);
    const out = Math.max(0, Math.max(-sp[0], sp[0] - W, -sp[1], sp[1] - H)) / H; vis *= Math.exp(-out * 5.5); const od = 34 * Math.exp(-Math.max(0, ht) / 9000), T = [.045, .105, .24].map(b => Math.exp(-b * od)); ug.uSunP.value.set(sp[0], H - sp[1], vis, out); ug.uSunC.value = v3([1 * T[0], .93 * T[1], .82 * T[2]]);
    const ce = project(c, [0, 0, -R_E], W, H); ug.uLimb.value = v3([ce[0], H - ce[1], Math.tan(lim) * H / 2 / c.tanY]); ug.uDawn.value = f > 400 ? ss(424, 446, f) : 0; ug.uGhost.value = f > 400 ? .8 : 1;
    ren.render(sc[2], cam); ren.setRenderTarget(null);
  };
}
