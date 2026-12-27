// Camera, sun, wave and counter from the shared table. Everything is kept in double precision here;
// the shaders only ever get numbers relative to a reference point near the camera.
export const R_E = 6371000;
export const CELL = [0.5, 0.4, 1.8];
const K = ['frame', 't', 'px', 'py', 'pz', 'tx', 'ty', 'tz', 'ux', 'uy', 'uz', 'fov', 'sx', 'sy', 'sz', 'wave', 'count'];
export let rows = [];
export async function loadCamera() {
  const t = await (await fetch('/data/camera.csv')).text();
  rows = t.trim().split('\n').slice(1).map(l => { const v = l.split(',').map(Number), o = {}; K.forEach((k, i) => o[k] = v[i]); return o; });
}
const lerp = (a, b, k) => a + (b - a) * k;
export const V = {
  sub: (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], add: (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]], mul: (a, k) => [a[0] * k, a[1] * k, a[2] * k],
  dot: (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], len: a => Math.hypot(a[0], a[1], a[2]), norm: a => { const l = Math.hypot(a[0], a[1], a[2]); return [a[0] / l, a[1] / l, a[2] / l]; },
  cross: (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]],
};
// any real frame number: straight line between neighbouring rows, exactly as the brief asks
export function camAt(f) {
  f = Math.max(0, Math.min(rows.length - 1, f)); const i = Math.min(rows.length - 2, Math.floor(f)), k = f - i, a = rows[i], b = rows[i + 1], o = {};
  for (const n of K) o[n] = lerp(a[n], b[n], k);
  o.pos = [o.px, o.py, o.pz]; o.tar = [o.tx, o.ty, o.tz]; o.F = V.norm(V.sub(o.tar, o.pos));
  o.R = V.norm(V.cross(o.F, [o.ux, o.uy, o.uz])); o.U = V.cross(o.R, o.F); o.sun = V.norm([o.sx, o.sy, o.sz]);
  o.C = [o.pos[0], o.pos[1], o.pos[2] + R_E]; o.r = V.len(o.C); o.alt = o.r - R_E;           // from the centre of the Earth, height above the ground
  o.up = V.mul(o.C, 1 / o.r); o.tanY = Math.tan(o.fov * Math.PI / 360); return o;
}
export function project(c, P, W, H) {                                     // world point -> pixel, depth
  const v = V.sub(P, c.pos), z = V.dot(v, c.F), F = H / 2 / c.tanY; return [W / 2 + F * V.dot(v, c.R) / z, H / 2 - F * V.dot(v, c.U) / z, z];
}
