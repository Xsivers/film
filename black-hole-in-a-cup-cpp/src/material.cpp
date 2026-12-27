#include "material.h"
#include "tex.h"
#include "room.h"
V3 matAverage(u8 m) { switch (m) { case M_PORC: return {.82f, .80f, .765f}; case M_COFFEE: return {.17f, .12f, .08f}; case M_STEEL: return {.62f, .60f, .57f}; case M_SUGAR: return {.90f, .89f, .87f}; case M_BISCUIT: return {.58f, .33f, .13f}; case M_WOOD: return {.205f, .110f, .053f}; case M_CRUMB: return {.6f, .36f, .15f}; case M_DROP: return {.05f, .02f, .01f}; case M_CREAM: return {.86f, .78f, .66f}; } return {.5f, .5f, .5f}; }

struct Bub { float r, a, s; }; static std::vector<Bub> bubs; static std::vector<std::vector<int>> bubGrid; constexpr int BG = 64;
void initMaterials() {
  Rng R(77); // bubbles gather at the wall, in a few rafts
  auto add = [&](float r, float a, float s) { for (auto& b : bubs) { float d = std::sqrt(sq(b.r * std::cos(b.a) - r * std::cos(a)) + sq(b.r * std::sin(b.a) - r * std::sin(a))); if (d < (b.s + s) * .94f) return; } bubs.push_back({r, a, s}); };
  for (int c = 0; c < 11; c++) { float a0 = R.f(0, TAU), w = R.f(.04f, .22f); int n = 14 + int(R.f() * 26); for (int i = 0; i < n; i++) { float s = .022f + .085f * std::pow(R.f(), 3.2f); float a = a0 + w * (R.f() + R.f() - 1), r = 4.03f - s - .20f * std::pow(R.f(), 1.6f); add(r, a, s); } }
  for (int i = 0; i < 260; i++) { float s = .014f + .030f * R.f() * R.f(); add(4.045f - s - .03f * R.f(), R.f(0, TAU), s); } for (int i = 0; i < 26; i++) add(R.f(1.2f, 3.7f), R.f(0, TAU), R.f(.015f, .045f));
  bubGrid.assign(BG * BG, {}); for (size_t i = 0; i < bubs.size(); i++) { float x = bubs[i].r * std::cos(bubs[i].a), y = bubs[i].r * std::sin(bubs[i].a), s = bubs[i].s; for (int j = int((y - s + 4.3f) / 8.6f * BG); j <= int((y + s + 4.3f) / 8.6f * BG); j++) for (int k = int((x - s + 4.3f) / 8.6f * BG); k <= int((x + s + 4.3f) / 8.6f * BG); k++) bubGrid[std::clamp(j, 0, BG - 1) * BG + std::clamp(k, 0, BG - 1)].push_back(int(i)); }
}

static void bump(Surf& s, V3 g) { V3 n = s.N; g = g - n * dot(g, n); s.N = norm(n - g); if (dot(s.N, s.Ng) < .05f) s.N = norm(s.N + s.Ng * (.06f - dot(s.N, s.Ng))); }

static void porcelain(const Params&, Surf& s, bool fine) {
  s.F0 = .044f; s.rough = .17f; s.sss = .085f; s.thin = .30f; s.alb = V3(.835f, .815f, .780f); V3 q = s.rest;
  if (s.tag == 1) { s.alb = V3(.80f, .77f, .72f); s.rough = .75f; s.F0 = .03f; s.thin = .1f; if (fine) { V3 g = noiseV(q * 14.f) * .16f + noiseV(q * 37.f) * .12f; bump(s, g); } s.Nc = s.N; return; }
  float r = std::sqrt(q.x * q.x + q.y * q.y); bool sauc = s.tag == 2; float band = 0;
  if (sauc) { if (q.z > .5f) { band = smooth(.052f, .040f, std::fabs(r - 7.33f)); band = std::max(band, smooth(.020f, .012f, std::fabs(r - 7.12f))); } }
  else { float zt = q.z - dim::saucerTop; if (r > 4.18f && r < 4.56f && zt > 5) { band = smooth(.050f, .038f, std::fabs(zt - 6.40f)); band = std::max(band, smooth(.018f, .011f, std::fabs(zt - 6.21f))); } }
  if (fine) {
    float m = noise(q * .9f) + .5f * noise(q * 2.7f); s.alb *= 1 + .012f * m;
    V3 g = noiseV(q * 1.7f) * .010f + noiseV(q * 5.f) * .0035f; bump(s, g);        // glaze is never perfectly even
    s.rough = .15f + .05f * noise(q * 1.3f + V3(9, 0, 0));
    u32 id; float c = cellNear(q * 2.1f, .035f, id); if (c < 1 && h01(id) > .93f) s.alb *= 1 - .35f * smooth(.035f, .02f, c);  // iron specks
  }
  if (band > 0) { float w = fine ? smooth(-.62f, -.40f, fbm(q * 5.f, 3) + .15f * noise(q * 1.1f)) : 1; band *= w; if (band > .5f) { s.metal = true; s.tint = V3(1.0f, .72f, .36f) * .92f; s.rough = .24f; s.sss = s.thin = 0; if (fine) bump(s, noiseV(q * 21.f) * .05f); } }
  s.Nc = s.N;
}

// in the air a dark ball; on the saucer a thin lens: the porcelain shines through where it is thin, and the sun gathers on the far side
static void drop(const Params& P, Surf& s) {
  s.alb = V3(.085f, .026f, .008f); s.F0 = .025f; s.rough = .05f; s.sss = .05f; s.thin = .16f; const float u = P.t - g_dropLand; if (u <= 0) return;
  const float sp = 1 - fexp(-u * 16), rr = std::min(1.f, std::sqrt(s.rest.x * s.rest.x + s.rest.y * s.rest.y)), h = DROP_R * mix(1.f, DROP_H, sp) * std::sqrt(1 - rr * rr); V3 T = vexp(V3(10.f, 18.5f, 31.f) * (-2.1f * h)), o = s.P - g_dropAt;
  const float sl = std::sqrt(room::sunDir.x * room::sunDir.x + room::sunDir.y * room::sunDir.y), c = -(o.x * room::sunDir.x + o.y * room::sunDir.y) / (sl * DROP_R * DROP_W); const float gather = .60f + 1.5f * smooth(-.10f, .75f, c) * smooth(1.f, .72f, rr);
  s.alb = mix(s.alb, vmin(V3(.80f, .775f, .73f) * T * gather, V3(.9f)), sp); s.sss = .03f; }

static void coffee(const RenderCtx& C, Surf& s, float tm, bool fine) {
  const Params& P = C.S->p; float t = P.t; s.F0 = .021f; s.rough = .06f; float x = s.P.x, y = s.P.y, r = std::sqrt(x * x + y * y);
  // the map belongs to the middle of the exposure: turn back by what the coffee turns in the rest of it
  float da = -creamOmega(r, t) * (tm - .5f) * SHUTTER, c = fcos(da), sn = fsin(da); float X = x * c - y * sn, Y = x * sn + y * c; float Rw = cupInnerR(P.level);
  float k = std::min(1.f, 4.0f / std::max(Rw, .5f)); X *= k; Y *= k; float q = g_cream.sharp(X, Y), h = g_cream.hazeAt(X, Y); float cr = q * q; cr = std::max(cr, .035f * h * h + .012f * h * sat(h * 2) + .00025f);
  s.alb = creamColor(cr); float e = Rw - r; float thin = fexp(-std::max(e, 0.f) / .10f); s.alb = mix(s.alb, V3(.36f, .125f, .028f), thin * .75f * (1 - sat(cr * 3)));
  s.sss = .07f * sat(cr * 2.5f); s.Nc = s.N;
  if (fine && cr > .02f) { const float e1 = .035f; float gx = g_cream.sharp(X + e1, Y) - g_cream.sharp(X - e1, Y), gy = g_cream.sharp(X, Y + e1) - g_cream.sharp(X, Y - e1); float hx = g_cream.hazeAt(X + .12f, Y) - g_cream.hazeAt(X - .12f, Y), hy = g_cream.hazeAt(X, Y + .12f) - g_cream.hazeAt(X, Y - .12f); V3 g(gx * .55f + hx * .5f, gy * .55f + hy * .5f, 0); g = V3(g.x * c + g.y * sn, -g.x * sn + g.y * c, 0); s.N = norm(s.N - g * sat(cr * 3)); 
    float st = noise(V3(X * 7, Y * 7, 2)) * .5f + noise(V3(X * 19, Y * 19, 5)) * .35f; s.alb *= 1 - .10f * sat(cr * 1.5f) * sat(.3f - st); }
  if (fine && t < 4.7f || (fine && t > 12)) {
    // slow breathing of the surface, an oily film in patches
    V3 w = noiseV(V3(x * .8f, y * .8f, t * .9f)) * .0045f + noiseV(V3(x * 2.6f, y * 2.6f, t * 1.7f)) * .0018f; w.z = 0; s.Nc = norm(s.N + w); float oil = smooth(.05f, .45f, noise(V3(X * .9f, Y * .9f, 7)) + .4f * noise(V3(X * 2.3f, Y * 2.3f, 3))); s.F0 += .010f * oil; s.rough += .05f * oil * (1 - oil) * 4;
    float ba = t < 11.9f ? t * .10f + .5f * sq(std::max(0.f, t - 2.2f)) : (t - 12) * .10f; float cc = fcos(-ba), ss = fsin(-ba), sc = t < 11.9f ? 1 + .30f * smooth(2.4f, 4.6f, t) * (1.2f) : 1; float bx = (x * cc - y * ss) * sc, by = (x * ss + y * cc) * sc;
    int gx = int((bx + 4.3f) / 8.6f * BG), gy = int((by + 4.3f) / 8.6f * BG); if (gx >= 0 && gy >= 0 && gx < BG && gy < BG) for (int i : bubGrid[gy * BG + gx]) { const Bub& b = bubs[i]; float dx = (bx - b.r * fcos(b.a)) / b.s, dy = (by - b.r * fsin(b.a)) / b.s, d2 = dx * dx + dy * dy; if (d2 < 1) { V3 n = norm(V3(dx * cc + dy * ss, -dx * ss + dy * cc, std::sqrt(1 - d2) + .12f)); s.bubble = n; s.bub = 1; float rim = smooth(.55f, 1.f, d2); s.alb = mix(s.alb, s.alb * .6f + V3(.10f, .055f, .025f), .35f + .4f * rim); break; } }
  }
}

static void biscuit(Surf& s, bool fine) {
  V3 q = s.rest; s.F0 = .028f; s.rough = .55f; s.sss = .05f; float ex = std::max(std::fabs(q.x) - 1.55f, 0.f), ey = std::max(std::fabs(q.y) - .95f, 0.f); float ed = smooth(.15f, .72f, std::sqrt(ex * ex + ey * ey)); float top = q.z > 0 ? 1.f : .3f;
  float n = fine ? fbm(q * 1.7f, 4) : 0, n2 = fine ? noise(q * 9.f) : 0; float bake = sat(.18f + .75f * ed + .35f * n + .14f * n2 + .10f * top * smooth(.24f, .32f, q.z)); V3 a(.70f, .445f, .195f), b(.47f, .225f, .070f), c(.235f, .090f, .028f); s.alb = bake < .5f ? mix(a, b, bake * 2) : mix(b, c, bake * 2 - 1);
  if (fine) { bump(s, noiseV(q * 11.f) * .13f + noiseV(q * 31.f) * .15f); u32 id; float d = cellNear(q * 9.f, .35f, id); if (d < 1 && h01(id) > .80f) s.alb *= 1 - .5f * smooth(.30f, .12f, d); if (d < 1 && h01(id) < .06f) s.alb = mix(s.alb, V3(.85f, .72f, .5f), .6f * smooth(.35f, .2f, d)); }
  s.Nc = s.N;
}
static void sugar(Surf& s, bool fine) {
  s.alb = V3(.925f, .915f, .89f); s.F0 = .042f; s.rough = .35f; s.sss = .16f; s.thin = .42f; s.Nc = s.N;
  if (fine) { u32 id; V3 q = s.rest * 13.f; cell(q, id); V3 n = V3(h01(hashu(id)), h01(hashu(id + 1)), h01(hashu(id + 2))) * 2 - V3(1); s.Nc = norm(s.N + n * .75f); if (dot(s.Nc, s.Ng) < .1f) s.Nc = s.N; s.rough = .10f + .12f * h01(hashu(id + 5)); bump(s, n * .16f + noiseV(s.rest * 30.f) * .06f); s.alb *= .97f + .04f * h01(hashu(id + 9)); }
}
static void steel(Surf& s, bool fine) {
  s.metal = true; s.tint = V3(.80f, .775f, .735f); s.rough = .14f; if (!fine) return; V3 q = s.rest;  // x: along the spoon, y: across, z: height
  float l = noise(V3(q.x * 1.6f, q.y * 60, q.z * 60)) * .5f + noise(V3(q.x * 4, q.y * 130, q.z * 130)) * .5f; float sm = noise(V3(q.x * .8f, q.y * 1.2f, 3)); s.rough = .115f + .035f * l + .045f * sm; bump(s, noiseV(V3(q.x * 1.1f, q.y * 2.1f, q.z * 2.1f)) * .012f + noiseV(V3(q.x * 6, q.y * 90, q.z * 90)) * .010f); s.tint *= 1 - .06f * std::max(0.f, sm); s.Nc = s.N;
}

void surface(const RenderCtx& C, const View& V, float tm, bool fine, Surf& s) {
  const FrameScene& S = *C.S; const Params& P = S.p;
  if (V.sph) { const Sphere& q = S.sph[V.h.prim]; s.P = V.P; s.Ng = s.N = s.Nc = s.N0 = norm(V.P - mix(q.c0, q.c1, tm)); s.mat = S.sphMat[V.h.prim]; s.alb = matAverage(s.mat); s.rough = .5f; s.rest = V3(float(V.h.prim), 0, 0) + s.N * .3f; s.Esoft = V3(1.2f); if (s.mat == M_SUGAR || s.mat == M_CREAM) { s.alb = s.mat == M_SUGAR ? V3(.94f, .93f, .90f) : V3(.90f, .82f, .70f); s.thin = .5f; float R = len(V.P - P.hole); if (P.rs > 0) { float h = P.dout > 0 ? sat(1.3f - R / (1.1f * P.dout + .1f)) : 0; s.emit = V3(1.f, .86f, .64f) * (h * h * 5.5f); } s.rough = .3f; } if (s.mat == M_DROP) { s.F0 = .025f; s.rough = .08f; s.alb = V3(.10f, .036f, .012f); } return; }
  u32 k = V.h.prim; const u32* q = &S.idx[3 * k]; float u = V.h.u, v = V.h.v, w = 1 - u - v; auto at = [&](u32 i) { return mix(S.v0[i], S.v1[i], tm); };
  V3 A = at(q[0]), B = at(q[1]), D = at(q[2]); s.P = V.P; s.Ng = norm(cross(B - A, D - A)); s.N = norm(S.n[q[0]] * w + S.n[q[1]] * u + S.n[q[2]] * v); s.rest = S.rest[q[0]] * w + S.rest[q[1]] * u + S.rest[q[2]] * v; s.heat = S.heat[q[0]] * w + S.heat[q[1]] * u + S.heat[q[2]] * v; s.tag = S.tag[q[0]];
  if (dot(s.Ng, V.d) > 0) { s.Ng = -s.Ng; } if (dot(s.N, s.Ng) < 0) s.N = -s.N; s.Nc = s.N0 = s.N;
  if (!S.Esoft.empty()) { s.Esun = S.Esun[q[0]] * w + S.Esun[q[1]] * u + S.Esun[q[2]] * v; s.Esoft = S.Esoft[q[0]] * w + S.Esoft[q[1]] * u + S.Esoft[q[2]] * v; s.Ethru = S.Ethru[q[0]] * w + S.Ethru[q[1]] * u + S.Ethru[q[2]] * v; }
  s.mat = S.mat[k];
  switch (s.mat) {
    case M_PORC: porcelain(P, s, fine); break;
    case M_STEEL: steel(s, fine); break;
    case M_COFFEE: coffee(C, s, tm, fine); break;
    case M_SUGAR: sugar(s, fine); break;
    case M_BISCUIT: biscuit(s, fine); break;
    case M_DROP: drop(P, s); break;
    case M_WOOD: {
      if (s.tag == 1) { V3 q = s.rest; float n = fine ? noise(V3(q.x * 14, q.y * .5f, q.z * 9)) * .5f + noise(V3(q.x * 40, q.y * 1.5f, q.z * 24)) * .3f : 0; s.alb = V3(.36f, .215f, .115f) * (1 + .5f * n); s.rough = .8f; s.F0 = .03f; if (fine) bump(s, V3(noise(V3(q.x * 14, q.y * .5f, q.z * 9)), 0, noise(V3(q.x * 9, q.y * .4f, q.z * 14))) * .35f); s.Nc = s.N; break; }
      WoodS q = woodSample(s.rest.x, s.rest.y, fine); s.alb = q.c; s.rough = q.rough; s.F0 = .040f; if (s.rest.z < -.35f) { s.alb *= .55f; s.rough = .7f; }
      if (fine) { V3 b = s.N, tx = norm(V3(1, 0, 0) - b * b.x), ty = cross(b, tx); s.Nc = norm(b + (tx * q.nx + ty * q.ny) * .55f); s.N = norm(b + (tx * q.nx + ty * q.ny) * 1.25f); if (dot(s.N, s.Ng) < .1f) s.N = b; } break; }
    default: s.alb = V3(.5f); s.rough = .6f; s.F0 = .03f;
  }
  if (s.heat > 0) { V3 g = mix(V3(1.0f, .40f, .09f), V3(1.f, .8f, .5f), s.heat); s.emit = g * (s.heat * 5.f); }
}
