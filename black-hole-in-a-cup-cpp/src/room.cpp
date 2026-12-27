#include "room.h"
namespace room {
V3 sunDir, sunCol(10.8f, 9.0f, 6.5f), skyLow(1.75f, 1.62f, 1.42f), skyTop(1.10f, 1.32f, 1.72f); float sunRadius = 0.0048f;
static V3 sa, sb; static std::vector<V3> outT; constexpr int OW = 128, OH = 96;
// the garden: one picture over azimuth and height, already out of focus, because the lens looks at the cup
constexpr int GW = 2048, GH = 1024; constexpr float GA = 1.45f, GE0 = -.75f, GE1 = .95f; static std::vector<V3> gard, gardS;
struct Leaf { V2 c, d; float l, w; }; static std::vector<Leaf> leaf; static std::vector<std::array<V2, 2>> stem;
static V3 paint(float a, float e) {
  V3 s = mix(skyLow, skyTop, smooth(.02f, .8f, e)); float cl = smooth(-.05f, .45f, fbm(V3(a * 1.6f, e * 4.2f, 3), 4)); s = mix(s, V3(1.95f, 1.90f, 1.82f), .55f * cl);
  auto layer = [&](float top, float amp, float f, V3 dark, V3 lite, float seed, float den) {   // crowns of trees with light behind them
    float h = top + amp * noise(V3(a * f, seed, 0)) + amp * .45f * noise(V3(a * f * 2.7f, seed, 1)) + amp * .25f * noise(V3(a * f * 7, seed, e * 9)); float g = smooth(h + .012f, h - .012f, e); if (g <= 0) return; float n = .5f + .5f * fbm(V3(a * f * 3.1f, e * f * 3.4f, seed), 4); float rim = smooth(h - .09f, h, e); V3 c = mix(dark, lite, smooth(.36f, .72f, n + .22f * rim)); float hole = smooth(.62f, .74f, n) * den; c = mix(c, V3(1.9f, 1.75f, 1.35f), hole); s = mix(s, c, g); };
  layer(.30f, .10f, 2.1f, V3(.62f, .74f, .62f), V3(1.05f, 1.10f, .80f), 4.f, .25f); layer(.17f, .10f, 3.0f, V3(.27f, .38f, .17f), V3(.98f, 1.02f, .46f), 9.f, .55f); layer(.015f, .05f, 5.0f, V3(.13f, .20f, .070f), V3(.72f, .80f, .28f), 17.f, .30f);
  for (int k = 0; k < 5; k++) { float x = -.95f + .43f * k + .12f * rnd1(k, 3) + .03f * e + .012f * noise(e * 6, k); float w = .012f + .010f * rnd1(k, 4); if (e < .55f) s = mix(s, V3(.17f, .15f, .10f), .8f * smooth(w + .006f, w - .006f, std::fabs(a - x)) * smooth(.5f, .25f, e)); }
  if (e < -.05f) { V3 l = mix(V3(.62f, .72f, .22f), V3(1.25f, 1.20f, .46f), smooth(-.1f, .35f, noise(V3(a * 5, e * 22, 5)) + .3f * noise(V3(a * 17, e * 50, 6)))); s = mix(s, l, smooth(-.05f, -.09f, e)); }
  return s;
}
static void listLeaves();
static V3 look(const std::vector<V3>& g, float a, float e) { float x = clampf((a + GA) / (2 * GA) * GW - .5f, 0, GW - 1.01f), y = clampf((e - GE0) / (GE1 - GE0) * GH - .5f, 0, GH - 1.01f); int i = int(x), j = int(y); x -= i; y -= j; const V3* p = &g[size_t(j) * GW + i]; return mix(mix(p[0], p[1], x), mix(p[GW], p[GW + 1], x), y); }
static void initGarden() {
  gard.resize(size_t(GW) * GH); std::vector<V3> t(gard.size()); const float da = 2 * GA / GW, de = (GE1 - GE0) / GH;
#pragma omp parallel for schedule(dynamic, 8) num_threads(g_threads)
  for (int j = 0; j < GH; j++) for (int i = 0; i < GW; i++) gard[size_t(j) * GW + i] = paint(-GA + da * (i + .5f), GE0 + de * (j + .5f));
  auto blur = [&](std::vector<V3>& g, float r) { for (int p = 0; p < 2; p++) { int rx = std::max(1, int(r / da * .62f)), ry = std::max(1, int(r / de * .62f));
#pragma omp parallel for num_threads(g_threads)
    for (int j = 0; j < GH; j++) { V3 s; auto G = [&](int i) { return g[size_t(j) * GW + std::clamp(i, 0, GW - 1)]; }; for (int i = -rx; i <= rx; i++) s += G(i); for (int i = 0; i < GW; i++) { t[size_t(j) * GW + i] = s / float(2 * rx + 1); s += G(i + rx + 1) - G(i - rx); } }
#pragma omp parallel for num_threads(g_threads)
    for (int i = 0; i < GW; i++) { V3 s; auto G = [&](int j) { return t[size_t(std::clamp(j, 0, GH - 1)) * GW + i]; }; for (int j = -ry; j <= ry; j++) s += G(j); for (int j = 0; j < GH; j++) { g[size_t(j) * GW + i] = s / float(2 * ry + 1); s += G(j + ry + 1) - G(j - ry); } } } };
  blur(gard, .016f); Rng r(21);   // light between the leaves becomes discs of light
  for (int k = 0; k < 900; k++) { float a = r.f(-GA, GA), h = .17f + .12f * noise(V3(a * 3, 9, 0)); float e = h + r.f(-.16f, .14f) - (r.f() < .25f ? r.f(0.f, .22f) : 0); float R = r.f(.008f, .021f), v = .10f + .95f * fpow(r.f(), 3.f); V3 c = mix(V3(1.f, .93f, .62f), r.f() < .4f ? V3(.72f, .95f, .36f) : V3(1.f, 1.f, .95f), r.f()) * v; int i0 = int((a - R + GA) / da), i1 = int((a + R + GA) / da) + 1, j0 = int((e - R - GE0) / de), j1 = int((e + R - GE0) / de) + 1; for (int j = std::max(j0, 0); j <= std::min(j1, GH - 1); j++) for (int i = std::max(i0, 0); i <= std::min(i1, GW - 1); i++) { float q = std::sqrt(sq(-GA + da * (i + .5f) - a) + sq(GE0 + de * (j + .5f) - e)) / R; gard[size_t(j) * GW + i] += c * (smooth(1.f, .90f, q) * (.72f + .28f * q * q)); } }
  gardS = gard; blur(gardS, .07f);
}
void init() {
  float az = 50 * PI / 180, el = 33 * PI / 180; sunDir = norm(V3(-fsin(az) * fcos(el), fcos(az) * fcos(el), fsin(el))); basis(sunDir, sa, sb); initGarden();
  outT.resize(OW * OH); for (int j = 0; j < OH; j++) for (int i = 0; i < OW; i++) { V3 s; for (int k = 0; k < 16; k++) { float a = ((i + (k % 4 + .5f) / 4) / OW - .5f) * PI, e = ((j + (k / 4 + .5f) / 4) / OH - .5f) * PI; s += outside(V3(fsin(a) * fcos(e), fcos(a) * fcos(e), fsin(e)), .06f); } outT[j * OW + i] = s / 16.f; }
  Rng r(11);  // a plant on the sill, its shadow lies on the table behind the cup
  for (int s = 0; s < 11; s++) { V2 p{-104.f + r.f(-5, 5), WZ0 + 24}; float a = PI / 2 + r.f(-0.62f, 0.62f); int n = 9 + int(r.f() * 7); for (int i = 0; i < n; i++) { V2 q = p + V2{fcos(a), fsin(a)} * r.f(4.5f, 7.0f); stem.push_back({p, q}); p = q; a += r.f(-0.25f, 0.25f); if (i > 0) for (int k = 0; k < 2; k++) { float b = a + (k ? 1 : -1) * r.f(0.6f, 1.2f); Leaf L; L.l = r.f(4.0f, 7.0f); L.w = L.l * r.f(0.34f, 0.46f); L.d = {fcos(b), fsin(b)}; L.c = p + L.d * (L.l * 0.55f); leaf.push_back(L); } } }
  listLeaves();
}
V3 outsideSoft(V3 d) { float e = fasin(clampf(d.z, -1, 1)), a = fatan2(d.x, d.y); float x = clampf((a / PI + .5f) * OW - .5f, 0, OW - 1.01f), y = clampf((e / PI + .5f) * OH - .5f, 0, OH - 1.01f); int i = int(x), j = int(y); x -= i; y -= j; const V3* p = &outT[j * OW + i]; return mix(mix(p[0], p[1], x), mix(p[OW], p[OW + 1], x), y); }
static float edge(float d, float b) { return b <= 0 ? (d > 0 ? 1.f : 0.f) : smooth(-b, b, d); }
float glass(float x, float z, float b) {
  float m = edge(std::min(std::min(x - WX0, WX1 - x), std::min(z - WZ0, WZ1 - z)) - 3.4f, b); if (m <= 0) return 0;
  const float dx = (WX1 - WX0) / PX, dz = (WZ1 - WZ0) / PZ; float u = (x - WX0) / dx, w = (z - WZ0) / dz; float iu = std::round(u), iw = std::round(w);
  float bu = iu == 4 ? 2.4f : 1.15f, bw = iw == 3 ? 1.7f : 1.15f;
  if (iu > 0 && iu < PX) m *= edge(std::fabs(u - iu) * dx - bu, b); if (iw > 0 && iw < PZ) m *= edge(std::fabs(w - iw) * dz - bw, b); return m;
}
// leaves and stems are listed in a grid, so a ray of the sun asks only those near its place
constexpr float LX0 = -160, LX1 = -46, LZ1 = 118, LC = 1.5f; static std::vector<u32> lStart; static std::vector<u16> lItem; static int lw = 0, lh = 0;
static void listLeaves() {
  lw = int((LX1 - LX0) / LC) + 1; lh = int((LZ1 - WZ0) / LC) + 1; std::vector<std::vector<u16>> g(size_t(lw) * lh); auto put = [&](int id, float x0, float x1, float z0, float z1) { for (int j = std::max(0, int(std::floor((z0 - WZ0) / LC))); j <= std::min(lh - 1, int(std::floor((z1 - WZ0) / LC))); j++) for (int i = std::max(0, int(std::floor((x0 - LX0) / LC))); i <= std::min(lw - 1, int(std::floor((x1 - LX0) / LC))); i++) g[size_t(j) * lw + i].push_back(u16(id)); };
  for (size_t k = 0; k < leaf.size(); k++) { const Leaf& L = leaf[k]; float a = L.l * .505f, b = L.w * .555f, ex = std::fabs(L.d.x) * a + std::fabs(L.d.y) * b, ez = std::fabs(L.d.y) * a + std::fabs(L.d.x) * b; put(int(k), L.c.x - ex, L.c.x + ex, L.c.y - ez, L.c.y + ez); }
  for (size_t k = 0; k < stem.size(); k++) { auto& s = stem[k]; put(int(k + leaf.size()), std::min(s[0].x, s[1].x) - .3f, std::max(s[0].x, s[1].x) + .3f, std::min(s[0].y, s[1].y) - .3f, std::max(s[0].y, s[1].y) + .3f); }
  lStart.assign(g.size() + 1, 0); lItem.clear(); for (size_t c = 0; c < g.size(); c++) { lStart[c] = u32(lItem.size()); lItem.insert(lItem.end(), g[c].begin(), g[c].end()); } lStart[g.size()] = u32(lItem.size());
}
float leaves(float x, float z) {
  if (x < LX0 || x > LX1 || z > LZ1) return 1;
  if (z >= WZ0) { size_t c = size_t(std::min(int((z - WZ0) / LC), lh - 1)) * lw + std::min(int((x - LX0) / LC), lw - 1);
    for (u32 k = lStart[c]; k < lStart[c + 1]; k++) { size_t id = lItem[k];
      if (id < leaf.size()) { const Leaf& L = leaf[id]; V2 d{x - L.c.x, z - L.c.y}; float u = std::fabs(dot(d, L.d)) / (L.l * .5f), v = std::fabs(d.x * -L.d.y + d.y * L.d.x) / (L.w * .5f); if (u < 1 && v < 1.1f && v < fpow(1 - u, 0.65f) * 1.1f) return 0; }
      else { auto& s = stem[id - leaf.size()]; V2 e = s[1] - s[0], d = V2{x, z} - s[0]; float t = sat(dot(d, e) / dot(e, e)); if (len(d - e * t) < 0.28f) return 0; } } }
  if (z < WZ0 + 25 && std::fabs(x + 104) < 9.5f + (z - WZ0) * 0.16f) return 0;  // pot
  return 1;
}
V3 outside(V3 d, float blur) { float e = fasin(clampf(d.z, -1, 1)), a = fatan2(d.x, d.y); if (blur > .035f) return look(gardS, a, e); return look(gard, a, e); }
// thin curtain on the right side of the window: folds, lit from behind. Returns how much of the ray it takes
static float curtain(float x, float z, float b, V3& c) {
  float e0 = 24 + 3.5f * fsin(z * .021f) + 4 * smooth(60, -20, z); float k = smooth(e0 - b - .4f, e0 + b + .4f, x) * smooth(WX1 + 26, WX1 + 20, x); if (k <= 0) return 0; float u = x * .52f + .9f * fsin(z * .017f + x * .05f); float f = .5f + .5f * fsin(u) * fexp(-b * .5f); float in = smooth(WX1 + 3, WX1 - 4, x); c = V3(1.42f, 1.28f, 1.05f) * (.50f + .50f * f) * mix(.30f, 1.f, in) * mix(.16f, 1.f, smooth(WZ0 - 5, WZ0 + 6, z)); return k * .90f; }
static V3 walls(V3 p, int face, float blur) {
  float toWin = 1 / (1 + sq((Y1 - p.y) / 170)); V3 c;
  float b = std::max(blur * 120, 1.2f); auto box = [&](float a, float a0, float a1, float q, float q0, float q1) { return smooth(-b, b, std::min(std::min(a - a0, a1 - a), std::min(q - q0, q1 - q))); };
  switch (face) {
    case 5: c = V3(.74f, .70f, .63f) * (0.40f + 0.9f * toWin); c = mix(c, V3(.12f, .10f, .08f), box(p.x, -8, 8, p.y, -120, 40) * 0.55f); break;   // ceiling with a beam
    case 4: { c = V3(.24f, .165f, .11f) * (0.5f + toWin); float s = box(p.x, -60, 150, p.y, -150, -20); c += V3(1.6f, 1.2f, .75f) * s * 0.6f; break; }     // floor, sun patch
    case 1: { c = V3(.60f, .55f, .47f) * (0.40f + 0.80f * toWin); c += V3(1.35f, 1.06f, .70f) * box(p.y, -78, 8, p.z, -75, 34); for (int k = 0; k < 3; k++) { float z = 55 + 34.f * k; c = mix(c, V3(.13f, .085f, .05f), box(p.z, z - 2, z + 2, p.y, -150, 20)); for (int j = 0; j < 9; j++) { float y = -140 + 18.f * j + 5 * rnd1(j, k), w = 3.5f + 3 * rnd1(j, k, 2), h = 9 + 14 * rnd1(j, k, 3); V3 jc = mix(V3(.6f, .52f, .42f), V3(.10f, .16f, .15f), rnd1(j, k, 4)); c = mix(c, jc * (0.5f + 0.6f * toWin), box(p.z, z + 2, z + 2 + h, p.y, y - w, y + w)); } } break; }  // shelf
    case 0: c = V3(.52f, .49f, .45f) * (0.35f + 0.7f * toWin); c = mix(c, V3(.07f, .055f, .045f), box(p.y, -130, -40, p.z, -75, 118)); break;             // door
    case 2: { c = V3(.44f, .40f, .35f); c = mix(c, V3(.045f, .075f, .07f), box(p.x, -150, 140, p.z, -75, 8)); c = mix(c, V3(.05f, .08f, .075f), box(p.x, -140, -20, p.z, 62, 140)); c = mix(c, V3(.42f, .37f, .30f), box(p.x, 20, 110, p.z, 58, 122)); break; } // kitchen behind the viewer
    default: c = V3(.20f, .185f, .165f); c = mix(c, V3(.55f, .50f, .43f), box(p.x, WX0 - 7, WX1 + 7, p.z, WZ0 - 6, WZ0) * .8f); break;                      // window wall
  }
  return c;
}
V3 radiance(const Params& P, V3 o, V3 d, float blur, bool window, V3 cam) {
  if (P.room <= 0 && P.sky <= 0) return V3(0);
  float dim = 1, skyUp = 1;
  if (P.roomPull > 0 || P.roomTwist > 0) {   // the picture of the kitchen winds into the hole; what is outside it is empty
    V3 a = norm(P.hole - cam), x, y; basis(a, x, y); float ca = clampf(dot(d, a), -1, 1), al = facos(ca); V3 q = d - a * ca; float be = fatan2(dot(q, y), dot(q, x));
    float k = 1 / std::max(1 - 0.985f * P.roomPull, 0.015f); float a0 = al * k; be += P.roomTwist * 0.55f / (al + 0.30f); dim = mix(1.f, smooth(2.2f, 1.1f, a0), smooth(0.f, 1.7f, P.roomTwist)); if (dim <= 0) return V3(0); a0 = std::min(a0, 3.1f);
    skyUp = 1 - .56f * P.roomTurn / .92f;
    d = a * fcos(a0) + (x * fcos(be) + y * fsin(be)) * fsin(a0); o = mix(o, V3(0, 0, 10), sat(P.roomPull * 3));
    if (P.roomTurn > 0) { V3 w = norm(V3((WX0 + WX1) * .5f + 22, Y1, 66) - o), ax = cross(a, w); float s = len(ax); if (s > 1e-4f) d = rotAxis(d, ax / s, fatan2(s, dot(a, w)) * P.roomTurn); } }   // the window itself slides into the hole
  o = V3(clampf(o.x, X0 + 1, X1 - 1), clampf(o.y, Y0 + 1, Y1 - 1), clampf(o.z, Z0 + 1, Z1 - 1));
  float tx = d.x > 0 ? (X1 - o.x) / d.x : (d.x < 0 ? (X0 - o.x) / d.x : 1e9f), ty = d.y > 0 ? (Y1 - o.y) / d.y : (d.y < 0 ? (Y0 - o.y) / d.y : 1e9f), tz = d.z > 0 ? (Z1 - o.z) / d.z : (d.z < 0 ? (Z0 - o.z) / d.z : 1e9f);
  float t = std::min(tx, std::min(ty, tz)); V3 p = o + d * t; int f = t == ty ? (d.y > 0 ? 3 : 2) : (t == tz ? (d.z > 0 ? 5 : 4) : (d.x > 0 ? 1 : 0));
  V3 c = walls(p, f, blur) * (P.room * mix(.22f, 1.f, P.under)); if (P.under < 1 && p.z < 0) c *= mix(P.under, 1.f, smooth(-75.f, 0.f, p.z) * .5f);   // under the table it is dark
  if (window && f == 2) c = c * 1.5f + V3(1.25f, 1.02f, .74f) * (P.wall * P.room * P.under * smooth(-50.f, 25.f, p.z) * smooth(160.f, 60.f, p.z) * smooth(-150.f, -70.f, p.x) * smooth(120.f, 30.f, p.x));   // the wall behind the viewer lies in the sun: steel shows it
  if (f == 3 && p.x > WX0 && p.x < WX1 && p.z > WZ0 && p.z < WZ1) {
    float g = glass(p.x, p.z, std::max(0.12f, blur * t)); V3 bar = V3(.50f, .47f, .42f) * P.room;
    if (window) { float lf = blur * t < 1.5f ? leaves(p.x, p.z) : 1 - 0.55f * smooth(38, 5, len(V2{p.x + 104, p.z - 52})); float gl = glass(p.x, p.z, 1.6f + blur * t); bar = V3(.50f, .47f, .42f) * P.room + V3(.75f, .72f, .62f) * (P.sky * gl * gl); c = mix(bar, mix(V3(.10f, .15f, .035f), blur > .06f ? outsideSoft(d) : outside(d, blur), lf) * (P.sky * skyUp), g); } else c = bar * (1 - g);
  }
  if (f == 3 && window) { V3 cc; float k = curtain(p.x, p.z, std::max(.2f, blur * t), cc); if (k > 0) c = mix(c, cc * (P.sky * skyUp), k); }
  return c * dim;
}
V3 sunSample(V2 u) { V2 q = diskMap(u); return norm(sunDir + (sa * q.x + sb * q.y) * sunRadius); }
V3 sunThrough(const Params& P, V3 p, V2 u) {
  if (P.sun <= 0) return V3(0); V3 d = sunSample(u); float t = (Y1 - p.y) / d.y; if (t <= 0) return V3(0); float x = p.x + d.x * t, z = p.z + d.z * t;
  if (x < WX0 || x > WX1 || z < WZ0 || z > WZ1) return V3(0); float g = glass(x, z, 0); if (g > 0) { g *= leaves(x, z); V3 cc; g *= 1 - curtain(x, z, .2f, cc); } return sunCol * (P.sun * g);
}
WinSample windowSample(const Params& P, V3 p, V2 u) {
  V3 q(mix(WX0, WX1, u.x), Y1, mix(WZ0, WZ1, u.y)); V3 v = q - p; float d2 = len2(v), d = std::sqrt(d2); v = v / d; float A = (WX1 - WX0) * (WZ1 - WZ0);
  V3 L(0); if (P.sky > 0) { V3 cc; float k = curtain(q.x, q.z, 1, cc); L = mix(outsideSoft(v) * glass(q.x, q.z, 0.6f), cc, k) * P.sky; } return {v, d, L * (A * std::max(v.y, 0.f) / d2)};
}
}
