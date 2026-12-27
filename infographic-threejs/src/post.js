// From light to picture: keeps a normalised HDR copy, makes the bloom pyramid, runs the film curve
import * as THREE from 'three';
import { mat } from '/bake.js';
const v2 = (a, b) => new THREE.Vector2(a, b), v3 = a => new THREE.Vector3(...a);
export async function makePost(R, W, H, acc) {
  const o = { format: THREE.RGBAFormat, type: THREE.HalfFloatType, depthBuffer: false, minFilter: THREE.LinearFilter, magFilter: THREE.LinearFilter }, L = 6, hdr = new THREE.WebGLRenderTarget(W, H, { ...o, type: THREE.FloatType }), a = [], b = [];
  for (let i = 0; i < L; i++) { const w = Math.max(2, Math.ceil(W / 2 ** (i + 1))), h = Math.max(2, Math.ceil(H / 2 ** (i + 1))); a.push(new THREE.WebGLRenderTarget(w, h, o)); b.push(new THREE.WebGLRenderTarget(w, h, o)); }
  const pre = new THREE.WebGLRenderTarget(W, H, { ...o, minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter }), un = { tA: { value: acc.textures[0] }, tB: { value: acc.textures[1] }, tG: { value: acc.textures[2] }, tP: { value: pre.texture }, uK: { value: .45 } }, mq = await mat('pre', un), mn = await mat('nlm', un), ud = { tS: { value: null }, uPx: { value: v2(1, 1) }, uUp: { value: 0 }, uFirst: { value: 0 } }, md = await mat('down', ud), ub = { tS: { value: null }, uDir: { value: v2(0, 0) }, uSz: { value: v2(1, 1) } }, mb = await mat('blur', ub);
  const u = { tA: { value: hdr.texture }, uExp: { value: 1 }, uBloom: { value: .05 }, uFrame: { value: 0 }, uSat: { value: 1 }, uCurve: { value: 2 }, uVig: { value: .18 }, uGrain: { value: .022 }, uToe: { value: 0 }, uRes: { value: v2(W, H) }, uWB: { value: v3([1, 1, 1]) } }; for (let i = 0; i < L; i++) u['tB' + (i + 1)] = { value: a[i].texture };
  const mp = await mat('post', u);
  return {
    hdr, u, normalise(k = .45) { un.uK.value = k; R.draw(mq, pre); R.draw(mn, hdr); },
    develop(k, target = null) {
      let src = hdr; for (let i = 0; i < L; i++) { ud.tS.value = src.texture; ud.uPx.value.set(1 / src.width, 1 / src.height); R.draw(md, a[i]); src = a[i]; }
      for (let i = 0; i < L; i++) { ub.uSz.value.set(a[i].width, a[i].height); ub.tS.value = a[i].texture; ub.uDir.value.set(1.35 / a[i].width, 0); R.draw(mb, b[i]); ub.tS.value = b[i].texture; ub.uDir.value.set(0, 1.35 / a[i].height); R.draw(mb, a[i]); }
      for (const [n, x] of Object.entries(k)) if (u[n]) { if (n === 'uWB') u[n].value.set(...x); else u[n].value = x; } R.draw(mp, target);
    },
  };
}
