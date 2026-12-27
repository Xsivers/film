import * as THREE from 'three';
import { FullScreenQuad } from 'three/addons/postprocessing/Pass.js';
import { loadCamera, camAt, project, rows, V, R_E, CELL } from '/cam.js';
import { glsl } from '/glsl.js';
import { mat, bakePeople, bakeDunes, bakeText, makeCity, bakeAir, sunColor, bakeNoise, bakeWeather } from '/bake.js';
import { heroPose } from '/hero.js';
import { makePost } from '/post.js';
import { look, key } from '/look.js';
import { makeLights, sunShow } from '/lights.js';
import { makeText } from '/text.js';

let ren, gl, W, H, Q, O = {}, quad, acc, B = {}, U, airT, envT, envM, post = {}, lights, text, cheerM, cheerT; const M = {}, v2 = (a, b) => new THREE.Vector2(a, b), v3 = a => new THREE.Vector3(...a), v4 = a => new THREE.Vector4(...a);
// how long the shutter stays open, in frames. While the camera races away from the wall it is short, so that floors and single people stay readable
const shutter = f => key(f, [62, .5], [72, .26], [80, .17], [90, .13], [107, .13], [115, .22], [130, .5], [258, .5], [264, .30], [274, .32], [283, .5]);
const samples = f => f < 50 ? 44 : f < 94 ? 36 : f < 128 ? 34 : f < 262 ? 40 : f < 300 ? 56 : 80;                 // final quality: more where the lens blurs, less where the crowd itself is the texture
export const SPP = { draft: 12, test: 16, look: 32, final: samples };
const R = { draw(m, rt = null, layer = 0) { quad.material = m; ren.setRenderTarget(rt, layer); quad.render(ren); ren.setRenderTarget(null); } };
const ss = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); };

async function init(o) {
  W = o.width; H = o.height; Q = o.quality; O = o.opts || {}; await loadCamera(); await document.fonts.load('800 40px UnbX', '0123456789'); await document.fonts.load('600 40px UnbS', 'Абв');
  ren = new THREE.WebGLRenderer({ antialias: false, powerPreference: 'high-performance', preserveDrawingBuffer: true }); ren.setPixelRatio(1); ren.setSize(W, H); ren.outputColorSpace = THREE.LinearSRGBColorSpace; ren.autoClear = false; document.body.append(ren.domElement);
  ren.debug.onShaderError = (g, p, vs, fs) => { const l = g.getShaderInfoLog(fs) || g.getProgramInfoLog(p) || '?', src = g.getShaderSource(fs).split('\n'); console.log('SHADER ' + l.slice(0, 1500)); for (const m of l.matchAll(/0:(\d+)/g)) console.log(m[1] + ': ' + (src[m[1] - 1] || '').slice(0, 400)); throw new Error('shader'); };
  ren.domElement.addEventListener('webglcontextlost', () => console.log('error: the graphics context is lost')); gl = ren.getContext(); gl.getExtension('EXT_float_blend'); gl.getExtension('EXT_color_buffer_float'); gl.getExtension('OES_texture_float_linear'); const e = gl.getExtension('WEBGL_debug_renderer_info'), dev = gl.getParameter(e.UNMASKED_RENDERER_WEBGL);
  quad = new FullScreenQuad(null); const t = performance.now();
  Object.assign(B, await bakePeople(R)); B.dune = await bakeDunes(R); B.noise = await bakeNoise(R); B.text = bakeText(); B.city = makeCity();
  acc = new THREE.WebGLRenderTarget(W, H, { count: 3, format: THREE.RGBAFormat, type: THREE.FloatType, depthBuffer: false, minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter });
  envT = new THREE.WebGLRenderTarget(256, 128, { format: THREE.RGBAFormat, type: THREE.HalfFloatType, depthBuffer: false, wrapS: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter });
  const land = new Uint8Array(await (await fetch('/data/land_8192x4096.raw')).arrayBuffer()); B.land = new THREE.DataTexture(land, 8192, 4096, THREE.RedFormat, THREE.UnsignedByteType); Object.assign(B.land, { wrapS: THREE.RepeatWrapping, generateMipmaps: true, minFilter: THREE.LinearMipmapLinearFilter, magFilter: THREE.LinearFilter, anisotropy: 8, needsUpdate: true, unpackAlignment: 1 });
  const la = 24.75 * Math.PI / 180, lo = 55.35 * Math.PI / 180, E = [-Math.sin(lo), Math.cos(lo), 0], N = [-Math.sin(la) * Math.cos(lo), -Math.sin(la) * Math.sin(lo), Math.cos(la)], Up = [Math.cos(la) * Math.cos(lo), Math.cos(la) * Math.sin(lo), Math.sin(la)];
  U = Object.fromEntries(['tHead', 'tBody', 'tHeadD', 'tBodyD', 'uRef', 'uTime', 'uDusk', 'uSpread', 'uFlash', 'uRes', 'uTan', 'uCP', 'uCB', 'uCU', 'uShut', 'uFocus', 'uLens', 'uSun', 'uSunE', 'uS0', 'uSN', 'uFrame', 'uDist', 'uDepth', 'uDust', 'uE0', 'tTr', 'tMs', 'uWref', 'tDune', 'tText', 'tCity', 'tEnv', 'uTextO', 'uTextS', 'uCityO', 'uCityN', 'uDuneK', 'tLand', 'uENU', 'uHeroP', 'uHeroX', 'uHeroY', 'uHead', 'uFace', 'uElbow', 'uWrist', 'uPalmF', 'uPalmS', 'uElbow2', 'uWrist2', 'uEnvAlt', 'uEnvK', 'uAirK', 'tNoise', 'uCloudK', 'uSunMul', 'uSunPow', 'tWeather', 'uMoon', 'uMoonE', 'uSpace', 'uStars', 'uLowCl', 'tCheer', 'uHalf', 'uRing', 'uFall', 'uKick', 'uCover', 'uSunR', 'uLandK', 'uVeil', 'uSandS', 'uFront', 'uRing2', 'uDisc'].map(k => [k, { value: 0 }]));
  const s = (k, x) => U[k].value = x; for (const k of ['tHead', 'tBody', 'tHeadD', 'tBodyD']) s(k, B[k]); s('tDune', B.dune); s('tNoise', B.noise); s('tText', B.text.tex); s('uTextS', B.text.size); s('tCity', B.city.tex); s('uCityN', B.city.n); s('tLand', B.land); s('uRes', v2(W, H)); s('uENU', new THREE.Matrix3().set(E[0], N[0], Up[0], E[1], N[1], Up[1], E[2], N[2], Up[2])); s('uE0', v3([1, .965, .90].map(x => x * 4.4))); s('uDuneK', 1); s('uDepth', O.depth ?? 1);
  s('tWeather', await bakeWeather(R, U)); envM = await mat('env', U); cheerM = await mat('cheer', { uTime: U.uTime }); cheerT = new THREE.WebGLRenderTarget(720, 720, { format: THREE.RedFormat, type: THREE.HalfFloatType, depthBuffer: false, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter }); post = await makePost(R, W, H, acc); lights = await makeLights(ren, U, W, H); text = await makeText(ren, W, H, acc);
  gl.finish(); console.log('[bake] ' + (performance.now() - t).toFixed(0) + ' ms'); return dev;
}
async function material(f, d) {
  const def = {}; if (f <= 118 && !O.nohero) def.HERO = 1; if (d < 3e5) def.CROWD = 1; if (f >= 100 || O.world) def.WORLD = 1; Object.assign(def, { MAXC: f < 112 ? 72 : 20, STEPS: 26, HSTEPS: 96, AIRN: f < 262 ? 10 : 18, CLOUDN: f < 262 ? 2 : 4 }, O.def); for (const x of Object.keys(def)) if (def[x] === null) delete def[x]; const k = JSON.stringify(def);
  if (!M[k]) { M[k] = await mat('scene', U, def, { blending: THREE.CustomBlending, blendEquation: THREE.AddEquation, blendSrc: THREE.OneFactor, blendDst: THREE.OneFactor, transparent: true }); } return M[k];
}
const sync = () => { const p = new Float32Array(4); gl.finish(); ren.readRenderTargetPixels(acc, 0, 0, 1, 1, p); };
let rate = 0;                                                             // seconds per pixel sample, measured, to keep every draw short
async function render(f) {
  const t0 = performance.now(), dbg = O.cam, half = .5 * (O.shut ?? shutter(f)) * (O.shutter ?? 1), cams = [camAt(f - half), camAt(f), camAt(f + half)];
  if (dbg) for (const c of cams) { c.pos = dbg.pos; c.F = V.norm(V.sub(dbg.tar, dbg.pos)); c.R = V.norm(V.cross(c.F, [0, 0, 1])); c.U = V.cross(c.R, c.F); c.C = [c.pos[0], c.pos[1], c.pos[2] + R_E]; c.r = V.len(c.C); c.alt = c.r - R_E; c.up = V.mul(c.C, 1 / c.r); if (dbg.fov) c.tanY = Math.tan(dbg.fov * Math.PI / 360); }
  const c = cams[1], O0 = [-720, -720, 0], ref = c.pos.map((x, i) => Math.floor((x - O0[i]) / CELL[i])), wref = ref.map((x, i) => O0[i] + x * CELL[i]), rel = p => V.sub(p, wref), d = V.len(V.sub(c.pos, [0, 0, 720])), s = (k, x) => U[k].value = x;
  s('uRef', { x: ref[0], y: ref[1], z: ref[2], isV: 1 }); U.uRef.value = new THREE.Vector3(...ref); s('uWref', v3(wref)); s('uCP', cams.map(q => v3(rel(q.pos)))); s('uCB', cams.map(q => new THREE.Matrix3().set(q.R[0], q.U[0], q.F[0], q.R[1], q.U[1], q.F[1], q.R[2], q.U[2], q.F[2]))); s('uCU', cams.map(q => v4([...q.up, q.alt])));
  const hero = [719.75, -719.8, 1440], hd = V.len(V.sub(c.pos, [719.75, -719.8, 1441.42]));
  s('uTan', c.tanY); s('uTime', (O.time ?? f) / 30); s('uFrame', f + 1); s('uDist', d); s('uFocus', hd - .12); s('uLens', O.lens ?? .030 * (1 - ss(20, 84, f)) * Math.min(1, 1.75 / 1.75)); s('uSun', v3(c.sun)); s('uDusk', ss(264, 288, f)); s('uFlash', f);
  const K = { ...look(f), ...(O.look || {}) }, dust = K.dust; if (!airT || airT.dust !== dust) { airT = await bakeAir(R, dust, airT); s('tTr', airT.tr.texture); s('tMs', airT.ms.texture); } s('uDust', dust);
  const sc = sunColor(700, c.sun[2], dust), e0 = U.uE0.value; s('uSunE', v3(sc.map((x, i) => Math.pow(x, K.sunP) * [e0.x, e0.y, e0.z][i] * K.sunK * (x > 0 ? 1 : 0)))); s('uEnvK', K.envK); s('uAirK', K.airK); s('uCloudK', K.cloud); s('uLowCl', K.low); s('uCover', K.cover); s('uSunR', K.sunR); s('uLandK', K.land); s('uVeil', K.veil); s('uSandS', K.sand); s('uFront', K.front); s('uDisc', sunShow(f)); s('uSunMul', K.sunK); s('uSunPow', K.sunP); R.draw(cheerM, cheerT); s('tCheer', cheerT.texture); s('uEnvAlt', 700); s('tEnv', null); R.draw(envM, envT); s('tEnv', envT.texture);
  const mo = V.norm(V.add(V.add(V.mul(c.R, .46), V.mul(c.U, -.30)), V.mul(c.F, -.80))); s('uMoon', v3(mo)); s('uMoonE', v3([.56, .74, 1].map(x => x * K.moon))); s('uSpace', ss(276, 296, f)); s('uStars', K.stars * ss(284, 300, f));
  s('uCityO', v3(rel([-1390, -1033, 0]))); const NR = [.5, -.8660254, 0], fallAt = g => g < 208 ? 1150 + (208 - g) * 40 : g < 214 ? 1150 * (1 - ((g - 208) / 6) ** 2) : -11 * Math.exp(-(g - 214) / 2.6) * Math.cos((g - 214) * .55); s('uTextO', v4([...rel([NR[0] * 1230, NR[1] * 1230, -.5]), f + half < 208 && !O.world ? 1e4 : 0])); s('uFall', v3([f - half, f, f + half].map(fallAt))); s('uKick', f >= 213.8 && f < 258 ? (f - 213.8) / 30 : -1);
  const ringR = (a, b) => Math.max(.35, (hd - 1.4) * (.10 + 1.25 * Math.pow(Math.min(1, Math.max(0, (f - a) / (b - a))), 1.35))); s('uRing', v4([ringR(58, 98), ss(58, 64, f) * (1 - ss(94, 102, f)), ss(120, 138, f), ss(84, 90, f) * (1 - ss(126, 136, f))])); s('uRing2', ringR(84, 130))
  heroPose(f, c, hero, rel, s, v3, v4);
  const m = await material(f, d), qs = SPP[Q] ?? 16, spp = O.spp ?? (typeof qs === 'function' ? qs(f) : qs); s('uHalf', spp >> 1); ren.setRenderTarget(acc); ren.setClearColor(0, 0); ren.clear(); quad.material = m;
  // tiles: every draw is kept under about a quarter of a second, so the card stays responsive
  const X0 = O.crop ? O.crop[0] : 0, X1 = O.crop ? O.crop[2] : W, y0 = O.crop ? H - O.crop[3] : 0, y1 = O.crop ? H - O.crop[1] : H, WW = X1 - X0; let y = y0;
  if (!m.warm) { acc.scissorTest = true; acc.scissor.set(0, 0, 8, 8); s('uS0', 0); s('uSN', 1); const q = performance.now(); ren.setRenderTarget(acc); quad.render(ren); sync(); m.warm = true; console.log('[compile] ' + (performance.now() - q).toFixed(0) + ' ms'); ren.setRenderTarget(acc); ren.clear(); m.rate = 1.2e-7; }
  const tr = performance.now(); let N = 0; const floor = d < 3e5 ? 4.5e-8 : 6e-9; m.rate = d < 3e5 ? 2.5e-7 : 6e-8;        // every frame starts careful: the last rows of the frame before were cheap sky
  while (y < y1) {
    let budget = .22 / m.rate / WW, h = Math.max(4, Math.min(y1 - y, Math.round(budget / spp))), sn = spp; if (h < 16) { h = Math.min(16, y1 - y); sn = Math.max(1, Math.min(spp, Math.floor(budget / h))); }
    acc.scissorTest = true; acc.scissor.set(X0, y, WW, h);
    for (let k = 0; k < spp; k += sn) { const n = Math.min(sn, spp - k), q = performance.now(); s('uS0', k); s('uSN', n); ren.setRenderTarget(acc); quad.material = m; quad.render(ren); sync(); const dt = (performance.now() - q) / 1000; m.rate = Math.max(floor, m.rate * .4 + .6 * dt / (WW * h * n)); N++; }
    y += h;
  }
  acc.scissorTest = false; const tt = performance.now();
  post.normalise(O.nlm ?? key(f, [0, .5], [70, .5], [110, .8], [300, .8], [320, .5])); if (f > 60 && !O.nolights) lights(f, c, post.hdr); post.develop({ uExp: K.exp * (O.exp ?? 1), uFrame: f, uSat: K.sat, uBloom: K.bloom, uWB: K.wb, uCurve: O.curve ?? 2, uGrain: O.grain ?? .022 }); if (!O.notext) text(f, c); gl.finish();
  const blob = await new Promise(r => ren.domElement.toBlob(r, 'image/png'));
  return { blob, info: `trace ${((tt - tr) / 1000).toFixed(2)} s, ${N} draws, ${(m.rate * 1e9).toFixed(1)} ns per sample` };
}
window.api = { init, render };
