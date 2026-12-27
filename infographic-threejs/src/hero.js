// What the hero does: looks into the lens, blinks at F8, smiles, waves F14-F46, then follows the camera with his eyes
import { V } from '/cam.js';
const ss = (a, b, x) => { x = Math.min(1, Math.max(0, (x - a) / (b - a))); return x * x * (3 - 2 * x); }, mix = (a, b, k) => a + (b - a) * k;
const back = x => { x = Math.min(1, Math.max(0, x)); const s = 1.25; return 1 + (s + 1) * (x - 1) ** 3 + s * (x - 1) ** 2; };           // goes a little too far and comes back
export function heroPose(f, cam, feet, rel, s, v3, v4) {
  const t = f / 30, to = V.sub(cam.pos, [feet[0], feet[1], feet[2] + 1.42]), az = Math.atan2(to[0], to[1]), body = az - .07 + .012 * Math.sin(t * 2.1), Y = [Math.sin(body), Math.cos(body), 0], X = [-Y[1], Y[0], 0];
  // X: to the right for the viewer. He faces Y, so the viewer's right is his left
  s('uHeroP', v3(rel(feet))); s('uHeroX', v3(X)); s('uHeroY', v3(Y));
  const blink = Math.max(1 - Math.min(1, Math.abs(f - 8) / 2.6), 1 - Math.min(1, Math.abs(f - 58) / 2.6), 1 - Math.min(1, Math.abs(f - 104) / 2.6)), smile = mix(.42, 1, ss(9, 17, f)), up = ss(12, 20, f) * (1 - ss(47, 60, f));
  const el = Math.atan2(to[2], Math.hypot(to[0], to[1])), turn = -.07 * .9 + .05 * Math.sin(t * 1.7), nod = el * .55 - .02 + .035 * ss(12, 20, f), tilt = .055 * Math.sin((f - 14) / 32 * Math.PI * 2) * up + .05 * ss(12, 22, f) * (1 - ss(60, 90, f));
  s('uHead', v4([-turn, nod, tilt, ss(9, 16, f) * .8])); s('uFace', v4([Math.min(1, blink * 1.25), smile, -.02 - .3 * Math.sin(turn), .15 + el * .6]));
  // the arm: up with a small overshoot, three swings, down
  const k = back((f - 12) / 9) * (1 - ss(48, 61, f)), sw = Math.sin((f - 18) / 30 * Math.PI * 2 * 2.55) * ss(17, 21, f) * (1 - ss(44, 50, f)), A = (a, b) => a.map((x, i) => mix(x, b[i], k));
  const e = A([.196, -.005, .925], [.262, .075, 1.105]), a = .16 + .36 * sw, w = A([.205, .060, .752], [e[0] + .172 * Math.sin(a), .118 + .012 * sw, e[2] + .172 * Math.cos(a)]);
  if (k > .5) { e[0] += .008 * sw; }
  const dir = V.norm(V.sub(w, e)), late = Math.sin((f - 19.6) / 30 * Math.PI * 2 * 2.55) * ss(17, 21, f) * (1 - ss(44, 50, f)), pf = V.norm(V.add(dir, [.20 * late * k, .03 * k, 0])), n0 = V.norm(A([-.9, .3, 0], [-.12, 1, .10])), side = V.norm(V.cross(n0, pf));
  s('uElbow', v3(e)); s('uWrist', v3(w)); s('uPalmF', v3(pf)); s('uPalmS', v3(side));
  const br = .004 * Math.sin(t * 2.6); s('uElbow2', v3([-.200 - br, -.012, .925])); s('uWrist2', v3([-.212 - br, .058, .755]));
}
