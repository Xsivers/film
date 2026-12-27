#include "render.h"
#include "room.h"
#include "material.h"
#include "tex.h"
Quality qualityByName(const std::string& n) {
  Quality q; q.name = n;
  if (n == "animatic") { q.spp = 2; q.gi = false; q.denoise = false; q.detail = 0; q.preview = true; }
  else if (n == "low") { q.spp = 4; }
  else if (n == "mid") { q.spp = 8; }
  else if (n == "draft") { q.spp = 7; q.half = true; }
  else if (n == "ref") { q.spp = 256; q.denoise = false; }
  else { q.spp = 5; q.half = true; q.name = "final"; }   // two or four for every pixel, one more on the average where the picture is still rough
  return q;
}
void Buffers::init(int a, int b) { w = a; h = b; size_t n = size_t(a) * b; for (int k = 0; k < 2; k++) for (auto* v : {&alb[k], &sun[k], &soft[k], &spec[k], &satin[k]}) v->assign(n, H3()); fres.assign(n, H3()); nrm.assign(n, H3()); pos.assign(n, V3()); dep.assign(n, 0); dep2.assign(n, 0); met.assign(n, 0); cnt.assign(n, 0); }

void Buffers::release() { auto kill = [](auto& v) { std::remove_reference_t<decltype(v)>().swap(v); }; for (int k = 0; k < 2; k++) for (auto* v : {&alb[k], &sun[k], &soft[k], &spec[k], &satin[k]}) kill(*v); kill(fres); kill(nrm); kill(pos); kill(dep); kill(dep2); kill(met); kill(cnt); }
template <class F> static bool each(Buffers& B, F f) { bool ok = f(&B.w, 24); size_t n = size_t(B.w) * B.h; if (B.alb[0].size() != n) { int k[6] = {B.w, B.h, B.W, B.H, B.cx, B.cy}; B.init(k[0], k[1]); B.W = k[2]; B.H = k[3]; B.cx = k[4]; B.cy = k[5]; }
  for (int k = 0; k < 2; k++) for (auto* v : {&B.alb[k], &B.sun[k], &B.soft[k], &B.spec[k], &B.satin[k]}) ok &= f(v->data(), n * sizeof(H3)); ok &= f(B.fres.data(), n * sizeof(H3)) && f(B.nrm.data(), n * sizeof(H3)) && f(B.pos.data(), n * sizeof(V3)) && f(B.dep.data(), n * 4) && f(B.dep2.data(), n * 4) && f(B.met.data(), n) && f(B.cnt.data(), n * 2); return ok; }
bool Buffers::dump(const char* fn) const { FILE* p = fopen(fn, "wb"); if (!p) return false; bool ok = each(const_cast<Buffers&>(*this), [&](void* d, size_t n) { return fwrite(d, 1, n, p) == n; }); fclose(p); return ok; }
bool Buffers::load(const char* fn) { FILE* p = fopen(fn, "rb"); if (!p) return false; w = h = 0; bool ok = each(*this, [&](void* d, size_t n) { return fread(d, 1, n, p) == n; }); fclose(p); return ok; }

float g_step[2] = {.19f, .60f};   // length of a step as a share of the distance to the hole
namespace {
constexpr float EPS = 0.0025f;
inline bool sceneClosest(const FrameScene& S, V3 o, V3 d, float tmax, float tm, Hit& h, bool& sph) {
  bool a = S.bvh.closest(o, d, tmax, tm, h); sph = false; if (!S.sbvh.empty) { Hit k; if (S.sbvh.closest(o, d, a ? h.t : tmax, tm, k)) { h = k; sph = true; a = true; } } return a; }
inline bool sceneOcc(const FrameScene& S, V3 o, V3 d, float tmax, float tm) { return S.bvh.occluded(o, d, tmax, tm) || (!S.sbvh.empty && S.sbvh.occluded(o, d, tmax, tm)); }

// Map of the empty space around the hole. A chord is tested against the scene only if it passes through a cell that holds matter;
// from every empty cell the ray may jump as far as the nearest filled cell allows.
struct Space { static constexpr int G = 96; float h = 1, ih = 1; V3 lo; std::vector<float> d; bool on = false;   // d: -1 filled, 0 beside a filled cell, else free cells in every direction
  void build(const FrameScene& S, float R) {
    on = S.p.rs > 0 && !S.mat.empty(); if (!on) return; const V3 bl = S.p.hole - V3(R), bh = S.p.hole + V3(R); V3 l(BIG), u(-BIG);
    for (const auto* w : {&S.v0, &S.v1}) for (const V3& q : *w) { V3 c = vmin(vmax(q, bl), bh); l = vmin(l, c); u = vmax(u, c); } for (auto& q : S.sph) for (V3 c : {q.c0, q.c1}) { l = vmin(l, vmin(vmax(c - V3(q.r), bl), bh)); u = vmax(u, vmin(vmax(c + V3(q.r), bl), bh)); }
    V3 ex = u - l; h = std::max(.05f, std::max(ex.x, std::max(ex.y, ex.z)) * 1.002f / G); ih = 1 / h; lo = l - V3(h * .05f); const int N = G * G * G; std::vector<u8> oc(N, 0); const float pad = 2e-3f;
    auto mark = [&](V3 a, V3 b) { V3 p = (a - lo) * ih - V3(pad), q = (b - lo) * ih + V3(pad); int x0 = std::max(0, int(std::floor(p.x))), y0 = std::max(0, int(std::floor(p.y))), z0 = std::max(0, int(std::floor(p.z))), x1 = std::min(G - 1, int(std::floor(q.x))), y1 = std::min(G - 1, int(std::floor(q.y))), z1 = std::min(G - 1, int(std::floor(q.z))); for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) oc[(z * G + y) * G + x] = 1; };
#pragma omp parallel for num_threads(g_threads) schedule(dynamic, 512)
    for (size_t k = 0; k < S.mat.size(); k++) { struct T { V3 a[3], b[3]; int n; } st[24]; int sp = 0; T t; t.n = 0; for (int c = 0; c < 3; c++) { u32 v = S.idx[3 * k + c]; t.a[c] = S.v0[v]; t.b[c] = S.v1[v]; } st[sp++] = t;
      while (sp) { t = st[--sp]; V3 a(BIG), b(-BIG); for (int c = 0; c < 3; c++) { a = vmin(a, vmin(t.a[c], t.b[c])); b = vmax(b, vmax(t.a[c], t.b[c])); } if (a.x > bh.x || a.y > bh.y || a.z > bh.z || b.x < bl.x || b.y < bl.y || b.z < bl.z) continue; V3 e = b - a; if (t.n >= 20 || maxc(e) < 1.3f * h) { mark(a, b); continue; }   // a needle is cut until its pieces fit the cells
        float L[3]; for (int c = 0; c < 3; c++) L[c] = len2(t.a[(c + 1) % 3] - t.a[c]) + len2(t.b[(c + 1) % 3] - t.b[c]); int c = L[0] > L[1] ? (L[0] > L[2] ? 0 : 2) : (L[1] > L[2] ? 1 : 2); if (L[c] < sq(h) * .5f) { mark(a, b); continue; } int n = (c + 1) % 3; V3 ma = (t.a[c] + t.a[n]) * .5f, mb = (t.b[c] + t.b[n]) * .5f; T q = t; q.n = t.n + 1; q.a[c] = ma; q.b[c] = mb; st[sp++] = q; q = t; q.n = t.n + 1; q.a[n] = ma; q.b[n] = mb; st[sp++] = q; } }
    for (auto& q : S.sph) mark(vmin(q.c0, q.c1) - V3(q.r), vmax(q.c0, q.c1) + V3(q.r));
    d.assign(N, 1e6f); for (int i = 0; i < N; i++) if (oc[i]) d[i] = 0;   // smallest squared distance between points of two cells, one axis after the other
    float g[2 * G]; for (int k = 0; k < 2 * G; k++) g[k] = sq(std::max(std::fabs(float(k - G)) - 1, 0.f));
    for (int ax = 0; ax < 3; ax++) { int st = ax == 0 ? 1 : (ax == 1 ? G : G * G), s1 = ax == 0 ? G : 1, s2 = ax == 2 ? G : G * G;
#pragma omp parallel for num_threads(g_threads)
      for (int u = 0; u < G; u++) for (int v = 0; v < G; v++) { float f[G], o[G]; size_t b = size_t(u) * s1 + size_t(v) * s2; for (int i = 0; i < G; i++) f[i] = d[b + i * st]; for (int i = 0; i < G; i++) { float m = 1e6f; const float* w = g + G - i; for (int j = 0; j < G; j++) m = std::min(m, f[j] + w[j]); o[i] = m; } for (int i = 0; i < G; i++) d[b + i * st] = o[i]; } }
    for (int i = 0; i < N; i++) d[i] = oc[i] ? -1.f : std::sqrt(d[i]);
  }
  bool maybe(V3 a, V3 ch) const {   // can this chord meet matter?
    V3 p = (a - lo) * ih, u = ch * ih; float L = len(u), t = 0; if (L < 1e-9f) return false; auto inv = [](float x) { return 1 / (std::fabs(x) < 1e-9f ? std::copysign(1e-9f, x) : x); }; V3 iu(inv(u.x), inv(u.y), inv(u.z)); const float iL = 1 / L;
    for (int i = 0; i < 200; i++) { V3 q = p + u * t; int x = int(std::floor(q.x)), y = int(std::floor(q.y)), z = int(std::floor(q.z)); float f;
      if (unsigned(x) >= unsigned(G) || unsigned(y) >= unsigned(G) || unsigned(z) >= unsigned(G)) { V3 o(std::max(std::max(-q.x, q.x - G), 0.f), std::max(std::max(-q.y, q.y - G), 0.f), std::max(std::max(-q.z, q.z - G), 0.f)); f = std::max(len(o) * .999f, .02f); t += f * iL; }
      else { f = d[(size_t(z) * G + y) * G + x]; if (f < 0) return true; if (f > 0) t += f * iL; else t += std::max(std::min((x + (u.x > 0) - q.x) * iu.x, std::min((y + (u.y > 0) - q.y) * iu.y, (z + (u.z > 0) - q.z) * iu.z)), 0.f) + 1e-3f * iL; }
      if (t >= 1) return false; }
    return true; } };
Space g_space;

// Light near the hole. In Schwarzschild coordinates the path of a photon is the path of a point pulled by
//   a = -3/2 rs h^2 x / r^5 ,  h = |x cross v| ,
// which is exactly u'' + u = 3/2 rs u^2. Integrated with a fourth order Nystroem step; every chord is tested against the scene.
void trace(const RenderCtx& C, V3 o, V3 d, float tm, float jit, View& V, bool vol = true) {
  const FrameScene& S = *C.S; const Params& P = S.p; V.o = o; V.d = d; const float rs = P.rs;
  auto surf = [&](V3 a, V3 dir, float tmax) { if (sceneClosest(S, a, dir, tmax, tm, V.h, V.sph)) { V.hit = true; V.P = a + dir * V.h.t; V.d = norm(dir); return true; } return false; };
  float R = std::min(46.f, 6.f + 70 * rs);
  if (rs > 1e-4f) {
    V3 q = o - P.hole; float b = dot(q, d), c = len2(q) - R * R, disc = b * b - c;
    if (disc > 0 && (c < 0 || b < 0)) {
      float t0 = c < 0 ? 0 : -b - std::sqrt(disc); if (t0 > 0 && surf(o, d, t0)) return;
      V3 x = q + d * t0, v = d; float h2 = len2(cross(x, v));
      const float c0 = -1.5f * rs * h2, rim2 = sq(.70f * R); auto acc = [&](V3 p) { float r2 = len2(p), i2 = 1 / r2, f = c0 * i2 * i2 * std::sqrt(i2); if (r2 > rim2) f *= 1 - smooth(.70f * R, R, std::sqrt(r2)); return p * f; };
      for (int it = 0; it < 400; it++) {
        float r = len(x); if (r < rs * 1.005f) { V.hole = true; V.T = V3(0); return; }
        float k = r < 3 * rs ? g_step[0] : mix(g_step[0], g_step[1], lin(3 * rs, 26 * rs, r)); float dt = k * r / len(v); if (it == 0) dt *= .55f + .75f * jit;   // the first step differs from sample to sample, so steps leave no pattern
        V3 a1 = acc(x), a2 = acc(x + v * (dt * .5f) + a1 * (dt * dt * .125f)), a3 = acc(x + v * dt + a2 * (dt * dt * .5f));
        V3 xn = x + v * dt + (a1 + a2 * 2) * (dt * dt / 6), vn = v + (a1 + a2 * 4 + a3) * (dt / 6);
        V3 A = P.hole + x, ch = xn - x; bool hit = (!g_space.on || len2(xn) > R * R || g_space.maybe(A, ch)) && surf(A, ch, 1.f);
        if (vol && C.disc.on) C.disc.segment(P, A, hit ? V.P : A + ch, fract(jit + it * 0.618034f), V.L, V.T);
        if (vol && P.ring > 0 && r < 2.4f * rs) { V3 w = xn - x; float ln = len(w); w = w / std::max(ln, 1e-9f); float q = 0;   // light that circles at 1.5 rs is seen only by a ray that circles with it
          for (int j = 0; j < 4; j++) { V3 p = x + (xn - x) * ((j + fract(jit + j * .618f + it * .382f)) * .25f); float pr = len(p); q += fexp(-sq((pr / rs - 1.5f) / .10f) - sq(dot(w, p) / (pr * .17f))); } V.L += V.T * V3(1.f, .80f, .50f) * (P.ring * 190 * q * .25f * ln / rs); }
        if (hit) return; if (maxc(V.T) < 0.004f) { V.T = V3(0); V.hole = true; return; }
        x = xn; v = vn; if (len2(x) > R * R && dot(x, v) > 0) break;
      }
      V.o = P.hole + x; V.d = norm(v); surf(V.o, V.d, BIG); return;
    }
  }
  surf(o, d, BIG);
}

// ---------- light at a point ----------
V3 sunVis(const RenderCtx& C, V3 P, V3 Ng, float tm, V2 u, V3& dir) {   // irradiance on a plane facing the sun
  const FrameScene& S = *C.S; if (S.p.sun <= 0) return V3(0); dir = room::sunSample(u); if (dot(Ng, dir) <= 0) return V3(0); V3 o = P + Ng * EPS; V3 E = room::sunThrough(S.p, o, u); if (maxc(E) <= 0) return V3(0);
  if (sceneOcc(S, o, dir, 200, tm)) return V3(0); V3 L; float T = 1; C.disc.cross(S.p, o, dir, 200, L, T); return E * T; }
V3 windowE(const RenderCtx& C, V3 P, V3 Ng, V3 N, float tm, V2 u) {
  const FrameScene& S = *C.S; if (S.p.sky <= 0) return V3(0); auto w = room::windowSample(S.p, P, u); float c = dot(N, w.dir); if (c <= 0 || dot(Ng, w.dir) <= 0 || maxc(w.E) <= 0) return V3(0); V3 o = P + Ng * EPS; if (sceneOcc(S, o, w.dir, w.dist, tm)) return V3(0);
  V3 L; float T = 1; C.disc.cross(S.p, o, w.dir, w.dist, L, T); return w.E * (c * T); }
V3 discE(const RenderCtx& C, V3 P, V3 Ng, V3 N, float tm, V2 u) {
  if (!C.disc.on) return V3(0); const FrameScene& S = *C.S; V3 dir, E; float dist;
  if (S.p.ring > 0 && u.x < .5f) { V3 q = S.p.hole + S.p.n * (S.p.rs * 1.2f) + S.p.e1 * (2 * S.p.rs * fcos(TAU * u.y)) + S.p.e2 * (2 * S.p.rs * fsin(TAU * u.y)) - P; dist = len(q); dir = q / dist; float c = dot(N, dir); if (c <= 0 || dot(Ng, dir) <= 0 || sceneOcc(S, P + Ng * EPS, dir, dist * .97f, tm)) return V3(0); return V3(1.f, .74f, .42f) * (S.p.ring * 2 * 34 * c / (dist * dist + .5f)); }
  float two = 1; if (S.p.ring > 0) { u.x = (u.x - .5f) * 2; two = 2; } if (!C.disc.sample(S.p, P, u, dir, dist, E)) return V3(0); float c = dot(N, dir); if (c <= 0 || dot(Ng, dir) <= 0) return V3(0); V3 o = P + Ng * EPS; if (sceneOcc(S, o, dir, dist * .995f, tm)) return V3(0); return E * (c * two); }

V3 roomAmbient(const Params& P, V3 n) { float f = 0.5f + 0.5f * n.z, w = 0.5f + 0.5f * dot(n, norm(V3(-.3f, 1, .45f))); return V3(.55f, .52f, .48f) * (0.35f * P.room) * (0.4f + 0.6f * f) + V3(1.15f, 1.2f, 1.3f) * (P.sky * 0.75f * w * w); }
V3 discAmbient(const RenderCtx& C, V3 p, V3 n) { if (!C.disc.on) return V3(0); const Params& P = C.S->p; V3 v = P.hole - p; float d2 = len2(v) + sq(P.dout) * 0.3f; v = norm(v); return C.disc.meanL * (PI * P.dout * P.dout / d2 * std::max(0.f, dot(n, v) * 0.8f + 0.2f) * (0.25f + 0.75f * std::fabs(dot(v, P.n)))); }

// light that leaves a hit seen through one more ray
V3 cachedRadiance(const RenderCtx& C, const Surf& s, V3 d) {
  if (s.metal) return s.tint * room::radiance(C.S->p, s.P, refl(d, s.N), s.rough, true, C.S->p.cam.pos) + s.emit; return s.alb * (1 / PI) * (s.Esun + s.Esoft) + s.emit; }
V3 mirroredRadiance(const RenderCtx& C, const Surf& s, V3 d, float tm, V2 u) { // as above with a sharp shadow of the sun
  if (s.metal) return s.tint * room::radiance(C.S->p, s.P, refl(d, s.N), s.rough, true, C.S->p.cam.pos) + s.emit; V3 dir; V3 E = sunVis(C, s.P, s.Ng, tm, u, dir); return s.alb * (1 / PI) * (E * std::max(0.f, dot(s.N, dir)) + s.Esoft) + s.emit; }

// ---------- light cache: every patch gathers once, then light is passed around on the stored links ----------
void lightCache(const RenderCtx& C, FrameScene& S) {
  size_t N = S.v0.size(); S.Esun.assign(N, V3()); S.Esoft.assign(N, V3()); S.Ethru.assign(N, V3()); if (!C.q.gi) return; std::vector<u32> rp; for (u32 i = 0; i < N; i++) if (S.rep[i] == i && len2(S.n[i]) > .5f) rp.push_back(i);
  const int K = 20; size_t M = rp.size(); std::vector<u32> link(M * K, 0xffffffffu); std::vector<u8> lm(M * K, 0); std::vector<V3> base(M), sunE(M), cur(M), nxt(M); std::vector<u32> slot(N, 0); for (size_t i = 0; i < M; i++) slot[rp[i]] = u32(i); std::vector<V3> thr(M, V3()); std::vector<u8> vm(N, 255); for (size_t k = 0; k < S.mat.size(); k++) for (int c = 0; c < 3; c++) vm[S.idx[3 * k + c]] = S.mat[k];
#pragma omp parallel for schedule(dynamic, 64) num_threads(g_threads)
  for (size_t i = 0; i < M; i++) {
    u32 v = rp[i]; V3 P = (S.v0[v] + S.v1[v]) * .5f, n = S.n[v]; if (P.z < -2.2f && S.p.t < 7.4f) continue; Rng r(v * 7 + 1); V3 e, sE; float u0 = r.f(), u1 = r.f();
    for (int k = 0; k < 3; k++) { V3 dir; V3 E = sunVis(C, P, n, .5f, {fract(u0 + k / 3.f), fract(u1 + k * .618f)}, dir); sE += E * (std::max(0.f, dot(n, dir)) / 3); }
    if ((vm[v] == M_PORC || vm[v] == M_SUGAR) && S.p.sun > 0) { V3 a, b, tt; basis(n, a, b); const int Q = 14; V3 ab = vm[v] == M_SUGAR ? V3(1.6f, 1.75f, 2.0f) : V3(3.2f, 4.3f, 6.2f);   // light that comes through the thin wall
      for (int k = 0; k < Q; k++) { float ph = TAU * fract(u0 + k * .618034f), ra = .7f * std::sqrt((k + u1) / Q); V3 d = norm(-n + (a * fcos(ph) + b * fsin(ph)) * ra); Hit h; if (!S.bvh.closest(P - n * EPS, d, 1.7f, .5f, h) || S.mat[h.prim] != vm[v]) continue; const u32* t = &S.idx[3 * h.prim]; V3 g = norm(cross(S.v0[t[1]] - S.v0[t[0]], S.v0[t[2]] - S.v0[t[0]])); if (dot(g, d) < 0) g = -g; V3 dir; V3 E = sunVis(C, P - n * EPS + d * h.t, g, .5f, {fract(u0 + k * .755f), fract(u1 + k * .57f)}, dir); tt += E * vexp(ab * -h.t) * std::max(0.f, dot(g, dir)); } thr[i] = tt / float(Q); }
    for (int k = 0; k < 6; k++) e += windowE(C, P, n, n, .5f, {(k % 3 + fract(u0 + k * .37f)) / 3, (k / 3 + fract(u1 + k * .73f)) / 2}) / 6.f;
    if (C.disc.on) for (int k = 0; k < 3; k++) e += discE(C, P, n, n, .5f, {(k + u0) / 3, fract(u1 + k * .618f)}) / 3.f;
    for (int k = 0; k < K; k++) { V3 d = cosDir(n, {(k % 5 + r.f()) / 5, (k / 5 + r.f()) / 4}); Hit h; bool sp; V3 o = P + n * EPS;
      V3 L; float T = 1; if (sceneClosest(S, o, d, BIG, .5f, h, sp)) { if (sp) { e += V3(.5f) * (1.f / K); continue; } const u32* q = &S.idx[3 * h.prim]; u32 a = h.u > .5f ? q[1] : (h.v > .5f ? q[2] : q[0]); link[i * K + k] = slot[S.rep[a]]; lm[i * K + k] = S.mat[h.prim]; float ht = S.heat[a]; if (ht > 0) e += V3(1, .5f, .15f) * (ht * 5 * PI / K); }
      else { e += room::radiance(S.p, P, d, .1f, false, S.p.cam.pos) * (PI / K); if (C.disc.cross(S.p, o, d, BIG, L, T)) {} } }
    base[i] = e; sunE[i] = sE; cur[i] = e;
  }
  for (int it = 0; it < 3; it++) {
#pragma omp parallel for schedule(static) num_threads(g_threads)
    for (size_t i = 0; i < M; i++) { V3 e = base[i]; for (int k = 0; k < K; k++) { u32 l = link[i * K + k]; if (l != 0xffffffffu) e += matAverage(lm[i * K + k]) * (cur[l] + sunE[l]) * (1.f / K); } nxt[i] = e; }
    cur.swap(nxt);
  }
#pragma omp parallel for num_threads(g_threads)
  for (size_t i = 0; i < N; i++) { u32 r = S.rep[i]; if (S.rep[r] == r) { S.Esun[i] = sunE[slot[r]]; S.Esoft[i] = cur[slot[r]]; S.Ethru[i] = thr[slot[r]]; } }
  if (getenv("LCSTAT")) { V3 su[2], so[2], th[2]; double n[2] = {}, zero[2] = {}; for (size_t i = 0; i < M; i++) { u32 v = rp[i]; if (vm[v] != M_PORC) continue; V3 q = S.rest[v]; int k = len2(V3(q.x, q.y, 0)) < sq(4.6f) && q.z > 1.3f; if (S.n[v].z < .3f && !k) continue; su[k] += sunE[i]; so[k] += cur[i]; th[k] += thr[i]; n[k]++; zero[k] += maxc(sunE[i]) <= 0; } for (int k = 0; k < 2; k++) printf("  %s: %.0f patches, sun %.3f (%.0f%% dark), soft %.3f, through %.3f\n", k ? "cup" : "saucer top", n[k], su[k].y / n[k], 100 * zero[k] / n[k], so[k].y / n[k], th[k].y / n[k]); }
  if (getenv("LCSTAT")) { V3 su, so, s2, o2; double n = 0, m = 0; for (size_t i = 0; i < M; i++) { u32 v = rp[i]; if (vm[v] != M_WOOD || S.n[v].z < .7f) continue; su += sunE[i]; so += cur[i]; n++; } for (size_t i = 0; i < N; i++) if (vm[i] == M_WOOD && S.n[i].z > .7f) { s2 += S.Esun[i]; o2 += S.Esoft[i]; m++; } printf("  wood top: %.0f patches, sun %.3f soft %.3f; %.0f corners, sun %.3f soft %.3f\n", n, su.y / n, so.y / n, m, s2.y / m, o2.y / m); }
  std::vector<V3> a(N), b(N), t(N); std::vector<float> w(N);
  for (int it = 0; it < 3; it++) { for (size_t i = 0; i < N; i++) { a[i] = S.Esun[i]; b[i] = S.Esoft[i]; t[i] = S.Ethru[i]; w[i] = 1; } for (size_t k = 0; k < S.mat.size(); k++) { const u32* q = &S.idx[3 * k]; for (int c = 0; c < 3; c++) { u32 x = q[c], y = q[(c + 1) % 3]; a[x] += S.Esun[y]; b[x] += S.Esoft[y]; t[x] += S.Ethru[y]; w[x] += 1; } } for (size_t i = 0; i < N; i++) { S.Esun[i] = a[i] / w[i]; S.Esoft[i] = b[i] / w[i]; S.Ethru[i] = t[i] / w[i]; } }
}

// light that enters near the point, spreads in the body and leaves here; and light that comes through a thin wall
V3 sunBody(const RenderCtx& C, const Surf& s, float tm, Sampler& sm) {
  const FrameScene& S = *C.S; if (S.p.sun <= 0) return V3(0); V2 u = sm.u2(), q = sm.u2(); V3 dir;
  if (s.sss <= 0) { if (s.thin > .4f) { V3 E = sunVis(C, s.P + room::sunDir * .02f, room::sunDir, tm, u, dir); return E * (.30f + .45f * std::max(0.f, dot(s.N, dir))); } V3 E = sunVis(C, s.P, s.Ng, tm, u, dir); return E * std::max(0.f, dot(s.N, dir)); }
  float y = q.x, k = 1 - s.thin * .5f; V3 l = V3(1.35f, 1.f, .72f) * s.sss; int ch = std::min(int(q.y * 3), 2); float f = q.y * 3 - ch; float r = -flog(1 - y * .985f) * l[ch]; V3 p; float pdf = 0; for (int i = 0; i < 3; i++) { p[i] = fexp(-r / l[i]) / l[i]; pdf += p[i] / 3; } V3 w = p / pdf;
  V3 a, b; basis(s.Ng, a, b); V3 o = s.P + (a * fcos(f * TAU) + b * fsin(f * TAU)) * r; float up = r + .03f; Hit h; V3 P = s.P, n = s.N, g = s.Ng; if (r > .004f && S.bvh.closest(o + s.Ng * up, -s.Ng, 2 * up, tm, h) && S.mat[h.prim] == s.mat) { const u32* t = &S.idx[3 * h.prim]; P = o + s.Ng * (up - h.t); g = norm(cross(mix(S.v0[t[1]], S.v1[t[1]], tm) - mix(S.v0[t[0]], S.v1[t[0]], tm), mix(S.v0[t[2]], S.v1[t[2]], tm) - mix(S.v0[t[0]], S.v1[t[0]], tm))); if (dot(g, s.Ng) < 0) g = -g; n = norm(S.n[t[0]] * (1 - h.u - h.v) + S.n[t[1]] * h.u + S.n[t[2]] * h.v); if (dot(n, g) < 0) n = -n; n = norm(n + (s.N - s.Ng) * .5f); }
  V3 E = sunVis(C, P, g, tm, u, dir); return E * w * (std::max(0.f, dot(n, dir)) * k) + s.Ethru * s.thin;
}
}

// checks of the bending against the exact theory, used by tools/bhtest
bool probeHole(const RenderCtx& C, V3 o, V3 d) { View V; trace(C, o, d, .5f, .5f, V, false); return V.hole; }
V3 probeBend(const RenderCtx& C, V3 o, V3 d) { View V; trace(C, o, d, .5f, .5f, V, false); return V.d; }

struct Acc { V3 alb[2], sun[2], soft[2], spec[2], satin[2], fres, nrm, pos; float dep = 0, dep2 = 0, met = 0; };   // sums of one pixel
void renderFrame(RenderCtx& C, int w, int h, Buffers& B) {
  FrameScene& S = *const_cast<FrameScene*>(C.S); const int W = w, PH = h, ox = C.crop[0], oy = C.crop[1]; if (C.crop[2] > 0) { w = std::min(C.crop[2], W - ox); h = std::min(C.crop[3], PH - oy); } B.init(w, h); B.W = W; B.H = PH; B.cx = ox; B.cy = oy; C.disc.build(S.p, S.frame, C.cache); if (C.q.gi) C.steam.build(S.p); if (S.p.rs > 1e-4f) g_space.build(S, std::min(46.f, 6.f + 70 * S.p.rs)); else g_space.on = false; Timer t0; double c0 = cpuSec(); lightCache(C, S); C.tCache = t0.s(); C.cCache = cpuSec() - c0; const int spp = C.q.spp; const int TS = 16; int tx = (w + TS - 1) / TS, ty = (h + TS - 1) / TS; const bool gi = C.q.gi;
  freeThreads();
  const float calm = S.p.t < T_POP ? smooth(8.9f, 9.5f, S.p.t) : 0;   // when the boards have become thin fast threads, the light stored on them is enough
  auto sample = [&](int x, int y, int i, Acc& A) {
      x += ox; y += oy; Sampler sm(x, y, i, S.frame); int H = i & 1; V2 a = sm.u2(), l = diskMap(sm.u2()); V2 tj = sm.u2(); float tm = tj.x, jit = tj.y;
      Cam c; c.pos = mix(S.p0.cam.pos, S.p1.cam.pos, tm); c.f = norm(mix(S.p0.cam.f, S.p1.cam.f, tm)); c.r = norm(mix(S.p0.cam.r, S.p1.cam.r, tm)); c.u = norm(mix(S.p0.cam.u, S.p1.cam.u, tm)); const Cam& K = S.p.cam;
      float sx = ((x + a.x) / W * 2 - 1) * K.tw, sy = (1 - (y + a.y) / PH * 2) * K.th; V3 o = c.pos + (c.r * l.x + c.u * l.y) * K.ap; V3 f = c.pos + (c.f + c.r * sx + c.u * sy) * K.focus; V3 d = norm(f - o);
      View V; trace(C, o, d, tm, jit, V); V3 sp = V.L; float dist = 0; if (C.steam.on) { V3 L; float T = 1; C.steam.march(o, d, V.hit ? len(V.P - o) : 200.f, fract(jit * 7.31f + .3f), L, T); sp = sp * T + L; V.T *= T; }
      if (V.hole || !V.hit) { if (!V.hole) sp += V.T * room::radiance(S.p, V.o, V.d, 0.0f, true, K.pos); A.spec[H] += sp; A.pos += K.pos + d * 60; A.nrm += -K.f; A.dep += 1.f / 200; A.dep2 += sq(1.f / 200); return; }
      Surf s; surface(C, V, tm, true, s); dist = len(V.P - o);
      float cosv = std::max(1e-3f, -dot(s.Nc, V.d)); V3 T = V.T;
      if (!s.metal) {
        float F = s.F0 + (1 - s.F0) * p5(1 - cosv); V3 al = s.alb * T * (1 - F), E1, E2; const bool stored = gi && s.mat == M_WOOD && fract(jit * 5.31f + tm * 3.17f) < calm; E1 = stored ? s.Esun : sunBody(C, s, tm, sm);
        if (stored) E2 = s.Esoft; else if (gi && C.q.half && ((i >> 1) & 1)) { sm.u2(); if (C.disc.on) sm.u2(); sm.u2(); } else if (gi) {
          E2 = windowE(C, s.P, s.Ng, s.N, tm, sm.u2()); if (C.disc.on) E2 += discE(C, s.P, s.Ng, s.N, tm, sm.u2());
          V3 g = cosDir(s.N, sm.u2()); if (dot(g, s.Ng) > 0) { View W; W.o = s.P + s.Ng * EPS; W.d = g; if (sceneClosest(S, W.o, g, BIG, tm, W.h, W.sph)) { W.hit = true; W.P = W.o + g * W.h.t; Surf q; surface(C, W, tm, false, q); E2 += cachedRadiance(C, q, g) * PI; } else E2 += room::radiance(S.p, W.o, g, .08f, false, K.pos) * PI; }
        } else E2 = roomAmbient(S.p, s.N) + discAmbient(C, s.P, s.N);
        A.alb[H] += al; A.sun[H] += al * E1 * (1 / PI); A.soft[H] += al * E2 * (1 / PI);
      }
      // coat or metal: one mirrored ray, spread by the roughness; the sun as an analytic highlight
      if (s.metal || s.coat > 0) {
        float alp = std::max(s.rough * s.rough, .002f); V3 n = s.Nc; float wide = alp * 1.0f; V2 u = sm.u2();
        if (alp > .012f) { float ph = u.y * TAU, tn = alp * .55f * std::sqrt(u.x / std::max(1e-4f, 1 - u.x * .92f)); V3 a1, b1; basis(s.Nc, a1, b1); n = norm(s.Nc + (a1 * fcos(ph) + b1 * fsin(ph)) * tn); }
        auto refTrace = [&](V3 nn, float rough) { V3 r = refl(V.d, nn); if (dot(r, s.Ng) < 0.01f) r = norm(r + s.Ng * (0.02f - dot(r, s.Ng))); View W; if (s.metal || s.rough < .24f) trace(C, s.P + s.Ng * EPS, r, tm, jit, W); else { W.o = s.P + s.Ng * EPS; W.d = r; if (sceneClosest(S, W.o, r, BIG, tm, W.h, W.sph)) { W.hit = true; W.P = W.o + r * W.h.t; } float T1 = 1; C.disc.cross(S.p, W.o, r, W.hit ? W.h.t : BIG, W.L, T1); W.T = V3(T1); } V3 L = W.L; if (!W.hole) { if (W.hit) { Surf q; surface(C, W, tm, false, q); L += W.T * (gi ? (s.metal || s.rough < .24f ? mirroredRadiance(C, q, W.d, tm, u) : cachedRadiance(C, q, W.d)) : q.alb * (1 / PI) * (roomAmbient(S.p, q.N) + discAmbient(C, q.P, q.N)) + q.emit); } else L += W.T * room::radiance(S.p, W.o, W.d, rough, true, K.pos); } return L; };
        V3 F = s.metal ? s.tint + (V3(1) - s.tint) * p5(1 - cosv) : V3(s.F0 + (1 - s.F0) * p5(1 - cosv)); if (!s.metal && s.rough > .3f) F *= 1 - .5f * s.rough;
        V3 L = refTrace(n, wide) * F;
        auto glint = [&](V3 nn, float al2, V3 FF) { V3 dir; V3 hv = norm(room::sunDir - V.d); float nh = dot(nn, hv); if (nh < .6f || S.p.sun <= 0) return V3(0); float A = al2 * al2; float D = A / (PI * sq(nh * nh * (A - 1) + 1)); float nl = std::max(0.f, dot(nn, room::sunDir)), nv = std::max(.05f, -dot(nn, V.d)); float g = D / (4 * std::max(.1f, std::max(nl, nv))); if (g * maxc(FF) < 2e-3f || nl <= 0) return V3(0); V3 E = sunVis(C, s.P, s.Ng, tm, u, dir); float vh = std::max(0.f, -dot(V.d, hv)); return E * nl * (FF + (V3(1) - FF) * p5(1 - vh)) * std::min(g, 60.f); };
        L += glint(s.Nc, std::sqrt(alp * alp + sq(.018f)), s.metal ? s.tint : V3(s.F0));
        if (s.bub > 0) { float cb = std::max(.05f, -dot(s.bubble, V.d)); float fb = .05f + .5f * sq(sq(1 - cb)); L = L * (1 - fb) + refTrace(s.bubble, .01f) * fb + glint(s.bubble, .035f, V3(.06f)); }
        float m = maxc(L); if (m > 30) L *= 30 / m; if (!s.metal && s.rough > .24f) { A.satin[H] += T * L; A.fres += T * F; } else sp += T * L;
      }
      sp += T * s.emit; A.spec[H] += sp; A.nrm += s.N0; A.pos += s.P; A.dep += 1 / dist; A.dep2 += sq(1 / dist); A.met += s.metal;
  };
  const bool half = C.q.half; auto softN = [half](int n) { return half ? float((n / 2 + 1) / 2) : n * .5f; };   // samples of one half of the pixel that carry the soft light
  auto store = [&](size_t px, const Acc& A, int n) { float k = n < 2 ? 1.f : 2.f / n, q = 1.f / n, ks = n < 2 ? 1.f : 1 / softN(n); for (int H = 0; H < 2; H++) { B.alb[H][px] = pack(A.alb[H] * k); B.sun[H][px] = pack(A.sun[H] * k); B.soft[H][px] = pack(A.soft[H] * ks); B.spec[H][px] = pack(A.spec[H] * k); B.satin[H][px] = pack(A.satin[H] * k); } B.fres[px] = pack(A.fres * q); B.nrm[px] = pack(A.nrm * q); B.pos[px] = A.pos * q; B.dep[px] = A.dep * q; B.dep2[px] = A.dep2 * q; B.met[px] = u8(A.met * q * 255 + .5f); B.cnt[px] = u16(n); };
  // how far the two halves of a pixel lie apart, as the eye would see it after the filter
  auto rough = [](const V3* a, const V3* su, const V3* so, const V3* sp, const V3* sa) { V3 m = a[0] + a[1] + V3(4e-3f), es = (su[0] + su[1]) / m, eo = (so[0] + so[1]) / m; float v[2];
    for (int H = 0; H < 2; H++) { V3 q = a[H] * (es + eo) + (su[H] - a[H] * es) * .55f + (so[H] - a[H] * eo) * .22f + sp[H] + (sa[0] + sa[1]) * .5f + (sa[H] - (sa[0] + sa[1]) * .5f) * .4f; float l = std::max(0.f, lum(q)); v[H] = l / (l + .30f); } return sq(v[0] - v[1]) * .25f; };
  std::atomic<int> calmN{0}; const float calmTile = 1.2e-3f;
  // first an equal share for every pixel, then the rest of the budget goes where the two halves disagree
  const bool adapt = C.q.denoise && (spp >= 8 || C.q.half); const int n1 = C.q.half ? 4 : (adapt ? (spp * 2 / 3 + 1) / 2 * 2 : spp);
  g_short = false;
#pragma omp parallel for schedule(dynamic, 1) num_threads(g_allowed)
  for (int ti = 0; ti < tx * ty; ti++) { int X0 = (ti % tx) * TS, Y0 = (ti / tx) * TS; const int X1 = std::min(X0 + TS, w), Y1 = std::min(Y0 + TS, h); Acc T[TS * TS]; int n = n1;
    for (int i = 0; i < n; i++) { for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++) sample(x, y, i, T[(y - Y0) * TS + x - X0]);
      if (i == 1 && half) { float s = 0; int m = 0; for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++, m++) { const Acc& A = T[(y - Y0) * TS + x - X0]; s += rough(A.alb, A.sun, A.soft, A.spec, A.satin); } if (s < m * calmTile) { n = 2; calmN++; } } }   // empty black space, a blurred wall, a plain in the sun: two samples agree everywhere, no more are needed
    for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++) store(size_t(y) * w + x, T[(y - Y0) * TS + x - X0], n); }
  g_short = true; C.calm = double(calmN) / (tx * ty); if (!adapt) return;
  size_t N = size_t(w) * h; std::vector<float> e(N), e2(N);
#pragma omp parallel for num_threads(g_threads)
  for (size_t p = 0; p < N; p++) { V3 q[5][2]; const std::vector<H3>* src[5] = {B.alb, B.sun, B.soft, B.spec, B.satin}; for (int k = 0; k < 5; k++) for (int H = 0; H < 2; H++) q[k][H] = unpack(src[k][H][p]); e[p] = rough(q[0], q[1], q[2], q[3], q[4]); }
#pragma omp parallel for num_threads(g_threads)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float s = 0, k = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; float g = 1.f / (1 + i * i + j * j); s += g * e[size_t(Y) * w + X]; k += g; } e2[size_t(y) * w + x] = s / k; }
  auto more = [&](float v, float t) { return std::min(5.f, n1 * (v / t - 1) / 8); }; double lo = 1e-9, hi = 1; const double want = double(spp - n1) * N; std::vector<float> probe; for (size_t i = 0; i < N; i += 7) probe.push_back(e2[i]);
  for (int it = 0; it < 40; it++) { double t = std::sqrt(lo * hi), s = 0; for (float v : probe) { float m = more(v, float(t)); if (m > 0) s += std::ceil(m) * 8; } if (s * 7 > want) lo = t; else hi = t; } float thr = std::max(float(hi), 6e-6f);
  g_short = false;
#pragma omp parallel for schedule(dynamic, 1) num_threads(g_allowed)
  for (int ti = 0; ti < tx * ty; ti++) { int X0 = (ti % tx) * TS, Y0 = (ti / tx) * TS; for (int y = Y0; y < std::min(Y0 + TS, h); y++) for (int x = X0; x < std::min(X0 + TS, w); x++) { size_t p = size_t(y) * w + x; float m = more(e2[p], thr); if (m <= 0) continue; const int n0 = B.cnt[p], n2 = int(std::ceil(m)) * 8; Acc A; float k = n0 * .5f; for (int H = 0; H < 2; H++) { A.alb[H] = unpack(B.alb[H][p]) * k; A.sun[H] = unpack(B.sun[H][p]) * k; A.soft[H] = unpack(B.soft[H][p]) * softN(n0); A.spec[H] = unpack(B.spec[H][p]) * k; A.satin[H] = unpack(B.satin[H][p]) * k; } float q = float(n0); A.fres = unpack(B.fres[p]) * q; A.nrm = unpack(B.nrm[p]) * q; A.pos = B.pos[p] * q; A.dep = B.dep[p] * q; A.dep2 = B.dep2[p] * q; A.met = B.met[p] * q / 255;
      for (int i = 0; i < n2; i++) sample(x, y, n0 + i, A); store(p, A, n0 + n2); } }
  g_short = true;
}
