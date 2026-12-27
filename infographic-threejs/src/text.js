// All letters except the big number: screen texts and world labels, drawn sharp after the film curve
import * as THREE from 'three';
import { glsl } from '/glsl.js';
import { project, V, rows } from '/cam.js';
import { LAYERS } from '/lights.js';
const ss = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); }, cl = x => Math.min(1, Math.max(0, x));
const land = x => { x = cl(x); const s = 1.4; return 1 + (s + 1) * (x - 1) ** 3 + s * (x - 1) ** 2; }, out = x => 1 - (1 - cl(x)) ** 3;
const RT = [.8660254, .5, 0], NAMES = ['Океания', 'Сев. Америка', 'Лат. Америка', 'Европа', 'Африка', 'Азия'], FL = [5, 37, 65, 72, 152, 469];
export async function makeText(ren, W, H, acc) {
  const c = document.createElement('canvas'), x = c.getContext('2d'); c.width = W; c.height = H; const t = new THREE.CanvasTexture(c); t.minFilter = t.magFilter = THREE.NearestFilter; t.generateMipmaps = false; t.flipY = true; t.premultiplyAlpha = true; t.colorSpace = THREE.NoColorSpace;
  const sh = document.createElement('canvas'), y = sh.getContext('2d'); const mc = document.createElement('canvas'), m = mc.getContext('2d'); mc.width = W; mc.height = H; const both = (a, fn) => { fn(x, a); fn(m, a * a); };          // m: what casts the soft shadow; it comes later and leaves earlier than the letters
  const D = 4; sh.width = Math.ceil(W / D); sh.height = Math.ceil(H / D);
  const q = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), new THREE.RawShaderMaterial({ glslVersion: THREE.GLSL3, transparent: true, depthTest: false, depthWrite: false, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor, uniforms: { t: { value: t }, tA: { value: acc.textures[0] }, tB: { value: acc.textures[1] }, tG: { value: acc.textures[2] }, uMask: { value: 0 }, uRes: { value: new THREE.Vector2(W, H) } }, vertexShader: await glsl('quad'), fragmentShader: 'precision highp float; uniform sampler2D t,tA,tB,tG; uniform float uMask; uniform vec2 uRes; out vec4 o; void main(){ ivec2 p=ivec2(gl_FragCoord.xy); o=texelFetch(t,p,0); if(uMask>0.){ float n=texelFetch(tG,p,0).a/max(texelFetch(tA,p,0).a+texelFetch(tB,p,0).a,1.); o*=1.-n; } }' })); q.frustumCulled = false; const sc = new THREE.Scene(); sc.add(q); const cam = new THREE.Camera(), k = H / 1080;
  x.font = '800 100px UnbX'; const dw = Math.max(...'0123456789'.split('').map(d => x.measureText(d).width)) / 100;
  // world text on the plane RT-Z: an affine frame at its anchor, exact enough for letters of 120 m at 3-4 km
  function world(c3, P, em, s, col, align, a, rise = 0) {
    const o = project(c3, P, W, H), r = project(c3, V.add(P, V.mul(RT, 100)), W, H), u = project(c3, V.add(P, [0, 0, 100]), W, H); if (o[2] < 1) return; const ax = (r[0] - o[0]) / 100, ay = (r[1] - o[1]) / 100, bx = (u[0] - o[0]) / 100, by = (u[1] - o[1]) / 100, F = 100, e = em / F;
    both(a, (x, a) => { x.save(); x.setTransform(ax * e, ay * e, -bx * e, -by * e, o[0], o[1]); x.font = `600 ${F}px UnbS`; x.textAlign = align; x.textBaseline = 'middle'; x.globalAlpha = a; x.fillStyle = col; x.fillText(s, 0, rise * F); x.restore(); });
  }
  function line(c3, A, B, k0, k1, col, w, a) { const p = project(c3, V.add(A, V.mul(V.sub(B, A), k0)), W, H), q = project(c3, V.add(A, V.mul(V.sub(B, A), k1)), W, H); if (p[2] < 1 || q[2] < 1 || k1 <= k0) return; both(a, (x, a) => { x.save(); x.globalAlpha = a; x.strokeStyle = col; x.lineWidth = w * k; x.lineCap = 'round'; x.beginPath(); x.moveTo(p[0], p[1]); x.lineTo(q[0], q[1]); x.stroke(); x.restore(); }); return q; }
  function shadow(blur, alpha, dy = 0) {                              // a soft dark cushion under the letters, so they never fight with the background
    y.setTransform(1, 0, 0, 1, 0, 0); y.clearRect(0, 0, sh.width, sh.height); y.filter = `blur(${Math.max(.5, blur * k / D)}px)`; y.drawImage(mc, 0, 0, sh.width, sh.height); y.filter = 'none'; y.globalCompositeOperation = 'source-in'; y.fillStyle = '#0b1020'; y.fillRect(0, 0, sh.width, sh.height); y.globalCompositeOperation = 'source-over';
    x.save(); x.setTransform(1, 0, 0, 1, 0, 0); x.globalCompositeOperation = 'destination-over'; x.imageSmoothingQuality = 'high'; for (const g of alpha) { x.globalAlpha = g; x.drawImage(sh, 0, dy * k, W, H); } x.restore();
  }
  return function draw(f, c3, target = null) {
    for (const z of [x, m]) { z.setTransform(1, 0, 0, 1, 0, 0); z.clearRect(0, 0, W, H); } let any = false; q.material.uniforms.uMask.value = f >= 206 && f < 216 ? 1 : 0;
    if (f >= 156 && f <= 262) {
      any = true; let top = 1440; const bye = i => 1 - ss(247 + i * 1.2, 255 + i * 1.2, f);
      for (let i = 0; i < 6; i++) { const mid = top - FL[i] * .9; top -= FL[i] * 1.8; const t = (f - 156 - 7 * i) / 1, z = 1500 - 215 * i; if (t < 0) continue; const b = bye(i), gone = 1 - b, A = V.add(V.mul(RT, 990), [0, 0, mid]), B = V.add(V.mul(RT, 1190), [0, 0, z]);
        line(c3, A, B, gone, out(t / 7), LAYERS[i], 3.2, 1); const p0 = project(c3, A, W, H); if (b > 0) both(1, x => { x.save(); x.fillStyle = LAYERS[i]; x.beginPath(); x.arc(p0[0], p0[1], 5.2 * k * land(t / 6) * b, 0, 7); x.fill(); x.restore(); });
        const l = land((t - 3) / 9), sl = (1 - l) * -70 + gone * 60; if (t > 2) world(c3, V.add(V.mul(RT, 1215 + sl), [0, 0, z]), 120, NAMES[i], LAYERS[i], 'left', cl((t - 2) / 3) * b); }
      if (f >= 176) { const t = f - 176, b = bye(3), l = land(t / 10), h = 1440 * out(t / 12), A = V.mul(RT, -1050), a = cl(t / 4) * b; line(c3, A, V.add(A, [0, 0, 1440]), 0, h / 1440 * b, '#fff', 3.2, 1); if (b > 0) for (const [zz, on] of [[0, 1], [1440, h > 1430 ? 1 : 0]]) if (on) line(c3, V.add(V.mul(RT, -1050 - 26 * b), [0, 0, zz]), V.add(V.mul(RT, -1050 + 26 * b), [0, 0, zz]), 0, 1, '#fff', 3.2, b);
        world(c3, V.add(V.mul(RT, -1090 - 50 * (1 - l)), [0, 0, 1040]), 120, '1440 м', '#fff', 'right', a); world(c3, [-1390, -1033, 930 - 60 * (1 - l)], 120, '828 м', '#fff', 'center', a); }
      shadow(9, [.55, .55]); 
    }
    if (f >= 6 && f <= 206) {
      any = true; const s = String(Math.round(rows[Math.min(449, Math.round(f))].count)), a = ss(5, 9, f) * (1 - ss(200, 206, f)), n = s.length, g = .30, sp = Math.floor((n - 1) / 3); let grow = 0; for (let i = 1; i < 7; i++) if (f - i >= 6 && String(rows[Math.max(0, Math.round(f - i))].count).length < n) grow = Math.max(grow, 1 - i / 7); const e = 92 * k * (1 + .07 * grow * (f > 40 ? 1 : 0)) * (.86 + .14 * land((f - 5) / 7)) * (1 - .06 * ss(200, 206, f));
      const w = (n * dw + sp * g) * e; both(a, (x, a) => { let px = 960 * k - w / 2; x.save(); x.globalAlpha = a; x.font = `800 ${e}px UnbX`; x.textAlign = 'center'; x.textBaseline = 'alphabetic'; x.fillStyle = '#fff'; const by = 976 * k + e * .355; for (let i = 0; i < n; i++) { if (i && (n - i) % 3 === 0) px += g * e; x.fillText(s[i], px + dw * e / 2, by); px += dw * e; } x.restore(); }); shadow(12, [.60, .45], 2);
    }
    if (f >= 330 && f <= 372) {
      const o = project(c3, [0, 0, 0], W, H), a = ss(334, 341, f) * (1 - ss(360, 366, f)), r = land((f - 332) / 9), leave = ss(359, 367, f); if (a > 0) { any = true; x.save(); x.globalAlpha = a; x.strokeStyle = '#fff'; x.lineWidth = 2.4 * k; x.beginPath(); x.arc(o[0], o[1], (32 * r + 40 * leave) * k, 0, 7); x.stroke();
        const t = cl((f - 337) / 8); x.font = `600 ${60 * k}px UnbS`; x.textAlign = 'left'; x.textBaseline = 'middle'; x.fillStyle = '#fff'; x.globalAlpha = a * t; x.fillText('все мы', o[0] + (52 - 16 * (1 - land(t))) * k, o[1] + 1.5 * k); x.restore(); }
    }
    if (!any) return; t.needsUpdate = true; ren.setRenderTarget(target); ren.render(sc, cam); ren.setRenderTarget(null);
  };
}
