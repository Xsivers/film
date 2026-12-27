#include "disc.h"
#include <sys/stat.h>
#include <direct.h>
float discOmega(const Params&, float r) { return 4.2f * std::pow(2.6f / std::max(r, 0.4f), 1.35f); }

// ---------------------------------------------------------------- flow in the disc
namespace dsim {
constexpr int DISC_V = 3;
static std::string file(const std::string& d, int f) { char b[40]; snprintf(b, 40, "/disc%d/d%04d.bin", DISC_V, f); return d + b; }
static inline void cw(float t, float* w) { float t2 = t * t, t3 = t2 * t; w[0] = -.5f * t + t2 - .5f * t3; w[1] = 1 - 2.5f * t2 + 1.5f * t3; w[2] = .5f * t + 2 * t2 - 1.5f * t3; w[3] = -.5f * t2 + .5f * t3; }
void prepare(const std::string& dir) {
  struct _stat64 st; if (_stat64(file(dir, F1).c_str(), &st) == 0) return; _mkdir((dir + "/disc" + std::to_string(DISC_V)).c_str()); Timer tm;
  const float dy = (Y1 - Y0) / NR, dp = TAU / NP; size_t N = size_t(NP) * NR; std::vector<float> c(N), d(N), c2(N), d2(N); const int G = 8, gp = NP / G, gr = NR / G + 2; std::vector<V2> vel(size_t(gp) * gr);
  auto seedPat = [&](float ph, float y, float t, float& C, float& D) { float cs = std::cos(ph), sn = std::sin(ph); float a = fbm(V3(cs * 1.35f, sn * 1.35f, y * 3.0f + t * .95f), 2, .42f), b = fbm(V3(cs * 1.9f + 9, sn * 1.9f, y * 3.6f + t * 1.25f), 3, .5f); C = smooth(.10f, .24f, a); D = smooth(-.24f, .14f, b + .25f * a); };
  for (int i = 0; i < NR; i++) for (int j = 0; j < NP; j++) seedPat(dp * (j + .5f) + 2.f * (Y0 + dy * i), Y0 + dy * i, 0, c[size_t(i) * NP + j], d[size_t(i) * NP + j]);
  const int SUB = 3; const float dt = 1.f / (30 * SUB); const int PRE = 60; Rng R(3); struct Blob { float t, ph, y, s; bool cream; }; std::vector<Blob> bl; for (int i = 0; i < 130; i++) bl.push_back({R.f(-2.f, 10.5f), R.f(0, TAU), R.f(-1.0f, -.03f), R.f(.016f, .050f), R.f() < .60f});
  for (int fr = F0 - PRE; fr <= F1; fr++) {
    if (fr >= F0) { std::vector<u8> o(2 * N); for (size_t i = 0; i < N; i++) { o[i] = u8(clampf(c[i] * 255 + .5f, 0, 255)); o[N + i] = u8(clampf(d[i] * 255 + .5f, 0, 255)); } std::string f = file(dir, fr), t = f + ".p"; if (FILE* p = fopen(t.c_str(), "wb")) { fwrite(o.data(), 1, o.size(), p); fclose(p); remove(f.c_str()); rename(t.c_str(), f.c_str()); } }
    for (int s = 0; s < SUB; s++) {
      float t = fr / 30.f + s * dt; Params P = paramsAt(std::max(t, 2.95f)); float dout = std::max(P.dout, .3f); if (t > 11.05f) dout = 8.f; float rate = std::min(1.f, .55f + .45f * smooth(3.0f, 5.5f, t)); auto Om = [&](float y) { return std::min(16.f, 4.2f * std::pow(2.6f / std::max(dout * std::exp(y), .4f), 1.35f)) * rate; };
      const float T0 = 1.1f;
#pragma omp parallel for num_threads(g_threads) schedule(dynamic, 4)
      for (int i = 0; i < gr; i++) for (int j = 0; j < gp; j++) { float y = Y0 + dy * (i * G), ph = dp * (j * G), om = Om(y); float u = 0, v = 0, ws = 0;
        for (int k = 0; k < 2; k++) { float x = t / T0 + .5f * k, cy = std::floor(x), a = x - cy, w = std::sin(PI * a); w *= w; float q = ph - om * (a - .5f) * T0; float o = cy * 3.7f + k * 11.3f; auto psi = [&](float P1, float Yy) { float cs = std::cos(P1), sn = std::sin(P1); return .110f * noise(V3(cs * 1.9f, sn * 1.9f, Yy * 2.4f + o)) + .022f * noise(V3(cs * 4.6f + 3, sn * 4.6f, Yy * 6.8f + o)) + .0030f * noise(V3(cs * 10.f + 3, sn * 10.f, Yy * 18.f + o)); }; const float e = .012f; float p0 = psi(q, y - e), p1 = psi(q, y + e), p2 = psi(q - e, y), p3 = psi(q + e, y); u += w * (p1 - p0) / (2 * e); v -= w * (p3 - p2) / (2 * e); ws += w; }
        float am = (.75f + .20f * om) / ws; vel[size_t(i) * gp + j] = {u * am, v * am}; }
#pragma omp parallel for num_threads(g_threads) schedule(dynamic, 8)
      for (int i = 0; i < NR; i++) {
        float y = Y0 + dy * (i + .5f), sr = std::exp(y), om = Om(y), inflow = -(.20f + .16f * std::pow(.35f / sr, 1.5f)) * rate; float edge = smooth(-.06f, .06f, y);
        for (int j = 0; j < NP; j++) {
          float ph = dp * (j + .5f); float gi = (i + .5f) / G, gj = (j + .5f) / G; int a = int(gi), b = int(gj); gi -= a; gj -= b; int b1 = (b + 1) % gp; V2 e = (vel[size_t(a) * gp + b] * (1 - gj) + vel[size_t(a) * gp + b1] * gj) * (1 - gi) + (vel[size_t(a + 1) * gp + b] * (1 - gj) + vel[size_t(a + 1) * gp + b1] * gj) * gi;
          float yb = y - (inflow + e.y) * dt, om2 = Om((y + yb) * .5f); float pb = ph - (om2 + e.x) * dt; (void)om; float X = pb / dp - .5f, Yy = clampf((yb - Y0) / dy - .5f, 1, NR - 2.5f); int x0 = int(std::floor(X)), y0 = int(Yy); float wx[4], wy[4]; cw(X - x0, wx); cw(Yy - y0, wy); float C = 0, D = 0;
          for (int m = 0; m < 4; m++) { size_t row = size_t(std::clamp(y0 - 1 + m, 0, NR - 1)) * NP; float cc = 0, dd = 0; for (int n = 0; n < 4; n++) { int xi = (x0 - 1 + n) & (NP - 1); cc += wx[n] * c[row + xi]; dd += wx[n] * d[row + xi]; } C += wy[m] * cc; D += wy[m] * dd; }
          C = sat(C); D = sat(D); C += dt * 3.6f * C * (1 - C) * (C - .44f) * 4; D += dt * 2.6f * D * (1 - D) * (D - .42f) * 4;   // cream and coffee do not mix fully: borders stay sharp
          if (edge > 0) { float cs, ds; seedPat(ph - .9f * t, y, t, cs, ds); float k = 1 - std::exp(-dt * 7 * edge); C = mix(C, cs, k); D = mix(D, ds, k); }
          c2[size_t(i) * NP + j] = sat(C); d2[size_t(i) * NP + j] = sat(D); }
        for (int q = 1; q <= 4; q *= 2) { float* C = &c2[size_t(i) * NP]; float* D = &d2[size_t(i) * NP]; float l1[8], l2[8]; for (int k = 0; k < q; k++) { l1[k] = C[NP - q + k]; l2[k] = D[NP - q + k]; } std::vector<float> a(C, C + NP), b(D, D + NP); for (int j = 0; j < NP; j++) { int m = j - q < 0 ? j - q + NP : j - q, n = (j + q) & (NP - 1); C[j] = a[j] * .84f + (a[m] + a[n]) * .08f; D[j] = b[j] * .84f + (b[m] + b[n]) * .08f; } (void)l1; (void)l2; } }   // mixing along the orbit only: flakes become threads
      c.swap(c2); d.swap(d2);
      for (auto& b : bl) if (t >= b.t && t < b.t + .09f) { int i0 = int((b.y - 2 * b.s - Y0) / dy), i1 = int((b.y + 2 * b.s - Y0) / dy); float pc = b.ph + Om(b.y) * (t - b.t); int j0 = int((pc - 2.4f * b.s) / dp), j1 = int((pc + 2.4f * b.s) / dp); for (int i = std::max(i0, 0); i <= std::min(i1, NR - 1); i++) for (int j = j0; j <= j1; j++) { float q = sq((Y0 + dy * (i + .5f) - b.y) / b.s) + sq((dp * (j + .5f) - pc) / (1.2f * b.s)); q += .35f * noise(V3(j * .02f, i * .02f, b.ph)); float k = smooth(1.f, .35f, q); size_t id = size_t(i) * NP + (j & (NP - 1)); c[id] = mix(c[id], b.cream ? 1.f : 0.f, k); d[id] = mix(d[id], b.cream ? 1.f : .15f, k * .8f); } }
    }
  }
  printf("disc flow computed in %.1f s\n", tm.s());
}
bool load(const std::string& dir, int f, std::vector<u8>& c, std::vector<u8>& d) { f = std::clamp(f, F0, F1); size_t N = size_t(NP) * NR; c.resize(N); d.resize(N); FILE* p = fopen(file(dir, f).c_str(), "rb"); if (!p) return false; bool ok = fread(c.data(), 1, N, p) == N && fread(d.data(), 1, N, p) == N; fclose(p); return ok; }
}

// ---------------------------------------------------------------- picture of the disc
void Disc::build(const Params& P, int frame, const std::string& dir) {
  using namespace dsim; on = P.rs > 0 && P.dDens > 0 && P.dout > P.din * 1.02f; if (!on) return; prepare(dir); int f = std::clamp(frame, F0, F1); if (f != loaded) { if (!load(dir, f, rawC, rawD)) { on = false; return; } loaded = f; }
  r0 = std::max(P.rs * 1.2f, P.dout * fexp(Y0) * 1.001f); r1 = P.dout * fexp(Y1) * .999f; gain = P.dGain; const float dp = TAU / NP; size_t N = size_t(NP) * NR; tex.resize(N);
#pragma omp parallel num_threads(g_threads)
  {
    std::vector<float> a(NP), b(NP);
#pragma omp for schedule(dynamic, 8)
    for (int i = 0; i < NR; i++) {  // what turns fast is smeared along its road during the exposure
      float r = P.dout * fexp(Y0 + (Y1 - Y0) * (i + .5f) / NR); int w = std::clamp(int(discOmega(P, r) * SHUTTER / dp * .5f), 0, 90); const u8 *pc = &rawC[size_t(i) * NP], *pd = &rawD[size_t(i) * NP]; float sc = 0, sd = 0; for (int k = -w; k <= w; k++) { sc += pc[k & (NP - 1)]; sd += pd[k & (NP - 1)]; } float n = 1 / (255.f * (2 * w + 1));
      for (int j = 0; j < NP; j++) { DiscS& t = tex[size_t(i) * NP + j]; t.cream = sc * n; t.dens = sd * n; t.rel = 0; sc += pc[(j + w + 1) & (NP - 1)] - pc[(j - w) & (NP - 1)]; sd += pd[(j + w + 1) & (NP - 1)] - pd[(j - w) & (NP - 1)]; } }
#pragma omp for schedule(static)
    for (int i = 0; i < NR; i++) for (int j = 0; j < NP; j++) { int i0 = std::max(i - 3, 0), i1 = std::min(i + 3, NR - 1); const DiscS &p = tex[size_t(i0) * NP + j], &q = tex[size_t(i1) * NP + j]; tex[size_t(i) * NP + j].rel = (q.dens + .8f * q.cream) - (p.dens + .8f * p.cream); } // side turned to the hot centre
  }
  rad.resize(1024); for (int i = 0; i < 1024; i++) { float r = P.dout * fexp(Y0 + (Y1 - Y0) * i / 1023), q = P.din / r; Rad& t = rad[i]; t.in = smooth(P.din * .74f, P.din * 1.18f, r); t.x = r / P.dout; t.g = gain * (2.05f * fpow(q, 1.9f) + .34f * q); t.hot = smooth(.35f, 1.05f, q); t.om = 0; t.cof = mix(V3(.70f, .175f, .020f), V3(1.f, .52f, .17f), t.hot); t.cre = mix(V3(1.f, .70f, .42f), V3(1.f, .90f, .74f), t.hot); }
  cdf.assign(65, 0.f); ring.assign(64, V3()); V3 m; float ws = 0;
  for (int k = 0; k < 64; k++) { float r = r0 + (r1 - r0) * (k + .5f) / 64; V3 lc; for (int j = 0; j < 48; j++) { DiscS s = at(P, r, TAU * j / 48); lc += color(P, r, s) * (1 - fexp(-tau(P, r, s) * 1.5f)); } lc = lc / 48.f; ring[k] = lc; cdf[k + 1] = cdf[k] + lum(lc) * r; m += lc * r; ws += r; }
  meanL = m / ws;
}
DiscS Disc::at(const Params& P, float r, float phi) const {
  using namespace dsim; float a = (flog(std::max(r, 1e-3f) / P.dout) - Y0) / (Y1 - Y0) * NR - .5f, b = phi / TAU; b = (b - std::floor(b)) * NP - .5f; a = clampf(a, 0, NR - 1.001f); int i = int(a), j = int(std::floor(b)); a -= i; b -= j; int j0 = j & (NP - 1), j1 = (j + 1) & (NP - 1); const DiscS *p = &tex[size_t(i) * NP], *q = p + NP; float w0 = (1 - a) * (1 - b), w1 = (1 - a) * b, w2 = a * (1 - b), w3 = a * b;
  return {p[j0].dens * w0 + p[j1].dens * w1 + q[j0].dens * w2 + q[j1].dens * w3, p[j0].cream * w0 + p[j1].cream * w1 + q[j0].cream * w2 + q[j1].cream * w3, p[j0].rel * w0 + p[j1].rel * w1 + q[j0].rel * w2 + q[j1].rel * w3};
}
// everything that depends on the radius alone comes from a table
static inline const Disc::Rad& radAt(const Disc& D, const Params& P, float r) { using namespace dsim; float a = (flog(std::max(r, 1e-3f) / P.dout) - Y0) / (Y1 - Y0) * 1023; return D.rad[std::clamp(int(a + .5f), 0, 1023)]; }
float Disc::tau(const Params& P, float r, const DiscS& s) const { const Rad& q = radAt(*this, P, r); float ou = smooth(1.10f, .70f, q.x + .16f * (.5f - s.dens)); return q.in * ou * P.dDens * (.10f + 1.9f * s.dens + 1.7f * s.cream * s.dens + .5f * s.cream); }
V3 Disc::color(const Params& P, float r, const DiscS& s) const { const Rad& q = radAt(*this, P, r);
  float shade = clampf(1 + 1.1f * s.rel, .45f, 1.7f); V3 c = q.cof * (.42f + .35f * (1 - s.dens)) + (q.cre * 1.55f - q.cof * .42f) * (s.cream * s.cream * (1.5f - .5f * s.cream)); return c * (q.g * shade); }
void Disc::segment(const Params& P, V3 x0, V3 x1, float jit, V3& L, V3& T) const {
  V3 a = x0 - P.hole, b = x1 - P.hole; float z0 = dot(a, P.n), z1 = dot(b, P.n); float R = std::max(len(a), len(b)); if (R < r0) return;
  float H = 0.026f * R + 0.015f, lim = 2.3f * H; if ((z0 > lim && z1 > lim) || (z0 < -lim && z1 < -lim)) return;
  float t0 = 0, t1 = 1, dz = z1 - z0; if (std::fabs(dz) > 1e-6f) { float ta = (-lim - z0) / dz, tb = (lim - z0) / dz; if (ta > tb) std::swap(ta, tb); t0 = std::max(t0, ta); t1 = std::min(t1, tb); if (t0 >= t1) return; }
  V3 d = b - a; float ln = len(d) * (t1 - t0); int n = int(clampf(ln / (0.95f * H), 1, 12)) + 1; float ds = ln / n; V3 v = norm(d);
  for (int i = 0; i < n; i++) {
    float t = mix(t0, t1, (i + jit) / n); V3 q = a + d * t; float x = dot(q, P.e1), y = dot(q, P.e2), z = dot(q, P.n), r = std::sqrt(x * x + y * y); if (r < r0 || r > r1) continue;
    DiscS s = at(P, r, fatan2(y, x)); float h = (0.026f * r + 0.015f) * (.55f + .75f * s.dens); float g = fexp(-sq(z / h)) / (h * 1.7725f); if (g < 1e-3f) continue; float od = tau(P, r, s) * g * ds; if (od < 1e-5f) continue;
    float al = 1 - fexp(-od); V3 e = (P.e2 * x - P.e1 * y) / r; float be = std::min(0.55f, std::sqrt(0.5f * P.rs / std::max(r - P.rs, 0.3f * P.rs))); float D = std::sqrt(1 - be * be) / (1 + be * dot(e, v)); float grav = std::sqrt(std::max(0.05f, 1 - P.rs / r));
    float k = D * grav; k *= std::sqrt(k); L += T * color(P, r, s) * (al * k); T *= 1 - al;
  }
}
bool Disc::cross(const Params& P, V3 o, V3 d, float tmax, V3& L, float& T) const {
  L = V3(0); T = 1; if (!on) return false; float c = dot(d, P.n); if (std::fabs(c) < 1e-4f) return false; float t = dot(P.hole - o, P.n) / c; if (t <= 0 || t >= tmax) return false;
  V3 q = o + d * t - P.hole; float x = dot(q, P.e1), y = dot(q, P.e2), r = std::sqrt(x * x + y * y); if (r > r1) return false; if (r < 1.0f * P.rs) { T = 0; return true; } if (r < r0) return false;
  DiscS s = at(P, r, fatan2(y, x)); T = fexp(-tau(P, r, s) / std::max(std::fabs(c), 0.12f)); L = color(P, r, s) * (1 - T); return true;
}
bool Disc::sample(const Params& P, V3 p, V2 u, V3& dir, float& dist, V3& E) const {
  if (!on || cdf.back() <= 0) return false; float x = u.x * cdf.back(); int k = int(std::upper_bound(cdf.begin(), cdf.end(), x) - cdf.begin()) - 1; k = std::clamp(k, 0, 63); float dc = cdf[k + 1] - cdf[k]; if (dc <= 0) return false; float t = (x - cdf[k]) / dc; float w = (r1 - r0) / 64, r = r0 + w * (k + t), pr = dc / cdf.back() / w; float ph = u.y * TAU; V3 e = P.e1 * fcos(ph) + P.e2 * fsin(ph); V3 q = P.hole + e * r; V3 v = q - p; float d2 = len2(v); dist = std::sqrt(d2); dir = v / dist; float c = std::fabs(dot(dir, P.n));
  E = ring[k] * (std::min(1.f, c * 1.4f) * TAU * r / (pr * std::max(d2, .25f))); return true;   // light of the whole ring: calm and close enough
}
