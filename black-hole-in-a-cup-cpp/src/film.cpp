#include "film.h"
static constexpr float D2R = PI / 180;
float g_dropLand = 1e9f; V3 g_dropAt;

// ---------------------------------------------------------------- time line
static float turnRate(float t) {  // speed of the disc, relative
  return keys({{0, 0.f}, {2.6f, 0.1f}, {4.0f, 0.8f}, {5.5f, 1.0f}, {10.2f, 1.0f}, {11.3f, 1.25f}, {11.5f, 1.6f}}, t);
}
static float turnPhase(float t) { static std::vector<float> tab; 
#pragma omp critical(turnphase)
  if (tab.empty()) { std::vector<float> a(1601); float s = 0; for (int i = 0; i <= 1600; i++) { a[i] = s; s += turnRate((i + .5f) * 0.01f) * 0.01f; } tab = a; }
  float x = clampf(t / 0.01f, 0, 1599.f); int i = int(x); return mix(tab[i], tab[i + 1], x - i); }

Params paramsAt(float t) {
  Params P; P.t = t;
  bool after = t >= T_POP - 0.02f;
  // ---- hole ----
  if (!after) {
    P.rs = keys({{2.35f, 0.f}, {2.9f, 0.10f}, {3.5f, 0.24f}, {4.4f, 0.34f}, {5.6f, 0.46f}, {7.4f, 0.56f}, {8.8f, 0.62f}, {10.3f, 0.80f}, {11.05f, 0.82f}, {11.5f, 0.f}}, t);
    if (t > 11.5f || t < 2.35f) P.rs = 0;
    P.hole = V3(0, 0, keys({{2.3f, 5.2f}, {3.4f, 4.75f}, {4.3f, 4.95f}, {5.8f, 10.0f}, {7.4f, 10.9f}, {11.5f, 10.9f}}, t));
    float til = keys({{4.4f, 0}, {6.4f, 12.f}, {7.3f, 12.f}, {8.8f, 3.f}, {10.4f, -4.f}, {11.5f, -2.f}}, t) * D2R, rol = keys({{4.4f, 0}, {6.4f, -13.f}, {7.4f, -14.f}, {9.f, -5.f}, {11.5f, 0.f}}, t) * D2R;
    V3 n = rotAxis(rotAxis(V3(0, 0, 1), V3(0, 1, 0), rol), V3(1, 0, 0), til); P.n = norm(n); P.e1 = norm(V3(1, 0, 0) - P.n * P.n.x); P.e2 = cross(P.n, P.e1);
    P.din = 2.7f * P.rs; P.dout = keys({{2.9f, 0.35f}, {3.6f, 1.0f}, {4.4f, 2.3f}, {5.8f, 4.9f}, {7.4f, 5.6f}, {8.8f, 6.0f}, {10.3f, 8.0f}, {11.05f, 8.2f}, {11.5f, 0.05f}}, t);
    P.dGain = keys({{2.9f, 0}, {3.10f, .8f}, {3.30f, 4.2f}, {3.75f, 1.0f}, {4.4f, 0.85f}, {5.8f, 1.25f}, {7.3f, 1.45f}, {9.f, 1.15f}, {11.05f, 1.05f}, {11.5f, 2.0f}}, t); P.dDens = keys({{2.95f, 0}, {3.25f, .5f}, {3.6f, 0.6f}, {5.0f, 1.f}, {11.5f, 1.f}}, t); P.dPhase = turnPhase(t);
    if (t > 11.5f) P.dGain = P.dDens = 0;
  }
  // ---- light ----
  if (!after) {
    P.sun = keys({{4.8f, 1}, {6.8f, 0.86f}, {8.3f, 0.62f}, {9.7f, 0}}, t); P.sky = keys({{4.8f, 1}, {6.8f, 0.84f}, {8.5f, 0.55f}, {10.1f, 0}}, t); P.room = P.sky;
    P.roomTurn = smooth(7.7f, 9.2f, t) * .92f;
    P.ring = keys({{3.08f, 0}, {3.20f, .25f}, {3.30f, 1.f}, {3.42f, .62f}, {3.70f, .20f}, {4.3f, .07f}, {5.2f, 0}}, t);
    P.roomTwist = keys({{7.2f, 0}, {8.6f, 2.6f}, {10.2f, 7.0f}}, t); P.roomPull = keys({{7.6f, 0}, {8.9f, 0.33f}, {10.1f, 1.f}}, t);
    P.under = smooth(8.0f, 7.25f, t); P.expo = 1; if (t > 10.15f) P.sun = P.sky = P.room = 0;
  } else P.flash = std::exp(-std::max(0.f, t - T_POP) * 22.f);
  // ---- coffee ----
  if (!after) {
    P.funnelA = keys({{2.0f, 0}, {2.8f, 0.5f}, {3.6f, 1.6f}, {4.4f, 1.9f}, {4.9f, 0.6f}, {5.3f, 0}}, t); P.funnelW = keys({{2.0f, 1.7f}, {3.6f, 1.05f}, {4.6f, 1.1f}}, t);
    P.level = keys({{2.4f, dim::level}, {4.4f, dim::level - 0.05f}, {5.2f, 5.2f}, {6.5f, 1.4f}}, t); P.spout = keys({{4.45f, 0}, {5.2f, 0.8f}, {5.9f, 1.f}, {6.5f, 0.6f}}, t); P.coffeeOn = t < 6.5f;
  }
  P.creamT = after ? t - T_POP : t;
  // ---- camera ----
  Cam& c = P.cam; float az, el, di, ro; V3 tg;
  if (!after) {
    az = keys({{0, 11}, {2.2f, 9}, {4.2f, 4}, {5.4f, 6}, {6.7f, 13}, {7.3f, 12}, {8.8f, -14}, {10.4f, -42}, {11.5f, -50}}, t);
    el = keys({{0, 47}, {2.2f, 48}, {4.1f, 51}, {5.3f, 30}, {6.55f, 3.2f}, {7.2f, 3.8f}, {8.6f, 35}, {9.4f, 31}, {10.4f, 9.5f}, {11.5f, 6.5f}}, t);
    di = keys({{0, 38}, {2.2f, 35.5f}, {4.1f, 29}, {5.4f, 38}, {6.6f, 45}, {7.3f, 45}, {8.7f, 58}, {9.4f, 52}, {10.5f, 33}, {11.5f, 31}}, t);
    ro = keys({{0, 0}, {7.1f, 0}, {8.8f, 16}, {10.5f, 33}, {11.5f, 38}}, t);
    tg = V3(keys({{0, .25f}, {4.2f, 0}}, t), keys({{0, -0.55f}, {4.2f, 0}}, t), keys({{0, 4.2f}, {2.2f, 4.7f}, {4.2f, 5.1f}, {5.4f, 7.0f}, {6.6f, 8.6f}, {7.3f, 8.8f}, {8.7f, 9.6f}, {10.4f, 10.9f}}, t));
  } else {
    float u = t - T_POP; az = keys({{0, 9}, {.5f, 9}, {1.75f, 3}, {3.0f, 1.5f}}, u); el = keys({{0, 47}, {.5f, 47}, {1.7f, 54}, {3, 55}}, u); di = keys({{0, 38}, {.5f, 37.5f}, {1.8f, 21.0f}, {3, 18.7f}}, u); ro = 0; P.wall = .25f;
    tg = V3(keys({{0, .25f}, {.5f, .25f}, {1.8f, -.70f}, {3, -1.02f}}, u), keys({{0, -0.6f}, {.5f, -0.6f}, {1.8f, -4.45f}, {3, -4.62f}}, u), keys({{0, 4.1f}, {.5f, 4.1f}, {1.7f, 2.3f}}, u));
  }
  float a = az * D2R, e = el * D2R; V3 back(std::sin(a) * std::cos(e), -std::cos(a) * std::cos(e), std::sin(e));
  V3 hand(noise(t * .5f, 1.f, 5.f), noise(t * .5f, 2.f, 5.f), noise(t * .5f, 3.f, 5.f)); if (after) { float u = t - T_POP; hand += V3(noise(u * 14, 7.f, 1), noise(u * 14, 8.f, 1), noise(u * 14, 9.f, 1)) * (6.f * std::exp(-u * 7)); }
  c.pos = tg + back * di + hand * 0.10f; c.f = norm(tg + hand * 0.05f - c.pos); V3 up(0, 0, 1); c.r = norm(cross(c.f, up)); c.u = cross(c.r, c.f); float r = ro * D2R; V3 rr = c.r * std::cos(r) + c.u * std::sin(r); c.u = cross(rr, c.f); c.r = rr;
  c.tw = 0.169f; c.th = c.tw * 16 / 9; c.ap = 0.42f - .13f * smooth(3.1f, 3.6f, t) * smooth(4.9f, 4.4f, t); c.focus = di; if (after) { float u = t - T_POP; V3 k = mix(tg, V3(-1.35f, -5.70f, 2.0f), smooth(.6f, 1.6f, u)); c.focus = dot(k - c.pos, c.f); c.ap = mix(.42f, .30f, smooth(.6f, 1.8f, u)); }
  return P;
}

// ---------------------------------------------------------------- coffee surface
float coffeeHeight(const Params& P, float r, float phi, float t) {
  float w = P.funnelW; float h = P.level - P.funnelA / std::pow(1 + sq(r / w), 1.2f);
  float swirl = 0.05f * P.funnelA * std::sin(3 * phi + 5.f * std::log(r + .2f) - 9 * t) * smooth(0.1f, 1.2f, r) * smooth(4.2f, 2.5f, r); h += swirl;
  if (P.spout > 0) { float top = P.hole.z - 0.6f; float w0 = 0.32f + 0.25f * P.spout; float k = 1 / (1 + std::pow(r / w0, 2.2f)); h = mix(h, std::max(top, h), k * P.spout); }
  return h;
}

// ---------------------------------------------------------------- the fall
struct Fall { V3 x; float g, heat; };
static Fall fall(const Params& P, V3 x0, float s, float K, float flat, float bulge = 0) {
  // s: 0 at rest, 1 in the hole. Radius shrinks like a free fall, the angle grows with the logarithm of the radius,
  // the height over the disc plane is pressed together: matter settles into the disc.
  if (s <= 0) return {x0, 1, 0};
  s = std::min(s, 0.9999f); float g = std::pow(1 - s * s, 0.6667f); V3 q = x0 - P.hole; float a = dot(q, P.e1), b = dot(q, P.e2), c = dot(q, P.n);
  float w = K * std::log(1 / g), cs = std::cos(w), sn = std::sin(w); c *= std::pow(g, flat); if (bulge > 0) { float r0 = std::sqrt(a * a + b * b) + .4f, f = 1 + bulge * 4 * (1 - g) / r0; a *= f; b *= f; }   // what stands under the hole swings out first: it cannot fall along the axis
  V3 x = P.hole + (P.e1 * (a * cs - b * sn) + P.e2 * (a * sn + b * cs) + P.n * c) * g; float R = len(x - P.hole);
  float heat = sq(smooth(8.f, 1.8f, R)) * smooth(0.02f, 0.4f, s); return {x, g, heat};
}

static V3 rigid(V3 p, V3 c, float a, V3 ax) { return c + rotAxis(p, ax, a); }

struct Adder {
  FrameScene& S; float t0, t1;
  // fn(rest position, time, params, heat&) -> world position
  template <class F> void add(const std::vector<V3>& P, const std::vector<V3>& R, const std::vector<u32>& idx, const std::vector<u8>* tag, const std::vector<u32>& rep, u8 mat, F fn) {
    u32 b = u32(S.v0.size()), n = u32(P.size()); S.rep.resize(b + n); for (u32 i = 0; i < n; i++) S.rep[b + i] = b + rep[i]; S.v0.resize(b + n); S.v1.resize(b + n); S.rest.resize(b + n); S.heat.resize(b + n); S.tag.resize(b + n);
#pragma omp parallel for num_threads(g_threads) schedule(static)
    for (u32 i = 0; i < n; i++) { float h0 = 0, h1 = 0; S.v0[b + i] = fn(P[i], t0, S.p0, h0); S.v1[b + i] = fn(P[i], t1, S.p1, h1); S.rest[b + i] = R[i]; S.heat[b + i] = 0.5f * (h0 + h1); S.tag[b + i] = tag && !tag->empty() ? (*tag)[i] : 0; }
    size_t k = S.idx.size(), m = idx.size(); S.idx.resize(k + m); for (size_t i = 0; i < m; i++) S.idx[k + i] = idx[i] + b; S.mat.resize(S.idx.size() / 3, mat);
  }
};

// how far a body has fallen at time t (0..1), also after the pop, when everything runs back
static float fallS(float t, float start, float dur, float land) {
  if (t < T_POP) return lin(start, start + dur, t);
  float u = lin(T_POP, land, t); return 1 - (1 - (1 - u) * (1 - u));
}
static float bounce(float t, float land, float h, float w, float k) { float u = t - land; return u <= 0 ? 0 : h * std::exp(-k * u) * std::fabs(std::sin(w * u)); }

static float spoonAngle(float t) { // where the handle lies on the rim
  float a = 28 + 46 * (1 - std::exp(-t * 0.9f)) ; if (t > 2.3f) { float x = t - 2.3f; a += x < 1.f ? 113 * x * x : 113 + 226 * (x - 1); } return a * D2R; }

// grains of sugar, drops, chips and splinters: small bodies on the same roads
static void particles(FrameScene& S, float t, float t0, float t1) {
  auto put = [&](V3 a, V3 b, float r, u8 m) { S.sph.push_back({a, b, r}); S.sphMat.push_back(m); };
  const Params &P = S.p;
  if (t > 4.4f && t < 10.6f) for (int i = 0; i < 8600; i++) {
    V3 u = rnd3(i, 1), v = rnd3(i, 2), w = rnd3(i, 3); V3 x0; float st, du, K, r, sp = .85f + .3f * w.y, wide = .25f; u8 m;
    if (i < 1500) { bool B = i & 1; V3 c = B ? V3(-5.75f, -.75f, 1.95f) : V3(-5.05f, -2.70f, 1.9f); V3 f = u * 2 - V3(1); int ax = int(v.z * 2.99f); f[ax] = f[ax] > 0 ? 1 : -1; if (f.z < 0) f.z = -f.z; x0 = c + f * .74f; st = 5.02f + .25f * B + .95f * v.x; du = 1.05f + .5f * v.y; K = 2.4f; r = .012f + .020f * w.z * w.z; m = M_SUGAR; wide = .10f; }   // crystals leave the skin of the cubes
    else if (i < 3000) { float rr = .5f + 3.2f * u.x, a = TAU * u.y; x0 = V3(rr * std::cos(a), rr * std::sin(a), 5.2f); st = 4.5f + 1.5f * v.x; du = .9f + .7f * v.y; K = 2.6f; r = .014f + .045f * v.z * v.z * v.z; m = w.x < .45f ? M_CREAM : M_DROP; }
    else if (i < 4400) { float a = TAU * u.y, rr = 3 + 4.4f * u.x; x0 = V3(rr * std::cos(a), rr * std::sin(a), 1 + 5 * u.z * (rr < 4.4f)); st = 7.0f + .9f * v.x; du = 1.2f + .9f * v.y; K = 2.8f; r = .012f + .05f * v.z * v.z * v.z; m = M_PORC; }
    else { float a = TAU * u.y, rr = 5 + 24 * std::sqrt(u.x); x0 = V3(rr * std::cos(a), rr * std::sin(a), .1f); st = 7.3f + rr * .024f + .7f * v.x; du = 1.4f + .8f * v.y; K = 3.0f; r = .014f + .05f * v.z * v.z * v.z; m = M_WOOD; }
    if (t < st || t > st + du) continue; Fall a = fall(S.p0, x0, lin(st, st + du, t0), K * sp, .5f), b = fall(S.p1, x0, lin(st, st + du, t1), K * sp, .5f); if (len2(a.x - P.hole) < sq(P.rs * 1.3f)) continue; V3 off = (w * 2 - V3(1)) * (wide * (1 - a.g) * a.g * 4); put(a.x + off, b.x + off, r, m);
  }
  // crystals of sugar that ride on the disc
  if (P.dDens > 0 && t > 5.3f && P.rs > 0) for (int i = 0; i < 1100; i++) {
    V3 u = rnd3(i, 11), v = rnd3(i, 12); float born = 5.3f + 3.2f * v.x; float k = smooth(born, born + .4f, t); if (k <= 0) continue; float life = 3.6f + 2.4f * v.y, q = fract((t - born) / life + u.y); float x = mix(1.f, .36f, q); float R = P.dout * x; if (R < P.din * 1.05f) continue; float f0 = TAU * (u.x + 7 * std::floor((t - born) / life + u.y) * .618f);
    auto at = [&](float tt, const Params& Q) { float a = f0 + (tt - born) * 4.2f * std::pow(2.6f / (8.f * .72f * x), 1.35f) * 1.7f, z = (.030f * R + .02f) * std::sin(a * 1.0f + v.z * TAU) * (.6f + v.y); return Q.hole + Q.e1 * (R * std::cos(a)) + Q.e2 * (R * std::sin(a)) + Q.n * z; };
    float s = smooth(0, .06f, q) * smooth(1.f, .9f, q); put(at(t0, S.p0), at(t1, S.p1), (.010f + .016f * v.z * v.z) * (.35f + .65f * s) * std::min(1.4f, P.dout / 5.5f), M_SUGAR); }
}

// the knotted spoon lies on the saucer: found once by turning it until bowl and knot both touch
struct KnotRest { std::vector<V3> c, up; std::vector<float> s; V3 tip; };
static const KnotRest& knotRest(int N) {
  static KnotRest K;
#pragma omp critical(knotrest)
  if (K.c.empty()) {
    const auto& k = g_models.knot; const float sB = 4.45f, X0 = k.front().x; K.c.resize(N); K.up.resize(N); K.s.resize(N);
    for (int i = 0; i < N; i++) { float s = (sB + KNOT_L) * i / (N - 1); V3 q; if (s < sB) { float u = (sB - s) / sB; q = k.front() + V3(-(sB - s), 0, .30f * u * u); } else { float a = std::min((s - sB) / KNOT_L, 1.f) * (k.size() - 1); int j = std::min(int(a), int(k.size()) - 2); q = mix(k[j], k[j + 1], a - j); } K.c[i] = q; K.s[i] = s < sB ? s : sB + (s - sB) * (SPOON_L - sB) / KNOT_L; }
    for (int p = 0; p < 10; p++) { auto y = K.c; for (int i = 1; i + 1 < N; i++) y[i] = (K.c[i - 1] + K.c[i] * 2 + K.c[i + 1]) * .25f; K.c = y; } (void)X0;
    for (int i = 0; i < N; i++) { float u = std::max(0.f, (K.s[i] - (SPOON_L - 1.9f)) / 1.9f); K.c[i].z += .62f * u * u; K.c[i].x -= .10f * u * u; }   // the free end points up a little
    for (auto& q : K.c) q = V3(-q.x, -q.y, q.z);                                   // bowl to the right, knot in the sun
    // the frame is carried along the line without twist; what is missing at the end is spread over the knot
    V3 U(0, 0, 1); std::vector<V3> T(N); for (int i = 0; i < N; i++) T[i] = norm(K.c[std::min(i + 1, N - 1)] - K.c[std::max(i - 1, 0)]); for (int i = 0; i < N; i++) { U = norm(U - T[i] * dot(U, T[i])); K.up[i] = U; }
    V3 w = norm(V3(0, 0, 1) - T[N - 1] * T[N - 1].z); float an = std::atan2(dot(cross(U, w), T[N - 1]), dot(U, w)); int i0 = int(N * sB / (sB + KNOT_L)); for (int i = i0; i < N; i++) K.up[i] = rotAxis(K.up[i], T[i], an * smooth(float(i0), float(N) * .97f, float(i)));
    const V3 org(-1.35f, -5.70f, 0); float best = 1e9f, bt = 0, bz = 0;
    auto low = [&](float tilt, bool bowl) { float m = 1e9f; for (int i = 0; i < N; i++) { bool b = K.s[i] < 3.6f; if (b != bowl) continue; V3 q = org + rotAxis(rotAxis(K.c[i], V3(0, 1, 0), tilt), V3(0, 0, 1), -.10f); float u = K.s[i] / 4.3f, down = b ? .055f + .60f * std::pow(std::max(0.f, 1 - sq((u - .50f) / .52f)), .8f) : .20f; m = std::min(m, q.z - down - saucerH(std::min(std::sqrt(q.x * q.x + q.y * q.y), 7.55f))); } return m; };
    for (int i = -60; i <= 60; i++) { float a = i * .006f, k1 = low(a, false), k2 = low(a, true); if (std::fabs(k1 - k2) < best) { best = std::fabs(k1 - k2); bt = a; bz = -std::min(k1, k2); } }
    for (int i = 0; i < N; i++) { K.c[i] = V3(org.x, org.y, bz) + rotAxis(rotAxis(K.c[i], V3(0, 1, 0), bt), V3(0, 0, 1), -.10f); K.up[i] = rotAxis(rotAxis(K.up[i], V3(0, 1, 0), bt), V3(0, 0, 1), -.10f); } K.tip = K.c[N - 1];
    printf("knot: tilt %.3f, height %.3f, tip %.2f %.2f %.2f, bowl %.2f %.2f %.2f\n", bt, bz, K.tip.x, K.tip.y, K.tip.z, K.c[0].x, K.c[0].y, K.c[0].z);
  }
  return K;
}

void buildFrame(float t, int frame, FrameScene& S, int detail) {
  Timer tm; S.frame = frame; S.t = t; S.p = paramsAt(t); S.p0 = paramsAt(t - SHUTTER / 2); S.p1 = paramsAt(t + SHUTTER / 2);
  for (auto* v : {&S.v0, &S.v1, &S.n, &S.rest}) v->clear(); S.heat.clear(); S.idx.clear(); S.mat.clear(); S.tag.clear(); S.sph.clear(); S.sphMat.clear(); S.rep.clear();
  Adder A{S, t - SHUTTER / 2, t + SHUTTER / 2}; const Models& M = g_models; bool after = t >= T_POP - 0.01f, black = t > 11.5f && !after;
  if (!black) {
    auto R0 = [](V3 x) { return len(x - V3(0, 0, 10.9f)); };
    // a broken piece: first a stone that tumbles, near the hole it is drawn out along the stream
    auto piece = [&](const Mesh& m, u8 mat, float start, float dur, float land, float K, float flat, float tumble, float spread, int seed, auto pre, float bulge = 0) {
      V3 c = m.c, ax = norm(rnd3(seed, 5) * 2 - V3(1)); float rate = tumble * (.5f + rnd1(seed, 6)), rc = R0(c);
      A.add(m.p, m.r, m.idx, &m.tag, m.rep, mat, [&, c, ax, rate, rc, bulge](V3 x, float tt, const Params& P, float& h) {
        const Params& Q = P.t < T_POP ? P : S.p; V3 x0 = pre(x, tt), c0 = pre(c, tt); float s = fallS(tt, start, dur, land); if (s <= 0) return x0; Fall fc = fall(Q, c0, s, K, flat, bulge);
        V3 d = rotAxis(x0 - c0, ax, rate * s * (1.2f - .2f * s)); d = rotAxis(d, Q.n, K * std::log(1 / fc.g)); V3 y = fc.x + d; float w = smooth(.90f, .45f, fc.g); if (w > 0) { Fall fx = fall(Q, x0, fallS(tt, start + (R0(x0) - rc) * spread, dur, land), K, flat, bulge); y = mix(y, fx.x, w); }
        h = tt < T_POP ? sq(smooth(6.5f, 1.6f, len(y - Q.hole))) : 0; return y; }); };
    auto shake = [&](V3 x, float tt) { if (tt > T_POP || tt < 6.2f) return x; float a = .030f * sq(lin(6.2f, 7.3f, tt)); return x + V3(std::sin(tt * 171 + x.y * .4f), std::sin(tt * 193 + 1 + x.x * .4f), std::sin(tt * 211 + 2)) * a; };
    // table
    const float TB = 7.32f, landT = T_POP + .13f; bool whole = t < TB || t > landT + .02f;
    if (whole) for (int i = 0; i < M.planks; i++) A.add(M.plank[i].p, M.plank[i].r, M.plank[i].idx, &M.plank[i].tag, M.plank[i].rep, M_WOOD, [&](V3 x, float, const Params&, float&) { return x; });
    else if (t < 10.7f || after) for (size_t i = 0; i < M.boards.size(); i++) { const Mesh& m = M.boards[i]; int e = int(i); V3 c = m.c; float early = .10f * rnd1(e, 91), roll = (rnd1(e, 93) - .5f) * 2.6f, pitch = (rnd1(e, 94) - .5f) * .9f, lift = rnd1(e, 95);
      A.add(m.p, m.r, m.idx, &m.tag, m.rep, M_WOOD, [&, c, early, roll, pitch, lift](V3 x, float tt, const Params& P, float& h) {
        const Params& Q = P.t < T_POP ? P : S.p; auto start = [&](V3 q) { return TB + (R0(q) - 10.9f) * .0205f - early; }; const float dur = 1.55f; V3 ax(c.x + (x.x - c.x) * .0f, x.y, c.z); float sc = fallS(tt, start(ax), dur, landT); if (sc <= 0) return x;
        float w = smooth(0.f, .55f, sc); V3 d = x - ax; d = rotAxis(d, V3(0, 1, 0), roll * w); d.z += (x.y - c.y) * .10f * pitch * w; d = d * (1 - .34f * w); V3 y = ax + d + V3(0, 0, 2.6f * (lift - .35f) * w); Fall f = fall(Q, y, sc, 2.75f, .50f); h = tt < T_POP ? sq(smooth(7.f, 1.6f, len(f.x - Q.hole))) * .8f * smooth(10.35f, 9.9f, tt) : 0; return f.x; }); }
    // saucer, cup
    auto wob = [&](V3 x, float tt) { if (tt < T_POP) return x; float u = tt - (T_POP + 0.30f); if (u < 0) return x; float a = 0.045f * std::exp(-u * 2.6f), ph = 26 * u + 14 * u * u; V3 ax(std::cos(ph), std::sin(ph), 0); V3 y = rotAxis(x, ax, a); y.z += std::fabs(a) * 3.8f; return y; };
    const float CB = 6.98f, landS = T_POP + .24f, landC = T_POP + .27f;
    auto preS = [&](V3 x, float tt) { V3 y = shake(wob(x, tt), tt); y.z += bounce(tt, landS, .5f, 30, 14); return y; }; auto preC = [&](V3 x, float tt) { V3 y = shake(wob(x, tt), tt); y.z += bounce(tt, landS, .5f, 30, 14) + bounce(tt, landC, .35f, 28, 14); return y; };
    if (t < CB + .2f || t > landS + .02f) A.add(M.saucer.p, M.saucer.r, M.saucer.idx, &M.saucer.tag, M.saucer.rep, M_PORC, [&](V3 x, float tt, const Params&, float&) { return preS(x, tt); });
    else if (t < 9.6f || after) for (size_t i = 0; i < M.saucerShards.size(); i++) { const Mesh& m = M.saucerShards[i]; piece(m, M_PORC, CB + .22f + (R0(m.c) - 9.5f) * .055f + .38f * rnd1(int(i), 81), 1.45f, landS, 2.9f, .55f, 2.6f, .07f, int(i) + 100, preS, 1.6f + 1.6f * rnd1(int(i), 83)); }
    if (t < CB - .06f || t > landC + .02f) A.add(M.cup.p, M.cup.r, M.cup.idx, &M.cup.tag, M.cup.rep, M_PORC, [&](V3 x, float tt, const Params&, float&) { return preC(x, tt); });
    else if (t < 9.4f || after) for (size_t i = 0; i < M.cupShards.size(); i++) { const Mesh& m = M.cupShards[i]; V3 od = norm(V3(m.c.x, m.c.y, .3f)); float op = .035f * smooth(CB - .06f, CB + .2f, t) * (t < T_POP); piece(m, M_PORC, CB + (R0(m.c) - 4.4f) * .100f + .24f * rnd1(int(i), 71), 1.40f, landC, 2.9f, .55f, 3.0f, .07f, int(i) + 200, [&, od, op](V3 x, float tt) { return preC(x, tt) + od * op; }, 3.0f + 2.6f * rnd1(int(i), 73)); }
    // sugar and biscuit
    auto put = [&](const Mesh& m, V3 c, float a, float tilt, V3 tax, u8 mat, float start, float dur, float land, float K, float spread) {
      A.add(m.p, m.r, m.idx, &m.tag, m.rep, mat, [=, &S](V3 x, float tt, const Params& P, float& h) {
        V3 w = c + rotAxis(rotAxis(x, V3(0, 0, 1), a), tax, tilt); V3 c1 = c;
        if (tt < T_POP) { float sl = smooth(start - 0.55f, start + 0.1f, tt); V3 in = norm(V3(-c.x, -c.y, 0)); V3 d = in * (0.55f * sl) + V3(0, 0, 0.02f * sl * std::sin(tt * 90)); w += d; c1 += d; }
        if (tt < T_POP) { V3 ra = norm(P.hole + P.e1 * 2.f - c1); float u = dot(w - c1, ra); V3 b = c1 + ra * u, v = w - b; float s = lin(start - u * spread, start - u * spread + dur, tt); if (s <= 0) return w; float th = mix(1.f, .13f, smooth(.02f, .60f, s)); Fall f = fall(P, b, s, K, .8f); h = std::max(f.heat * .8f, .42f * smooth(.10f, .55f, s)); return f.x + rotAxis(v, P.n, K * std::log(1 / f.g)) * th; }
        float s = fallS(tt, start, dur, land); Fall f = fall(P, w, s, K, 0.8f); h = 0; f.x.z += bounce(tt, land, .7f, 22, 9); return f.x; });
    };
    if (t < 7.4f || after) { put(M.sugarA, V3(-5.05f, -2.70f, saucerH(5.73f) + .80f), 0.30f, -0.20f, norm(V3(-0.53f, 1, 0)), M_SUGAR, 5.05f, 1.35f, T_POP + .34f, 2.9f, .34f); put(M.sugarB, V3(-5.75f, -.75f, saucerH(5.8f) + .83f), -0.35f, -0.20f, norm(V3(-0.13f, 1, 0)), M_SUGAR, 5.30f, 1.35f, T_POP + .37f, 2.9f, .34f); }
    { V3 c(5.35f, -2.85f, saucerH(6.2f) + .36f), tax = norm(V3(.3f, -1, 0)); const float landB = T_POP + .36f; auto pre = [&](V3 x, float tt) { V3 y = c + rotAxis(rotAxis(x, V3(0, 0, 1), .95f), tax, .21f); y = shake(y, tt); y.z += bounce(tt, landB, .7f, 22, 9); return y; };
      if (t < 7.05f || t > landB + .02f) A.add(M.biscuit.p, M.biscuit.r, M.biscuit.idx, &M.biscuit.tag, M.biscuit.rep, M_BISCUIT, [&](V3 x, float tt, const Params&, float&) { return pre(x, tt); });
      else if (t < 9.2f || after) for (size_t i = 0; i < M.biscuitShards.size(); i++) { const Mesh& m = M.biscuitShards[i]; Mesh w = m; V3 cw = pre(m.c, t); (void)cw; piece(m, M_BISCUIT, 7.08f + .35f * rnd1(int(i), 61), 1.4f, landB, 2.9f, .55f, 3.2f, .06f, int(i) + 300, pre, 2.4f); } }
    // coffee
    if (S.p.coffeeOn) {
      const int NR = detail ? 150 : 60, NP = detail ? 256 : 96; static std::vector<V3> p; static std::vector<u32> ix, rp; p.clear(); ix.clear(); rp.clear();
      for (int i = 0; i <= NR; i++) for (int j = 0; j < NP; j++) { float u = float(i) / NR; p.push_back({u * u * (1.5f - 0.5f * u), TAU * j / NP, 0}); rp.push_back((i / 4 * 4) * NP + (j / 4 * 4)); }
      for (int i = 0; i < NR; i++) for (int j = 0; j < NP; j++) { u32 a = i * NP + j, b = i * NP + (j + 1) % NP, c = a + NP, d = b + NP; u32 q[6] = {a, c, d, a, d, b}; ix.insert(ix.end(), q, q + 6); }
      A.add(p, p, ix, nullptr, rp, M_COFFEE, [&](V3 q, float tt, const Params& P, float& h) { float Rw = cupInnerR(P.level) + 0.02f; float r = q.x * Rw; float z = coffeeHeight(P, r, q.y, tt); float e = Rw - r; z += 0.10f * std::exp(-e / 0.07f);
        if (after) { float u = tt - (T_POP + .33f); if (u < 0) z -= 6 * smooth(0, -.25f, u); else z += 0.16f * std::exp(-u * 2.2f) * std::cos(1.84f * r / Rw * 1.0f) * std::sin(u * 21) * std::cos(q.y - 1) * (r / Rw) + 0.10f * std::exp(-u * 3) * std::cos(r * 5 - u * 30); }
        h = 0; return V3(r * std::cos(q.y), r * std::sin(q.y), z); });
    }
    // spoon
    if (t < 7.8f || after) {
      SpoonLine l0, l1; const int N = 300; 
      auto line = [&](float tt, const Params& P, SpoonLine& l) {
        l.c.resize(N); l.up.resize(N); l.s.resize(N); l.thin.assign(N, 1);
        if (tt < T_POP) {
          float a = spoonAngle(std::min(tt, 4.75f)); V3 d(std::cos(a), std::sin(a), 0); float wd = smooth(2.2f, 3.3f, std::min(tt, 4.75f)), a2 = a + 1.05f * wd; V3 b = V3(std::cos(a2), std::sin(a2), 0) * -(2.0f + .9f * wd) + V3(0, 0, 1.35f + 1.15f * wd), c = d * 4.28f + V3(0, 0, 7.28f); /* the vortex drags the bowl ahead and up the wall: the spoon lies along a chord */ V3 ax = norm(c - b), up = norm(cross(cross(ax, V3(0, 0, 1)), ax));
          for (int i = 0; i < N; i++) { float s = SPOON_L * i / (N - 1); V3 x = b + ax * s; float fs = fallS(tt, 4.75f + 1.55f * s / SPOON_L, 1.35f, 0); Fall f = fall(P, x, fs, 2.3f, 0.7f); l.c[i] = f.x; l.up[i] = up; l.s[i] = s; l.thin[i] = std::max(0.25f, std::pow(f.g, 0.5f)); }
        } else {
          // on the saucer, the handle tied
          const KnotRest& K = knotRest(N); const float land = T_POP + .40f; l.c = K.c; l.s = K.s; l.up = K.up;
          float u = tt - land; V3 off(0, 0, bounce(tt, land, .5f, 24, 9)); float s = fallS(tt, 0, 1, land);
          for (int i = 0; i < N; i++) { V3 x = l.c[i] + off; if (u < 0) { Params Q = P; Q.hole = V3(0, 0, 10.9f); Q.n = V3(0, 0, 1); Q.e1 = V3(1, 0, 0); Q.e2 = V3(0, 1, 0); x = fall(Q, x, s, 2, .7f).x; } l.c[i] = x; }
        }
      };
      line(A.t0, S.p0, l0); line(A.t1, S.p1, l1); std::vector<V3> p0, p1, r; std::vector<u32> ix; sweepSpoon(l0, p0, r, &ix, 0); sweepSpoon(l1, p1, r, nullptr, 0);
      u32 b = u32(S.v0.size()); S.v0.insert(S.v0.end(), p0.begin(), p0.end()); S.v1.insert(S.v1.end(), p1.begin(), p1.end()); S.rest.insert(S.rest.end(), r.begin(), r.end()); S.heat.resize(S.v0.size(), 0.f); S.tag.resize(S.v0.size(), 0); { S.rep.resize(S.v0.size()); int Mx = int(p0.size()) / N; for (int i = 0; i < N; i++) for (int j = 0; j < Mx; j++) S.rep[b + i * Mx + j] = b + (i / 5 * 5) * Mx + j / 4 * 4; }
      if (!after) for (size_t i = 0; i < p0.size(); i++) S.heat[b + i] = sq(smooth(6.f, 1.5f, len(p0[i] - S.p.hole))) * (t > 4.9f);
      for (u32 i : ix) S.idx.push_back(i + b); S.mat.resize(S.idx.size() / 3, M_STEEL);
    }
  }
  // one drop hangs from the end of the handle, falls and lies on the saucer
  if (after && detail && t > 12.95f) {
    static std::vector<V3> p; static std::vector<u32> ix, rp; const int NU = 32, NV = 20; if (p.empty()) { for (int j = 0; j <= NV; j++) for (int i = 0; i < NU; i++) { float th = PI * j / NV, ph = TAU * i / NU; p.push_back(V3(std::sin(th) * std::cos(ph), std::sin(th) * std::sin(ph), std::cos(th))); rp.push_back(j * NU + i / 4 * 4); } for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) { u32 a = j * NU + i, b = j * NU + (i + 1) % NU, c = a + NU, d = b + NU; u32 q[6] = {a, c, d, a, d, b}; ix.insert(ix.end(), q, q + 6); } }
    const KnotRest& K = knotRest(300); V3 tip = K.tip + V3(.06f, -.20f, -.13f); const float rt = std::sqrt(tip.x * tip.x + tip.y * tip.y), zs = saucerH(rt), tf = std::sqrt(2 * std::max(tip.z - zs - .25f, .1f) / 981.f * 3.2f), land = T_DROP + tf; g_dropLand = land; g_dropAt = V3(tip.x, tip.y, zs);   // a little slower than real, to be seen
    const V3 er(tip.x / rt, tip.y / rt, 0), sn = norm(V3(0, 0, 1) - er * ((saucerH(rt + .1f) - saucerH(rt - .1f)) / .2f)), s1 = norm(er - sn * dot(er, sn)), s2 = cross(sn, s1);   // the saucer is steep here: the drop lies along it
    A.add(p, p, ix, nullptr, rp, M_DROP, [&](V3 x, float tt, const Params&, float& h) { h = 0; float grow = smooth(12.95f, T_DROP, tt); float r = DROP_R * std::pow(grow, .6f);
      if (tt < T_DROP) { float st = 1 + .55f * grow * grow; V3 q = x * r; q.z = q.z * st; if (x.z > 0) { float k = 1 - .55f * x.z * grow; q.x *= k; q.y *= k; } return tip + q + V3(0, 0, -r * st * .82f); }
      if (tt < land) { float u = (tt - T_DROP) / tf; V3 q = x * r; if (x.z > 0) { float k = 1 - .4f * x.z * (1 - u); q.x *= k; q.y *= k; q.z *= 1 + .5f * (1 - u); } return V3(tip.x, tip.y, mix(tip.z - r * 1.27f, zs + r, u * u)) + q; }
      float u = tt - land, sp = 1 - std::exp(-u * 16), wv = std::exp(-u * 7) * std::cos(u * 46); float R = r * mix(1.f, DROP_W, sp), H = std::max(.02f, r * (mix(1.f, DROP_H, sp) + .30f * wv)); float rr = std::sqrt(x.x * x.x + x.y * x.y), an = std::atan2(x.y, x.x); R *= 1 + sp * (.035f * std::sin(3 * an + 1.f) + .03f * std::cos(2 * an) + (x.x < 0 ? .10f * x.x * x.x : 0));   // not a perfect circle, a little longer downhill
      return g_dropAt + s1 * (x.x * R) + s2 * (x.y * R) + sn * std::max(-.012f, x.z * H * (1 + .25f * wv * std::cos(rr * 9 - u * 40))); });
  }
  if (!black) particles(S, t, A.t0, A.t1);
  // drop what is already behind the horizon
  if (S.p.rs > 0) { size_t w = 0; float R2 = sq(S.p.rs * 1.02f), R3 = t > 7.6f ? sq((.46f + 2.2f * smooth(9.45f, 10.30f, t)) * S.p.dout) : R2; for (size_t k = 0; k < S.mat.size(); k++) { bool in = true; float lim = S.mat[k] == M_STEEL || S.mat[k] == M_COFFEE ? R2 : R3; for (int c = 0; c < 3; c++) in &= len2(S.v0[S.idx[3 * k + c]] - S.p.hole) < lim; if (!in) { for (int c = 0; c < 3; c++) S.idx[3 * w + c] = S.idx[3 * k + c]; S.mat[w++] = S.mat[k]; } } S.mat.resize(w); S.idx.resize(3 * w); }
  // smooth normals of the bent bodies
  S.n.assign(S.v0.size(), V3());
  for (size_t k = 0; k < S.mat.size(); k++) { u32 a = S.idx[3 * k], b = S.idx[3 * k + 1], c = S.idx[3 * k + 2]; V3 A = S.v0[a] + S.v1[a], g = cross(S.v0[b] + S.v1[b] - A, S.v0[c] + S.v1[c] - A); S.n[a] += g; S.n[b] += g; S.n[c] += g; }
#pragma omp parallel for num_threads(g_threads)
  for (size_t i = 0; i < S.n.size(); i++) S.n[i] = norm(S.n[i]);
  S.tGeo = tm.s(); Timer t2; S.bvh.buildTris(S.v0.data(), S.v1.data(), S.idx.data(), u32(S.mat.size()), true); S.sbvh.buildSpheres(S.sph.data(), u32(S.sph.size())); S.tBvh = t2.s(); S.tris = S.mat.size();
}
void FrameScene::release() { auto kill = [](auto& v) { std::remove_reference_t<decltype(v)>().swap(v); }; kill(v0); kill(v1); kill(n); kill(rest); kill(heat); kill(idx); kill(mat); kill(tag); kill(rep); kill(Esun); kill(Esoft); kill(Ethru); bvh = BVH(); sbvh = BVH(); }
