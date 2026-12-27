#include "tex.h"
#include <complex>
WoodLayer g_wood[2]; CreamMap g_cream;
void plankAt(float x, int& i, float& xa, float& xb) { float a = -62; for (i = 0; i < 12; i++) { float w = 9.2f + 4.2f * rnd1(i, 77); if (x < a + w || i == 11) { xa = a; xb = a + w; return; } a += w; } }

// ---------------------------------------------------------------- wood
namespace {
struct Knot { float x, y, r; };
std::vector<Knot> knots() { std::vector<Knot> k = {{-9.4f, 12.2f, .62f}, {10.6f, 17.5f, 1.0f}, {5.2f, -13.2f, .5f}, {-17.5f, 3.5f, .85f}, {18.6f, -4.5f, .7f}, {-2.6f, 31.f, .9f}, {1.9f, 14.6f, .28f}}; Rng r(41); for (int i = 0; i < 26; i++) k.push_back({r.f(-58, 58), r.f(-56, 70), r.f(.35f, 1.1f)}); return k; }
const std::vector<Knot>& KN() { static const std::vector<Knot> k = knots(); return k; }
float ridge(float x) { return 1 - std::fabs(x); }

void woodEval(float x, float y, V3& c, float& rough, float& h) {
  int i; float xa, xb; plankAt(x, i, xa, xb); float s = i * 17.3f, u = x - .5f * (xa + xb), v = y + 30 * rnd1(i, 3);
  float uc = mix(-3.f, 3.f, rnd1(i, 11)) + 1.9f * noise(v * .017f, s) + .6f * noise(v * .055f, s + 3), wc = -mix(1.6f, 6.0f, rnd1(i, 12)) + 1.9f * noise(v * .013f, s + 7) + .45f * noise(v * .048f, s + 9);
  float R = std::sqrt(sq(u - uc) + wc * wc); R += .20f * noise(V3(u * .33f, v * .04f, s)) + .06f * noise(V3(u * 1.2f, v * .11f, s + 5)) + .016f * noise(V3(u * 5, v * .28f, s + 8));
  float kn = 0, kring = 0, kh = 0; V3 kc(0);
  for (auto& k : KN()) { int j; float a, b; plankAt(k.x, j, a, b); if (j != i) continue; float dx = x - k.x, dy = y - k.y; if (std::fabs(dy) > 9 * k.r + 3) continue; float an = std::atan2(dy, dx); float wob = 1 + .12f * noise(V3(std::cos(an) * 1.3f, std::sin(an) * 1.3f, k.x)); float d = std::sqrt(dx * dx + sq(dy / 1.32f)) / wob; float dl = std::sqrt(dx * dx + sq(dy / 2.6f));
    R += 1.75f * k.r * std::exp(-sq(dl / (1.75f * k.r)));
    if (d < k.r * 1.25f) { float q = smooth(k.r * 1.12f, k.r * .93f, d); float rr = fract(d / (.075f + .02f * k.r) + .8f * noise(V3(dx * 2, dy * 2, 3))); float cr = smooth(.955f, .995f, ridge(noise(V3(std::cos(an) * 1.5f, std::sin(an) * 1.5f, k.y + d * .5f)) * 1.3f)) * smooth(0.f, .25f * k.r, d) * smooth(k.r, .7f * k.r, d); kc = mix(V3(.115f, .052f, .022f), V3(.050f, .021f, .0095f), .30f + .70f * rr * rr) * (1.15f - .35f * d / k.r); kc = mix(kc, V3(.018f, .010f, .006f), cr); kn = q; kring = std::exp(-sq((d - k.r * 1.02f) / (.09f * k.r + .02f))); kh = -.012f * cr - .004f * kring; } }
  float q = R / .36f + .9f * noise(R * .8f, s); float ph = fract(q), id = std::floor(q); float late = smooth(.28f, .92f, ph) * (1 - smooth(.955f, 1.f, ph)); late *= .45f + .75f * rnd1(int(id), i, 9);
  float f1 = noise(V3(u * 17, v * .32f, s)), f2 = noise(V3(u * 44, v * .85f, s + 2)), f3 = noise(V3(u * 95, v * 2.1f, s + 4)); float fib = .5f * f1 + .35f * f2 + .22f * f3;
  V3 li = V3(.250f, .130f, .060f), da = V3(.078f, .033f, .0135f); float tone = rnd1(i, 21); li = mix(li, V3(.190f, .094f, .042f), tone); li *= .86f + .28f * rnd1(i, 22); da *= .86f + .28f * rnd1(i, 22);
  c = mix(li, da, sat(late * .92f + .12f * fib)); c *= 1 + .26f * fib; c *= 1 + .20f * noise(V3(u * .16f, v * .028f, s + 11)) + .10f * noise(V3(u * .6f, v * .09f, s + 13));
  // pores, short dark lines along the grain
  float U = u * 15.f + .8f * noise(V3(u * .5f, v * .2f, s)); int iu = int(std::floor(U)); float pore = 0;
  for (int a = -1; a <= 1; a++) { float of = rnd1(iu + a, i, 31); float V = v * .75f + of * 7; int iv = int(std::floor(V)); for (int b = 0; b <= 1; b++) { u32 z = hash3i(iu + a, iv - b, i * 7 + 3); float pr = h01(hashu(z)); if (pr > .30f + .45f * (1 - late)) continue; float cx = iu + a + .5f + .6f * (h01(hashu(z + 1)) - .5f), ln = .18f + .65f * h01(hashu(z + 2)), cy = iv - b + h01(hashu(z + 3)); float dv = (V - cy) / ln; if (dv < 0 || dv > 1) continue; float wd = .30f * std::sqrt(std::sin(PI * dv)) * (.5f + .5f * h01(hashu(z + 4))); pore = std::max(pore, smooth(wd, wd * .3f, std::fabs(U - cx))); } }
  c *= 1 - .55f * pore * (1 - kn); 
  // long hair cracks
  float ck = std::fabs(noise(V3(u * 1.1f, v * .016f, s + 21))); float crack = smooth(.012f, .003f, ck) * smooth(.15f, .4f, noise(V3(u * .3f, v * .05f, s + 23))); c = mix(c, V3(.03f, .017f, .01f), crack * .85f);
  c = mix(c, kc, kn); c = mix(c, V3(.03f, .016f, .009f), kring * .75f);
  h = .0032f * late - .0085f * pore * (1 - kn) + .0014f * fib + kh - .02f * crack; rough = .30f + .10f * noise(V3(x * .25f, y * .25f, 5)) + .05f * fib + .22f * pore + .06f * late;
  // age: dirt in the hollows, worn and polished places, edges
  float e = std::min(x - xa, xb - x), n1 = fbm(V3(x * .14f, y * .10f, 9), 3), n2 = fbm(V3(x * .9f, y * .5f, 19), 3); c = mix(c, c * V3(.58f, .52f, .47f), smooth(.05f, .55f, n1 + .5f * n2) * .65f);
  float wear = smooth(.20f, .55f, -n1 + .55f * n2); c = mix(c, c * 1.18f + V3(.018f, .013f, .008f), wear * .6f); rough += .10f * wear;
  c = mix(c, c * 1.35f + V3(.02f, .014f, .008f), smooth(.75f, .2f, e) * smooth(-.25f, .5f, noise(V3(y * .22f, i * 5.f + (x - xa < 3), 2))) * .7f); c *= mix(.30f, 1.f, smooth(.02f, .30f, e)); h -= .02f * smooth(.25f, .05f, e);
  rough = clampf(rough, .16f, .8f);
}
void woodLayer(WoodLayer& L, float x0, float y0, float x1, float y1, float st, bool fine) {
  L.x0 = x0; L.y0 = y0; L.x1 = x1; L.y1 = y1; L.st = st; L.w = int((x1 - x0) / st) + 1; L.h = int((y1 - y0) / st) + 1; size_t n = size_t(L.w) * L.h; std::vector<V3> c(n); std::vector<float> r(n), h(n);
#pragma omp parallel for schedule(dynamic, 8) num_threads(g_threads)
  for (int j = 0; j < L.h; j++) for (int i = 0; i < L.w; i++) { size_t k = size_t(j) * L.w + i; woodEval(x0 + i * st, y0 + j * st, c[k], r[k], h[k]); }
  auto splat = [&](float x, float y, float rad, auto fn) { int a = int((x - rad - x0) / st), b = int((x + rad - x0) / st) + 1, p = int((y - rad - y0) / st), q = int((y + rad - y0) / st) + 1; for (int j = std::max(p, 0); j <= std::min(q, L.h - 1); j++) for (int i = std::max(a, 0); i <= std::min(b, L.w - 1); i++) { float d = std::sqrt(sq(x0 + i * st - x) + sq(y0 + j * st - y)); if (d < rad) fn(size_t(j) * L.w + i, d / rad); } };
  if (fine) {
    // scratches: many hair thin ones, a few deep
    Rng R(9); std::vector<float> sc(n, 0.f), dp(n, 0.f);
    for (int s = 0; s < 620; s++) { bool deep = s < 26; float x = R.f(x0, x1), y = R.f(y0, y1), a = R.f() < .55f ? R.f(-.5f, .5f) + PI / 2 : R.f(0, TAU), len = deep ? R.f(2.f, 9.f) : R.f(.6f, 6.f) * R.f(), w = deep ? R.f(.018f, .034f) : R.f(.010f, .017f), k = R.f(-.10f, .10f), am = deep ? R.f(.6f, 1.f) : R.f(.15f, .6f); int m = int(len / (st * .7f)); for (int q = 0; q < m; q++) { float t = float(q) / m; float am2 = am * std::sin(PI * std::min(1.f, .06f + t)) * (.6f + .4f * noise(t * 9 + s)); splat(x, y, w, [&](size_t i, float d) { sc[i] = std::max(sc[i], am2 * (1 - d * d)); if (deep) dp[i] = std::max(dp[i], am2 * (1 - d * d)); }); x += std::cos(a) * st * .7f; y += std::sin(a) * st * .7f; a += k * st * .7f; } }
    for (int s = 0; s < 60; s++) { float x = R.f(x0, x1), y = R.f(y0, y1), rad = R.f(.05f, .22f), am = R.f(.3f, 1.f); splat(x, y, rad, [&](size_t i, float d) { h[i] -= .010f * am * sq(1 - d * d); c[i] *= 1 - .22f * am * (1 - d * d); }); }  // dents
    for (size_t i = 0; i < n; i++) { V3 light = c[i] * 1.45f + V3(.035f, .026f, .016f); c[i] = mix(c[i], light, sc[i] * .62f); c[i] = mix(c[i], c[i] * .35f, smooth(.45f, .95f, dp[i])); r[i] = std::min(r[i] + sc[i] * .18f, .85f); h[i] -= .0035f * sc[i] + .010f * dp[i]; }
    // a ring left by an earlier cup, crumbs of sugar are real geometry
    for (int j = 0; j < L.h; j++) for (int i = 0; i < L.w; i++) { float x = x0 + i * st, y = y0 + j * st; size_t k = size_t(j) * L.w + i; for (int q = 0; q < 2; q++) { V2 o = q ? V2{9.8f, 13.4f} : V2{-9.9f, 9.2f}; float d = len(V2{x, y} - o), a = std::atan2(y - o.y, x - o.x); float rr = 3.25f + .03f * noise(a * 2.f, q * 3.f); float cov = smooth(-.35f, .35f, noise(V3(std::cos(a) * 1.1f, std::sin(a) * 1.1f, q * 5.f + 2)) + (q ? -.05f : .18f)); float e = std::exp(-sq((d - rr) / .055f)) + .35f * std::exp(-sq((d - rr + .16f) / .12f)) + .10f * smooth(rr, rr - .3f, d); e *= cov * (q ? .55f : .8f); c[k] = c[k] * mix(V3(1), V3(.42f, .34f, .28f), sat(e)); r[k] = mix(r[k], .22f, sat(e) * .6f); } }
  }
  L.t.resize(n);
#pragma omp parallel for num_threads(g_threads)
  for (int j = 0; j < L.h; j++) for (int i = 0; i < L.w; i++) {
    size_t k = size_t(j) * L.w + i; int i0 = std::max(i - 1, 0), i1 = std::min(i + 1, L.w - 1), j0 = std::max(j - 1, 0), j1 = std::min(j + 1, L.h - 1); float gx = (h[size_t(j) * L.w + i1] - h[size_t(j) * L.w + i0]) / ((i1 - i0) * st), gy = (h[size_t(j1) * L.w + i] - h[size_t(j0) * L.w + i]) / ((j1 - j0) * st);
    WTexel& t = L.t[k]; auto E = [](float v) { return u8(clampf(std::sqrt(std::max(v, 0.f)) * 255 + .5f, 0, 255)); }; t.r = E(c[k].x); t.g = E(c[k].y); t.b = E(c[k].z); t.rough = u8(clampf(r[k] * 255, 0, 255)); t.nx = (signed char)clampf(-gx * 127, -127, 127); t.ny = (signed char)clampf(-gy * 127, -127, 127); t.h = u8(clampf(h[k] * 4000 + 200, 0, 255)); t.pad = 0;
  }
}
constexpr u32 WOOD_V = 5;
}
void initWood(const std::string& dir) {
  std::string fn = dir + "/wood.bin"; if (FILE* f = fopen(fn.c_str(), "rb")) { u32 v = 0; bool ok = fread(&v, 4, 1, f) == 1 && v == WOOD_V; for (auto& L : g_wood) { if (!ok) break; ok = fread(&L, 4, 7, f) == 7; if (ok) { L.t.resize(size_t(L.w) * L.h); ok = fread(L.t.data(), sizeof(WTexel), L.t.size(), f) == L.t.size(); } } fclose(f); if (ok) return; }
  Timer t; woodLayer(g_wood[0], -21, -21, 21, 30, .0140f, true); woodLayer(g_wood[1], -62, -60, 62, 74, .055f, false);
  if (FILE* f = fopen(fn.c_str(), "wb")) { u32 v = WOOD_V; fwrite(&v, 4, 1, f); for (auto& L : g_wood) { fwrite(&L, 4, 7, f); fwrite(L.t.data(), sizeof(WTexel), L.t.size(), f); } fclose(f); } printf("wood computed in %.1f s\n", t.s());
}
WoodS woodSample(float x, float y, bool fine) {
  const WoodLayer* L = &g_wood[0]; if (!fine || x < L->x0 || x > L->x1 - .05f || y < L->y0 || y > L->y1 - .05f) L = &g_wood[1];
  float a = clampf((x - L->x0) / L->st, 0, L->w - 1.01f), b = clampf((y - L->y0) / L->st, 0, L->h - 1.01f); int i = int(a), j = int(b); a -= i; b -= j; const WTexel* p = &L->t[size_t(j) * L->w + i]; const WTexel* q = p + L->w; float w[4] = {(1 - a) * (1 - b), a * (1 - b), (1 - a) * b, a * b}; const WTexel* t[4] = {p, p + 1, q, q + 1}; WoodS s{V3(0), 0, 0, 0};
  for (int k = 0; k < 4; k++) { V3 c(t[k]->r / 255.f, t[k]->g / 255.f, t[k]->b / 255.f); s.c += c * c * w[k]; s.rough += t[k]->rough / 255.f * w[k]; s.nx += t[k]->nx / 127.f * w[k]; s.ny += t[k]->ny / 127.f * w[k]; } return s;
}

// ---------------------------------------------------------------- cream in coffee: two dimensional flow, vorticity form
namespace {
typedef std::complex<float> cf;
struct FFT { int n; std::vector<cf> w; std::vector<int> br; explicit FFT(int N) : n(N), w(N / 2), br(N) { for (int i = 0; i < N / 2; i++) w[i] = std::polar(1.f, -TAU * i / N); int lg = 0; while ((1 << lg) < N) lg++; for (int i = 0; i < N; i++) { int r = 0; for (int b = 0; b < lg; b++) if (i & (1 << b)) r |= 1 << (lg - 1 - b); br[i] = r; } }
  void run(cf* a, bool inv) const { for (int i = 0; i < n; i++) if (br[i] > i) std::swap(a[i], a[br[i]]); for (int L = 2; L <= n; L <<= 1) { int h = L / 2, st = n / L; for (int i = 0; i < n; i += L) for (int k = 0; k < h; k++) { cf t = w[k * st]; if (inv) t = std::conj(t); float re = a[i + k + h].real() * t.real() - a[i + k + h].imag() * t.imag(), im = a[i + k + h].real() * t.imag() + a[i + k + h].imag() * t.real(); cf u = a[i + k]; a[i + k] = {u.real() + re, u.imag() + im}; a[i + k + h] = {u.real() - re, u.imag() - im}; } } }
  void run2(std::vector<cf>& a, bool inv) const {
#pragma omp parallel num_threads(g_threads)
    {
#pragma omp for
      for (int j = 0; j < n; j++) run(&a[size_t(j) * n], inv);
      std::vector<cf> c(size_t(n) * 8);
#pragma omp for
      for (int i = 0; i < n; i += 8) { for (int j = 0; j < n; j++) for (int k = 0; k < 8; k++) c[size_t(k) * n + j] = a[size_t(j) * n + i + k]; for (int k = 0; k < 8; k++) run(&c[size_t(k) * n], inv); for (int j = 0; j < n; j++) for (int k = 0; k < 8; k++) a[size_t(j) * n + i + k] = c[size_t(k) * n + j]; }
    }
  } };
inline float cubicW(float t, float* w) { float t2 = t * t, t3 = t2 * t; w[0] = -.5f * t + t2 - .5f * t3; w[1] = 1 - 2.5f * t2 + 1.5f * t3; w[2] = .5f * t + 2 * t2 - 1.5f * t3; w[3] = -.5f * t2 + .5f * t3; return 0; }
float bicubic(const std::vector<float>& f, int n, float x, float y) { x = clampf(x, 1, n - 3.f); y = clampf(y, 1, n - 3.f); int i = int(x), j = int(y); float a[4], b[4]; cubicW(x - i, a); cubicW(y - j, b); float s = 0, lo = 1e9f, hi = -1e9f; for (int q = 0; q < 4; q++) { const float* p = &f[size_t(j - 1 + q) * n + i - 1]; s += b[q] * (a[0] * p[0] + a[1] * p[1] + a[2] * p[2] + a[3] * p[3]); if (q == 1 || q == 2) { lo = std::min(lo, std::min(p[1], p[2])); hi = std::max(hi, std::max(p[1], p[2])); } } return clampf(s, lo, hi); }
float bilin(const std::vector<float>& f, int n, float x, float y) { x = clampf(x, 0, n - 1.01f); y = clampf(y, 0, n - 1.01f); int i = int(x), j = int(y); x -= i; y -= j; const float* p = &f[size_t(j) * n + i]; return mix(mix(p[0], p[1], x), mix(p[n], p[n + 1], x), y); }
std::string creamFile(const std::string& d, int k) { char b[40]; snprintf(b, 40, "/cream/c%04d.bin", k); return d + b; }
constexpr int CREAM_A = 170, CREAM_B = 96;   // maps with the hole (film frames 0..) and quiet maps (after the pop)
float wallF(float r) { return smooth(4.05f, 3.55f, r); }
float omegaC(float t) { return t < 0 ? mix(2.7f, 5.2f, sat(-t / 3.2f)) : keys({{0, 2.7f}, {2.1f, 2.3f}, {2.9f, 4.6f}, {3.6f, 8.5f}, {4.5f, 13.f}, {5.6f, 16.f}}, t); }
void creamSim(const std::string& dir) {
  Timer tm; const int N = 512, C = CN; const float Lw = 2 * CREAM_R, dx = Lw / N, dc = Lw / C; FFT F(N); std::vector<float> om(size_t(N) * N, 0.f), om2(om), ux(om), uy(om), c(size_t(C) * C, 0.f), c2(c); std::vector<cf> z(size_t(N) * N);
  auto P = [&](int i, float d) { return (i + .5f) * d - CREAM_R; }; Rng R(23);
  // eddies left by the spoon
  auto eddy = [&](float x, float y, float r, float w) { int a = int((x - 3 * r + CREAM_R) / dx), b = int((x + 3 * r + CREAM_R) / dx), p = int((y - 3 * r + CREAM_R) / dx), q = int((y + 3 * r + CREAM_R) / dx); for (int j = std::max(p, 0); j <= std::min(q, N - 1); j++) for (int i = std::max(a, 0); i <= std::min(b, N - 1); i++) { float d2 = sq(P(i, dx) - x) + sq(P(j, dx) - y); om[size_t(j) * N + i] += w * std::exp(-d2 / (r * r)); } };
  for (int k = 0; k < 320; k++) { float r = 3.7f * std::sqrt(R.f()), a = R.f(0, TAU), s = R.f(.07f, .30f); eddy(r * std::cos(a), r * std::sin(a), s, (R.f() < .5f ? -1 : 1) * R.f(1.2f, 4.2f) * std::pow(.16f / s, .35f)); }
  // cream as it was poured: a heart and two tongues, a few drops
  for (int j = 0; j < C; j++) for (int i = 0; i < C; i++) { float x = P(i, dc), y = P(j, dc), r = std::sqrt(x * x + y * y), a = std::atan2(y, x), v = 0; V3 w = noiseV(V3(x * 1.1f, y * 1.1f, 3)) * .34f + noiseV(V3(x * 3.3f, y * 3.3f, 8)) * .11f; float X = x + w.x, Y = y + w.y, rr = std::sqrt(X * X + Y * Y), aa = std::atan2(Y, X); (void)a; v = smooth(.85f, .55f, rr) * .98f;
    for (int k = 0; k < 2; k++) { float q = aa - k * PI - .35f - .32f * rr; q -= TAU * std::round(q / TAU); float wd = mix(.80f, .20f, lin(.4f, 3.3f, rr)); float body = smooth(wd, wd * .55f, std::fabs(q) * rr) * smooth(3.45f, 2.9f, rr) * (k ? .84f : .95f); v = std::max(v, body); }
    float q = aa - 1.95f; q -= TAU * std::round(q / TAU); v = std::max(v, .55f * smooth(.22f, .10f, std::fabs(q) * rr) * smooth(3.1f, 2.7f, rr) * smooth(.9f, 1.5f, rr)); v *= smooth(3.9f, 3.6f, r); c[size_t(j) * C + i] = v; }
  for (int k = 0; k < 42; k++) { float r = R.f(1.2f, 3.6f), a = R.f(0, TAU), s = R.f(.02f, .10f) , x = r * std::cos(a), y = r * std::sin(a); for (int j = int((y - 2 * s + CREAM_R) / dc); j <= int((y + 2 * s + CREAM_R) / dc); j++) for (int i = int((x - 2 * s + CREAM_R) / dc); i <= int((x + 2 * s + CREAM_R) / dc); i++) if (i >= 0 && j >= 0 && i < C && j < C) { float d = std::sqrt(sq(P(i, dc) - x) + sq(P(j, dc) - y)); float& v = c[size_t(j) * C + i]; v = std::max(v, .8f * smooth(s, s * .6f, d)); } }
  auto save = [&](int k) { std::vector<u8> b(size_t(C) * C); for (size_t i = 0; i < b.size(); i++) b[i] = u8(clampf(std::sqrt(std::max(c[i], 0.f)) * 255 + .5f, 0, 255)); std::string f = creamFile(dir, k), t = f + ".p"; if (FILE* p = fopen(t.c_str(), "wb")) { fwrite(b.data(), 1, b.size(), p); fclose(p); remove(f.c_str()); rename(t.c_str(), f.c_str()); } };
  auto step = [&](float t, float dt, bool hole) {
    if (t < 2.6f && t > -3) { float a = (28 + 46 * (1 - std::exp(-std::max(t, 0.f) * .9f))) * PI / 180, rr = 3.0f; for (int s = -1; s <= 1; s += 2) eddy((rr + .16f * s) * std::cos(a), (rr + .16f * s) * std::sin(a), .13f, s * 5.f * dt * 6); }
#pragma omp parallel for num_threads(g_threads)
    for (size_t i = 0; i < z.size(); i++) z[i] = cf(om[i], 0);
    F.run2(z, false); const float k0 = TAU / Lw, sc = 1.f / (float(N) * N);
#pragma omp parallel for num_threads(g_threads)
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float kx = k0 * (i < N / 2 ? i : i - N), ky = k0 * (j < N / 2 ? j : j - N), k2 = kx * kx + ky * ky; z[size_t(j) * N + i] *= k2 > 0 ? sc / (k2 + .15f) * std::exp(-k2 * 2.e-5f) : 0; }
    F.run2(z, true);
#pragma omp parallel for num_threads(g_threads)
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float r = std::sqrt(sq(P(i, dx)) + sq(P(j, dx))); z[size_t(j) * N + i] *= smooth(4.05f, 3.3f, r); }
    float Oc = omegaC(hole || t < 0 ? t : 0) * (hole || t < 0 ? 1.f : std::exp(-t * .22f)); float sink = hole ? keys({{2.2f, 0}, {3.2f, .8f}, {4.5f, 2.6f}, {5.6f, 4.f}}, t) : 0;
#pragma omp parallel for num_threads(g_threads)
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { auto S = [&](int a, int b) { return z[size_t((b + N) % N) * N + (a + N) % N].real(); }; float x = P(i, dx), y = P(j, dx), r = std::sqrt(x * x + y * y), w = Oc / std::pow(1 + sq(r / 1.25f), .9f) * wallF(r); float vr = r > .05f ? -sink / std::max(r, .5f) * std::min(1.f, r / .5f) * wallF(r) : 0; ux[size_t(j) * N + i] = (S(i, j + 1) - S(i, j - 1)) / (2 * dx) - w * y + vr * x / std::max(r, .05f); uy[size_t(j) * N + i] = -(S(i + 1, j) - S(i - 1, j)) / (2 * dx) + w * x + vr * y / std::max(r, .05f); }
    auto back = [&](float x, float y, float& X, float& Y) { const float h = dt; auto V = [&](float a, float b, float& p, float& q) { float g = (a + CREAM_R) / dx - .5f, k = (b + CREAM_R) / dx - .5f; p = bilin(ux, N, g, k); q = bilin(uy, N, g, k); }; float a, b; V(x, y, a, b); float x1 = x - .5f * h * a, y1 = y - .5f * h * b; float a2, b2; V(x1, y1, a2, b2); float x2 = x - .75f * h * a2, y2 = y - .75f * h * b2, a3, b3; V(x2, y2, a3, b3); X = x - h * (2 * a + 3 * a2 + 4 * a3) / 9; Y = y - h * (2 * b + 3 * b2 + 4 * b3) / 9; };
    float dec = std::exp(-dt * (hole && t > 2.4f ? .55f : .32f));
#pragma omp parallel for schedule(dynamic, 8) num_threads(g_threads)
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float X, Y; back(P(i, dx), P(j, dx), X, Y); om2[size_t(j) * N + i] = bicubic(om, N, (X + CREAM_R) / dx - .5f, (Y + CREAM_R) / dx - .5f) * dec; } om.swap(om2);
#pragma omp parallel for schedule(dynamic, 8) num_threads(g_threads)
    for (int j = 0; j < C; j++) for (int i = 0; i < C; i++) { float x = P(i, dc), y = P(j, dc); if (x * x + y * y > sq(4.2f)) { c2[size_t(j) * C + i] = 0; continue; } float X, Y; back(x, y, X, Y); c2[size_t(j) * C + i] = bicubic(c, C, (X + CREAM_R) / dc - .5f, (Y + CREAM_R) / dc - .5f); } c.swap(c2);
  };
  const int SUB = 3; const float dt = 1.f / (30 * SUB); int pre = 78; for (int s = 0; s < pre * SUB; s++) step(-(pre * SUB - s) * dt, dt, false);
  auto om0 = om, c0 = c; for (int k = 0; k < CREAM_A; k++) { save(k); for (int s = 0; s < SUB; s++) step((k * SUB + s) * dt, dt, true); }
  om = om0; c = c0; for (int k = 0; k < CREAM_B; k++) { save(1000 + k); for (int s = 0; s < SUB; s++) step((k * SUB + s) * dt, dt, false); }
  printf("cream simulated in %.1f s\n", tm.s());
}
}
#include <sys/stat.h>
#include <direct.h>
float creamOmega(float r, float t) { bool q = t >= 11.9f; float Oc = q ? omegaC(0) * fexp(-(t - 12) * .22f) : omegaC(t); return Oc / fpow(1 + sq(r / 1.25f), .9f) * wallF(r); }
void creamLoad(const std::string& dir, int f) {
  int k = f < 355 ? std::min(f, CREAM_A - 1) : 1000 + std::clamp(f - 360, 0, CREAM_B - 1); if (g_cream.frame == k) return; auto have = [&](int q) { struct _stat64 s; return _stat64(creamFile(dir, q).c_str(), &s) == 0; };
  if (!have(1000 + CREAM_B - 1)) { _mkdir((dir + "/cream").c_str()); creamSim(dir); }
  g_cream.c.resize(size_t(CN) * CN); if (FILE* p = fopen(creamFile(dir, k).c_str(), "rb")) { size_t n = fread(g_cream.c.data(), 1, g_cream.c.size(), p); (void)n; fclose(p); } g_cream.frame = k;
  // haze: what is already mixed in below the surface
  const int H = g_cream.hn, B = CN / H; std::vector<float> a(size_t(H) * H, 0.f), b(a); for (int j = 0; j < CN; j++) for (int i = 0; i < CN; i++) a[size_t(j / B) * H + i / B] += sq(g_cream.c[size_t(j) * CN + i] / 255.f); for (auto& v : a) v /= B * B; for (int it = 0; it < 10; it++) { for (int j = 0; j < H; j++) for (int i = 0; i < H; i++) { auto A = [&](int x) { return a[size_t(j) * H + std::clamp(x, 0, H - 1)]; }; b[size_t(j) * H + i] = (A(i - 2) + 4 * A(i - 1) + 6 * A(i) + 4 * A(i + 1) + A(i + 2)) / 16; } for (int j = 0; j < H; j++) for (int i = 0; i < H; i++) { auto A = [&](int y) { return b[size_t(std::clamp(y, 0, H - 1)) * H + i]; }; a[size_t(j) * H + i] = (A(j - 2) + 4 * A(j - 1) + 6 * A(j) + 4 * A(j + 1) + A(j + 2)) / 16; } } g_cream.haze = a;
}
float CreamMap::sharp(float x, float y) const { float a = clampf((x + CREAM_R) / (2 * CREAM_R) * CN - .5f, 0, CN - 1.01f), b = clampf((y + CREAM_R) / (2 * CREAM_R) * CN - .5f, 0, CN - 1.01f); int i = int(a), j = int(b); a -= i; b -= j; const u8* p = &c[size_t(j) * CN + i]; return mix(mix(float(p[0]), float(p[1]), a), mix(float(p[CN]), float(p[CN + 1]), a), b) / 255.f; }
float CreamMap::hazeAt(float x, float y) const { return bilin(haze, hn, (x + CREAM_R) / (2 * CREAM_R) * hn - .5f, (y + CREAM_R) / (2 * CREAM_R) * hn - .5f); }
V3 creamColor(float c) { // reflectance of an endless layer: absorption by coffee, scattering by fat
  c = clampf(c, 0.f, 1.f); const V3 kc(.032f, .105f, .27f), kf(.0011f, .0026f, .0072f); float S = c + .0016f; V3 K = kc * (1 - c) + kf; V3 r; for (int i = 0; i < 3; i++) { float q = K[i] / S; r[i] = 1 + q - std::sqrt(q * q + 2 * q); } return r;
}
