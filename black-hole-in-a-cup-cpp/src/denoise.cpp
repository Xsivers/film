// denoise.cpp - own filter: light without texture is smoothed along the surfaces, guided by the measured noise.
// The samples of a pixel are kept in two halves; their difference tells how much of a contrast is noise.
// Eight pixels are filtered at once.
#include "render.h"
namespace {
constexpr int PAD = 72;
typedef __m256 F8;
struct Plane { int w = 0, h = 0, s = 0; std::vector<float> v; void init(int W, int H, float x) { w = W; h = H; s = (W + 2 * PAD + 15) & ~7; v.assign(size_t(s) * (H + 2 * PAD), x); } float* row(int y) { return &v[size_t(y + PAD) * s + PAD]; } const float* row(int y) const { return &v[size_t(y + PAD) * s + PAD]; } };
struct Set4 { Plane p[4]; void init(int w, int h, float x) { for (auto& q : p) q.init(w, h, x); } };
struct Par { int levels; float kc, kn, kx; bool feat; float keep = 0; };
inline F8 S1(float x) { return _mm256_set1_ps(x); }
inline F8 absF(F8 a) { return _mm256_andnot_ps(S1(-0.f), a); }
inline F8 expNeg(F8 e) {   // exp(-e), e >= 0
  F8 x = _mm256_mul_ps(_mm256_min_ps(e, S1(40.f)), S1(-1.44269504f)); F8 fl = _mm256_floor_ps(x), f = _mm256_sub_ps(x, fl);
  F8 p = _mm256_fmadd_ps(_mm256_fmadd_ps(_mm256_fmadd_ps(_mm256_fmadd_ps(S1(.0135557f), f, S1(.0520323f)), f, S1(.241379f)), f, S1(.693033f)), f, S1(1.0000026f));
  __m256i i = _mm256_slli_epi32(_mm256_add_epi32(_mm256_cvtps_epi32(fl), _mm256_set1_epi32(127)), 23); return _mm256_mul_ps(p, _mm256_castsi256_ps(i)); }
inline F8 lum8(F8 r, F8 g, F8 b) { return _mm256_fmadd_ps(r, S1(.2126f), _mm256_fmadd_ps(g, S1(.7152f), _mm256_mul_ps(b, S1(.0722f)))); }

// a 5x5 weighted mean of the noise
void blurVar(Plane& v, Plane& t) {
#pragma omp parallel for num_threads(g_threads) schedule(static)
  for (int y = 0; y < v.h; y++) { float* o = t.row(y); for (int x = 0; x < v.w; x += 8) { F8 s = _mm256_setzero_ps(); float k = 0; for (int j = -2; j <= 2; j++) { int Y = std::clamp(y + j, 0, v.h - 1); const float* r = v.row(Y) + x; for (int i = -2; i <= 2; i++) { float g = 1.f / (1 + i * i + j * j); s = _mm256_fmadd_ps(_mm256_loadu_ps(r + i), S1(g), s); k += g; } } _mm256_storeu_ps(o + x, _mm256_mul_ps(s, S1(1 / k))); } }
  v.v.swap(t.v);
}
void atrous(Set4& c, Set4& o, const Set4& nrm, const Set4& pos, const Par& P) {
  static const float K[3] = {3 / 8.f, 1 / 4.f, 1 / 16.f}; const int w = c.p[0].w, h = c.p[0].h;
  for (int l = 0; l < P.levels; l++) {
    const int st = 1 << l;
#pragma omp parallel for schedule(dynamic, 8) num_threads(g_threads)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x += 8) {
      auto L = [&](const Set4& q, int k, int X, int Y) { return _mm256_loadu_ps(q.p[k].row(Y) + X); };
      F8 c0 = L(c, 0, x, y), c1 = L(c, 1, x, y), c2 = L(c, 2, x, y), vp = L(c, 3, x, y), lp = lum8(c0, c1, c2); F8 n0 = L(nrm, 0, x, y), n1 = L(nrm, 1, x, y), n2 = L(nrm, 2, x, y), mp = L(nrm, 3, x, y), x0 = L(pos, 0, x, y), x1 = L(pos, 1, x, y), x2 = L(pos, 2, x, y), zp = L(pos, 3, x, y);
      F8 k0 = S1(K[0] * K[0]); F8 s0 = _mm256_mul_ps(c0, k0), s1 = _mm256_mul_ps(c1, k0), s2 = _mm256_mul_ps(c2, k0), sw = k0, sv = _mm256_mul_ps(_mm256_mul_ps(k0, k0), vp);
      F8 ks = _mm256_div_ps(S1(P.kx), _mm256_fmadd_ps(zp, S1(1e-3f * (st + 1)), S1(1e-4f))); F8 base = _mm256_fmadd_ps(_mm256_mul_ps(lp, lp), S1(4e-6f), S1(1e-7f)), kc2 = S1(P.kc * P.kc);
      for (int j = -2; j <= 2; j++) { int Y = y + j * st; if (Y < 0 || Y >= h) continue; for (int i = -2; i <= 2; i++) { if (!i && !j) continue; int X = x + i * st;
        F8 q0 = L(c, 0, X, Y), q1 = L(c, 1, X, Y), q2 = L(c, 2, X, Y), vq = L(c, 3, X, Y), mq = L(nrm, 3, X, Y); F8 e;
        if (P.feat) { F8 dn = _mm256_sub_ps(S1(1), _mm256_fmadd_ps(n0, L(nrm, 0, X, Y), _mm256_fmadd_ps(n1, L(nrm, 1, X, Y), _mm256_mul_ps(n2, L(nrm, 2, X, Y))))); e = _mm256_mul_ps(_mm256_max_ps(dn, _mm256_setzero_ps()), S1(P.kn));
          F8 pl = _mm256_fmadd_ps(n0, _mm256_sub_ps(L(pos, 0, X, Y), x0), _mm256_fmadd_ps(n1, _mm256_sub_ps(L(pos, 1, X, Y), x1), _mm256_mul_ps(n2, _mm256_sub_ps(L(pos, 2, X, Y), x2)))); e = _mm256_fmadd_ps(ks, absF(pl), e); e = _mm256_fmadd_ps(S1(40), absF(_mm256_sub_ps(mp, mq)), e);
        } else e = _mm256_max_ps(_mm256_setzero_ps(), _mm256_mul_ps(_mm256_sub_ps(mq, S1(2)), S1(40)));   // only the border of the picture is forbidden
        F8 d = _mm256_sub_ps(lp, lum8(q0, q1, q2)); F8 vv = _mm256_add_ps(_mm256_min_ps(vp, vq), vp); e = _mm256_add_ps(e, _mm256_div_ps(_mm256_mul_ps(d, d), _mm256_fmadd_ps(kc2, vv, base)));
        F8 k = _mm256_mul_ps(S1(K[abs(i)] * K[abs(j)]), expNeg(e)); s0 = _mm256_fmadd_ps(q0, k, s0); s1 = _mm256_fmadd_ps(q1, k, s1); s2 = _mm256_fmadd_ps(q2, k, s2); sw = _mm256_add_ps(sw, k); sv = _mm256_fmadd_ps(_mm256_mul_ps(k, k), vq, sv); } }
      F8 iw = _mm256_div_ps(S1(1), sw); _mm256_storeu_ps(o.p[0].row(y) + x, _mm256_mul_ps(s0, iw)); _mm256_storeu_ps(o.p[1].row(y) + x, _mm256_mul_ps(s1, iw)); _mm256_storeu_ps(o.p[2].row(y) + x, _mm256_mul_ps(s2, iw)); _mm256_storeu_ps(o.p[3].row(y) + x, _mm256_fmadd_ps(_mm256_mul_ps(sv, _mm256_mul_ps(iw, iw)), S1(1 - P.keep), _mm256_mul_ps(vp, S1(P.keep))));   // part of the noise is slow and hides in the mean
    }
    for (int k = 0; k < 4; k++) c.p[k].v.swap(o.p[k].v);
  }
}
// Non-local means: a pixel is averaged with others whose 3x3 surroundings look the same within the measured noise. A blurred edge keeps its shape and loses its grain.
// u: picture pressed into 0..1 for the comparison, u.p[3]: noise of u; c: the picture itself; m: 1 inside, 0 outside
void sameLook(Set4& c, Set4& o, Set4& u, const Plane& m, int R, int st, float k2, float alpha, float eps) {   // st: distance between the pixels that are looked at
  const int w = c.p[0].w, h = c.p[0].h, BAND = 16;
#pragma omp parallel num_threads(g_threads)
  {
    const int W = (w + 2 + 15) & ~7; std::vector<float> e(size_t(W + 16) * (BAND + 2)), col(W + 16), acc(size_t(W) * BAND * 6);
#pragma omp for schedule(dynamic, 1)
    for (int y0 = 0; y0 < h; y0 += BAND) {
      const int y1 = std::min(y0 + BAND, h); std::fill(acc.begin(), acc.end(), 0.f); auto A = [&](int k, int y) { return &acc[size_t(W) * (size_t(y - y0) * 6 + k)]; };
      for (int gy = -R; gy <= R; gy++) for (int gx = -R; gx <= R; gx++) { if ((!gx && !gy) || gx * gx + gy * gy > R * R + 1) continue; const int dx = gx * st, dy = gy * st;
        for (int y = y0 - 1; y <= y1; y++) { float* E = &e[size_t(W + 16) * (y - y0 + 1)]; const float *p0 = u.p[0].row(y) - 1, *p1 = u.p[1].row(y) - 1, *p2 = u.p[2].row(y) - 1, *pv = u.p[3].row(y) - 1; const int Y = y + dy; const float *q0 = u.p[0].row(Y) - 1 + dx, *q1 = u.p[1].row(Y) - 1 + dx, *q2 = u.p[2].row(Y) - 1 + dx, *qv = u.p[3].row(Y) - 1 + dx;
          for (int x = 0; x < w + 2; x += 8) { F8 a = _mm256_sub_ps(_mm256_loadu_ps(p0 + x), _mm256_loadu_ps(q0 + x)), b = _mm256_sub_ps(_mm256_loadu_ps(p1 + x), _mm256_loadu_ps(q1 + x)), d = _mm256_sub_ps(_mm256_loadu_ps(p2 + x), _mm256_loadu_ps(q2 + x)); F8 vp = _mm256_loadu_ps(pv + x), vq = _mm256_loadu_ps(qv + x); F8 s = _mm256_mul_ps(_mm256_fmadd_ps(a, a, _mm256_fmadd_ps(b, b, _mm256_mul_ps(d, d))), S1(1 / 3.f));
            s = _mm256_fnmadd_ps(_mm256_add_ps(vp, _mm256_min_ps(vp, vq)), S1(alpha), s); _mm256_storeu_ps(E + x, _mm256_div_ps(s, _mm256_fmadd_ps(_mm256_add_ps(vp, vq), S1(k2), S1(eps)))); } }
        for (int y = y0; y < y1; y++) { const float *e0 = &e[size_t(W + 16) * (y - y0)], *e1 = e0 + W + 16, *e2 = e1 + W + 16; for (int x = 0; x < w + 2; x += 8) _mm256_storeu_ps(&col[x], _mm256_add_ps(_mm256_loadu_ps(e0 + x), _mm256_add_ps(_mm256_loadu_ps(e1 + x), _mm256_loadu_ps(e2 + x))));
          const int Y = y + dy; const float *c0 = c.p[0].row(Y) + dx, *c1 = c.p[1].row(Y) + dx, *c2 = c.p[2].row(Y) + dx, *mm = m.row(Y) + dx; float *s0 = A(0, y), *s1 = A(1, y), *s2 = A(2, y), *sw = A(3, y), *sm = A(4, y), *s2w = A(5, y);
          for (int x = 0; x < w; x += 8) { F8 t = _mm256_mul_ps(_mm256_add_ps(_mm256_loadu_ps(&col[x]), _mm256_add_ps(_mm256_loadu_ps(&col[x + 1]), _mm256_loadu_ps(&col[x + 2]))), S1(1 / 9.f)); F8 k = _mm256_mul_ps(expNeg(_mm256_max_ps(t, _mm256_setzero_ps())), _mm256_loadu_ps(mm + x));
            _mm256_storeu_ps(s0 + x, _mm256_fmadd_ps(k, _mm256_loadu_ps(c0 + x), _mm256_loadu_ps(s0 + x))); _mm256_storeu_ps(s1 + x, _mm256_fmadd_ps(k, _mm256_loadu_ps(c1 + x), _mm256_loadu_ps(s1 + x))); _mm256_storeu_ps(s2 + x, _mm256_fmadd_ps(k, _mm256_loadu_ps(c2 + x), _mm256_loadu_ps(s2 + x))); _mm256_storeu_ps(sw + x, _mm256_add_ps(k, _mm256_loadu_ps(sw + x))); _mm256_storeu_ps(sm + x, _mm256_max_ps(k, _mm256_loadu_ps(sm + x))); _mm256_storeu_ps(s2w + x, _mm256_fmadd_ps(k, k, _mm256_loadu_ps(s2w + x))); } } }
      for (int y = y0; y < y1; y++) for (int x = 0; x < w; x += 8) { F8 k = _mm256_max_ps(_mm256_loadu_ps(A(4, y) + x), S1(1e-4f)), iw = _mm256_div_ps(S1(1), _mm256_add_ps(_mm256_loadu_ps(A(3, y) + x), k)); for (int q = 0; q < 3; q++) _mm256_storeu_ps(o.p[q].row(y) + x, _mm256_mul_ps(iw, _mm256_fmadd_ps(k, _mm256_loadu_ps(c.p[q].row(y) + x), _mm256_loadu_ps(A(q, y) + x)))); _mm256_storeu_ps(o.p[3].row(y) + x, _mm256_mul_ps(_mm256_loadu_ps(u.p[3].row(y) + x), _mm256_mul_ps(_mm256_mul_ps(iw, iw), _mm256_fmadd_ps(k, k, _mm256_loadu_ps(A(5, y) + x))))); }   // the pixel itself counts no more than its best twin
    }
  }
  for (int k = 0; k < 3; k++) c.p[k].v.swap(o.p[k].v);
  u.p[3].v.swap(o.p[3].v);   // what is left of the noise
}
void padEdge(Plane& p, int r) { for (int y = 0; y < p.h; y++) { float* q = p.row(y); for (int i = 1; i <= r; i++) { q[-i] = q[0]; q[p.w - 1 + i] = q[p.w - 1]; } } for (int i = 1; i <= r; i++) { memcpy(p.row(-i) - r, p.row(0) - r, (p.w + 2 * r) * 4); memcpy(p.row(p.h - 1 + i) - r, p.row(p.h - 1) - r, (p.w + 2 * r) * 4); } }
}
void denoise(const RenderCtx& C, Buffers& B, std::vector<V3>& out) {
  const int w = B.w, h = B.h; const size_t n = size_t(w) * h; Set4 nrm, pos, c, o; nrm.init(w, h, 0); nrm.p[3].init(w, h, 1e3f); pos.init(w, h, 0); c.init(w, h, 0); o.init(w, h, 0); std::vector<H3> al(n); std::vector<float> rest(n, 0.f); out.assign(n, V3());   // rest: noise that the filters could not take away
#pragma omp parallel for num_threads(g_threads)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; al[i] = pack((unpack(B.alb[0][i]) + unpack(B.alb[1][i])) * .5f); V3 q = unpack(B.nrm[i]); nrm.p[0].row(y)[x] = q.x; nrm.p[1].row(y)[x] = q.y; nrm.p[2].row(y)[x] = q.z; nrm.p[3].row(y)[x] = B.met[i] * (1 / 255.f); q = B.pos[i]; pos.p[0].row(y)[x] = q.x; pos.p[1].row(y)[x] = q.y; pos.p[2].row(y)[x] = q.z; pos.p[3].row(y)[x] = 1 / std::max(B.dep[i], 1e-3f); }
  // light = buffer / base; both halves are pulled together first where one of them holds a single very bright sample
  auto pass = [&](const std::vector<H3>* s, const std::vector<H3>* base, float cl, float cl0, const Par& P) {
    const float E = base ? 2e-3f : 0;
#pragma omp parallel for num_threads(g_threads) schedule(static)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; V3 k = base ? unpack((*base)[i]) + V3(E) : V3(1), a = unpack(s[0][i]) / k, b = unpack(s[1][i]) / k; float p = lum(a), q = lum(b); if (cl > 0) { float m = cl * std::min(p, q) + cl0; if (p > m) { a *= m / p; p = m; } if (q > m) { b *= m / q; q = m; } } V3 m = (a + b) * .5f; c.p[0].row(y)[x] = m.x; c.p[1].row(y)[x] = m.y; c.p[2].row(y)[x] = m.z; c.p[3].row(y)[x] = sq(p - q) * .25f; }
    if (base) {   // a rare sample that both halves happen to share looks like detail: a point brighter than all but two of the 24 around it is brought down to them
#pragma omp parallel for num_threads(g_threads) schedule(static)
      for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) o.p[0].row(y)[x] = lum(V3(c.p[0].row(y)[x], c.p[1].row(y)[x], c.p[2].row(y)[x]));
#pragma omp parallel for num_threads(g_threads) schedule(static)
      for (int y = 2; y < h - 2; y++) for (int x = 2; x < w - 2; x++) { const float l = o.p[0].row(y)[x], lim = l * .75f - .02f; if (lim <= 0) continue; int n = 0; for (int j = -2; j <= 2 && n < 4; j++) { const float* r = o.p[0].row(y + j) + x; n += (r[-2] > lim) + (r[-1] > lim) + (r[0] > lim) + (r[1] > lim) + (r[2] > lim); } if (n >= 4) continue;   // it counts itself
        float t[3] = {0, 0, 0}; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (i || j) { float q = o.p[0].row(y + j)[x + i]; for (float& e : t) if (q > e) std::swap(q, e); } const float f = (t[2] + .01f) / l; if (f < 1) for (int k = 0; k < 3; k++) c.p[k].row(y)[x] *= f; } }
    blurVar(c.p[3], o.p[3]); atrous(c, o, nrm, pos, P);
#pragma omp parallel for num_threads(g_threads) schedule(static)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; V3 k = base ? unpack((*base)[i]) + V3(E) : V3(1); out[i] += V3(c.p[0].row(y)[x], c.p[1].row(y)[x], c.p[2].row(y)[x]) * k; rest[i] += c.p[3].row(y)[x] * sq(lum(k)); } };
  pass(B.soft, &al, 6, .5f, {B.W > 800 ? 6 : 5, 3.6f, 26, 1.f, true, .22f});
  pass(B.sun, &al, 0, 0, {4, 2.2f, 14, 1.f, true});
  pass(B.satin, &B.fres, 4, .3f, {4, 2.6f, 22, 1.f, true, .15f});
  pass(B.spec, nullptr, 3, .25f, {3, 1.9f, 10, .6f, true});
  // what is left is noise of the picture itself: blurred or moving edges, seen by few samples
  Set4 u; Plane in; u.init(w, h, 0); in.init(w, h, 0); auto press = [](float x) { x = std::max(x, 0.f); return x / (x + .35f); };
#pragma omp parallel for num_threads(g_threads) schedule(static)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; V3 l = out[i] / (unpack(al[i]) + V3(.02f)), d = (unpack(B.alb[0][i]) - unpack(B.alb[1][i])) * l, mid = out[i]; float v = 0;
    for (int k = 0; k < 3; k++) { c.p[k].row(y)[x] = mid[k]; u.p[k].row(y)[x] = press(mid[k]); float g = sq(.35f / sq(std::max(mid[k], 0.f) + .35f)); v += (sq(d[k]) * .25f + rest[i]) * g / 3; } u.p[3].row(y)[x] = std::min(v, .02f); in.row(y)[x] = 1; }
  blurVar(u.p[3], o.p[3]); const int Rn = std::max(3, int(std::lround(B.W * 4.5f / 1080))); for (auto& p : u.p) padEdge(p, Rn + 9); sameLook(c, o, u, in, Rn, 1, .5f, 1.f, 5e-5f);
  {   // once more with wider steps: along a blurred edge there are more twins farther away
#pragma omp parallel for num_threads(g_threads) schedule(static)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 3; k++) u.p[k].row(y)[x] = press(c.p[k].row(y)[x]);
  for (auto& p : u.p) padEdge(p, 25); sameLook(c, o, u, in, 4, std::max(2, int(std::lround(B.W * 3 / 1080.f))), .5f, 1.f, 3e-5f); }
#pragma omp parallel for num_threads(g_threads) schedule(static)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) out[size_t(y) * w + x] = V3(c.p[0].row(y)[x], c.p[1].row(y)[x], c.p[2].row(y)[x]);
  // wide blurred zones (a spoon that sweeps past the lens): the samples of one pixel lie at different depths, and so do those of its neighbours. A sharp edge is mixed only on a line.
  const int R = std::max(2, int(std::lround(B.W * 3 / 540.f))); std::vector<float> m(n), t(n), z(n);
#pragma omp parallel for num_threads(g_threads)
  for (size_t i = 0; i < n; i++) { float d = std::max(B.dep[i], 1e-4f); m[i] = sat((std::sqrt(std::max(0.f, B.dep2[i] - d * d)) / d - .025f) / .04f); }
  auto box = [&](const std::vector<float>& a, std::vector<float>& b, int r) {
#pragma omp parallel for num_threads(g_threads)
    for (int y = 0; y < h; y++) { float s = 0; const float* p = &a[size_t(y) * w]; for (int x = -r; x <= r; x++) s += p[std::clamp(x, 0, w - 1)]; for (int x = 0; x < w; x++) { t[size_t(y) * w + x] = s / (2 * r + 1); s += p[std::min(x + r + 1, w - 1)] - p[std::max(x - r, 0)]; } }
#pragma omp parallel for num_threads(g_threads)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float s = 0; for (int j = -r; j <= r; j++) s += t[size_t(std::clamp(y + j, 0, h - 1)) * w + x]; b[size_t(y) * w + x] = s / (2 * r + 1); } };
  box(m, z, R); for (size_t i = 0; i < n; i++) m[i] = smooth(.48f, .74f, z[i]); box(m, z, R);
  for (auto& v : z) v = sat(v * 2.2f);
  std::vector<float> ker(R + 1); for (int i = 0; i <= R; i++) ker[i] = std::exp(-i * i / (R * R * .55f));
#pragma omp parallel for num_threads(g_threads) schedule(dynamic, 8)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = size_t(y) * w + x; if (z[i] < .02f) continue; V3 s; float k = 0; for (int j = -R; j <= R; j++) for (int q = -R; q <= R; q++) { int X = x + q, Y = y + j; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; float g = ker[abs(q)] * ker[abs(j)]; V3 v(c.p[0].row(Y)[X], c.p[1].row(Y)[X], c.p[2].row(Y)[X]); g /= 1 + lum(v); s += v * g; k += g; } out[i] = mix(out[i], s / k, z[i]); }
}
