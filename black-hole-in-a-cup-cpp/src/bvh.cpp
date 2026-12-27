#include "bvh.h"
#include <atomic>
namespace {
struct alignas(16) BP { __m128 lo, hi; };   // id in the w of lo
struct BN2 { __m128 lo, hi; u32 left, right, first, count; };
inline float areaOf(__m128 lo, __m128 hi) { alignas(16) float e[4]; _mm_store_ps(e, _mm_max_ps(_mm_sub_ps(hi, lo), _mm_setzero_ps())); return e[0] * e[1] + e[1] * e[2] + e[2] * e[0]; }
constexpr int BINS = 16;
const __m128 PINF = _mm_set1_ps(1e15f), NINF = _mm_set1_ps(-1e15f);
struct Builder {
  std::vector<BP>& p; std::vector<BN2> n; std::atomic<u32> cnt{0}; u32 leafMax = 8;
  Builder(std::vector<BP>& q) : p(q) { n.resize(std::max<size_t>(2 * q.size() + 2, 4)); }
  void rec(u32 me, u32 first, u32 count, int depth) {
    BN2& N = n[me]; N.first = first; N.count = count; N.left = N.right = 0;
    __m128 lo = PINF, hi = NINF, clo = PINF, chi = NINF;
    for (u32 i = first; i < first + count; i++) { lo = _mm_min_ps(lo, p[i].lo); hi = _mm_max_ps(hi, p[i].hi); __m128 c = _mm_add_ps(p[i].lo, p[i].hi); clo = _mm_min_ps(clo, c); chi = _mm_max_ps(chi, c); }
    N.lo = lo; N.hi = hi;
    if (count <= 3) return;
    alignas(16) float cl[4], ch[4]; _mm_store_ps(cl, clo); _mm_store_ps(ch, chi);
    float best = 1e30f; int bax = -1, bsp = 0; float k[3];
    alignas(16) float kk[4] = {0, 0, 0, 0};
    for (int a = 0; a < 3; a++) { float e = ch[a] - cl[a]; k[a] = e > 1e-12f ? BINS * 0.9999f / e : 0; kk[a] = k[a]; }
    struct Bin { __m128 lo, hi; u32 n; } b[3][BINS];
    for (auto& r : b) for (auto& c : r) { c.lo = PINF; c.hi = NINF; c.n = 0; }
    __m128 vk = _mm_load_ps(kk), vz = _mm_set1_ps(BINS - 1.f);
    for (u32 i = first; i < first + count; i++) {
      __m128 c = _mm_mul_ps(_mm_sub_ps(_mm_add_ps(p[i].lo, p[i].hi), clo), vk); c = _mm_min_ps(_mm_max_ps(c, _mm_setzero_ps()), vz);
      alignas(16) int q[4]; _mm_store_si128((__m128i*)q, _mm_cvttps_epi32(c));
      for (int a = 0; a < 3; a++) { Bin& B = b[a][q[a]]; B.lo = _mm_min_ps(B.lo, p[i].lo); B.hi = _mm_max_ps(B.hi, p[i].hi); B.n++; }
    }
    for (int a = 0; a < 3; a++) if (k[a] > 0) {
      float ra[BINS]; u32 rn[BINS]; __m128 l = PINF, h = NINF; u32 c = 0;
      for (int i = BINS - 1; i > 0; i--) { l = _mm_min_ps(l, b[a][i].lo); h = _mm_max_ps(h, b[a][i].hi); c += b[a][i].n; ra[i] = c ? areaOf(l, h) : 0; rn[i] = c; }
      l = PINF; h = NINF; c = 0;
      for (int i = 0; i < BINS - 1; i++) { l = _mm_min_ps(l, b[a][i].lo); h = _mm_max_ps(h, b[a][i].hi); c += b[a][i].n; if (!c || !rn[i + 1]) continue; float cost = areaOf(l, h) * ((c + 3) >> 2) + ra[i + 1] * ((rn[i + 1] + 3) >> 2); if (cost < best) { best = cost; bax = a; bsp = i; } }
    }
    float A = areaOf(lo, hi);
    if (count <= leafMax && (bax < 0 || best + 0.6f * A >= A * ((count + 3) >> 2))) return;
    u32 mid;
    if (bax < 0) mid = first + count / 2;
    else {
      u32 i = first, j = first + count;
      while (i < j) { alignas(16) float c[4]; _mm_store_ps(c, _mm_mul_ps(_mm_sub_ps(_mm_add_ps(p[i].lo, p[i].hi), clo), vk)); int q = std::min(std::max(int(c[bax]), 0), BINS - 1); if (q <= bsp) i++; else std::swap(p[i], p[--j]); }
      mid = i; if (mid == first || mid == first + count) mid = first + count / 2;
    }
    u32 l = cnt.fetch_add(2); N.left = l; N.right = l + 1; N.count = 0;
    u32 nl = mid - first, nr = count - nl;
    if (count > 6000 && depth < 24) {
#pragma omp task firstprivate(l, first, nl, depth)
      rec(l, first, nl, depth + 1);
#pragma omp task firstprivate(l, mid, nr, depth)
      rec(l + 1, mid, nr, depth + 1);
#pragma omp taskwait
    } else { rec(l, first, nl, depth + 1); rec(l + 1, mid, nr, depth + 1); }
  }
  void run() { cnt = 1; u32 N = u32(p.size());
#pragma omp parallel num_threads(g_threads)
#pragma omp single
    rec(0, 0, N, 0); }
};
constexpr u32 LEAF = 0x80000000u, NONE = 0xffffffffu;
inline u32 pid(const BP& b) { alignas(16) float f[4]; _mm_store_ps(f, b.lo); u32 i; memcpy(&i, &f[3], 4); return i; }
inline __m128 pk(V3 a, u32 id) { float w; memcpy(&w, &id, 4); return _mm_set_ps(w, a.z, a.y, a.x); }
}

// collapse the binary tree to eight wide nodes; leafFn writes a block and returns its boxes at both shutter ends
template <class LeafFn> static void collapse(Builder& B, BVH& out, LeafFn leaf) {
  struct R { Box3 a, b; };
  std::function<R(u32, u32)> go = [&](u32 bn, u32 me) -> R {
    u32 kid[8]; int k = 0; 
    if (B.n[bn].count) { kid[k++] = bn; }
    else { kid[k++] = B.n[bn].left; kid[k++] = B.n[bn].right;
      while (k < 8) { int b = -1; float ba = -1; for (int i = 0; i < k; i++) if (!B.n[kid[i]].count) { float a = areaOf(B.n[kid[i]].lo, B.n[kid[i]].hi); if (a > ba) { ba = a; b = i; } } if (b < 0) break; u32 q = kid[b]; kid[b] = B.n[q].left; kid[k++] = B.n[q].right; } }
    R all; u32 ch[8]; R rr[8];
    for (int i = 0; i < k; i++) {
      if (B.n[kid[i]].count) { Box3 a, b; u32 bl = leaf(B.n[kid[i]].first, B.n[kid[i]].count, a, b); ch[i] = LEAF | bl; rr[i] = {a, b}; }
      else { u32 id = u32(out.nodes.size()); out.nodes.emplace_back(); if (out.motion) out.nodesM.emplace_back(); ch[i] = id; rr[i] = go(kid[i], id); }
      all.a.add(rr[i].a); all.b.add(rr[i].b);
    }
    Node8& N = out.nodes[me];
    for (int i = 0; i < 8; i++) {
      if (i < k) { for (int c = 0; c < 3; c++) { float pad = 1e-5f * (1 + std::fabs(rr[i].a.lo[c])); N.b[c][i] = rr[i].a.lo[c] - pad; N.b[c + 3][i] = rr[i].a.hi[c] + pad; if (out.motion) { out.nodesM[me].d[c][i] = rr[i].b.lo[c] - rr[i].a.lo[c]; out.nodesM[me].d[c + 3][i] = rr[i].b.hi[c] - rr[i].a.hi[c]; } } N.child[i] = ch[i]; }
      else { for (int c = 0; c < 3; c++) { N.b[c][i] = 1e15f; N.b[c + 3][i] = -1e15f; if (out.motion) out.nodesM[me].d[c][i] = out.nodesM[me].d[c + 3][i] = 0; } N.child[i] = NONE; }
    }
    return all;
  };
  out.nodes.emplace_back(); if (out.motion) out.nodesM.emplace_back();
  R r = go(0, 0); out.box = r.a; out.box.add(r.b);
}

void BVH::buildTris(const V3* p0, const V3* p1, const u32* idx, u32 nt, bool mo) {
  nodes.clear(); nodesM.clear(); tri.clear(); triM.clear(); sph.clear(); motion = mo; spheres = false; empty = nt == 0; if (!nt) return;
  std::vector<BP> bp(nt);
#pragma omp parallel for num_threads(g_threads)
  for (u32 i = 0; i < nt; i++) { Box3 b; for (int k = 0; k < 3; k++) { b.add(p0[idx[3 * i + k]]); if (mo) b.add(p1[idx[3 * i + k]]); } bp[i].lo = pk(b.lo, i); bp[i].hi = pk(b.hi, 0); }
  Builder B(bp); B.run();
  nodes.reserve(nt / 12 + 16); tri.reserve(nt / 4 + 16); if (mo) { nodesM.reserve(nt / 12 + 16); triM.reserve(nt / 4 + 16); }
  collapse(B, *this, [&](u32 f, u32 c, Box3& a, Box3& b) -> u32 {
    TriBlock T; TriBlockM M; memset(&T, 0, sizeof T); memset(&M, 0, sizeof M); for (auto& x : T.id) x = NONE;
    for (u32 i = 0; i < c; i++) { u32 id = pid(bp[f + i]); const u32* q = idx + 3 * id; V3 A = p0[q[0]], e1 = p0[q[1]] - A, e2 = p0[q[2]] - A; for (int k = 0; k < 3; k++) { a.add(p0[q[k]]); T.v0[k][i] = A[k]; T.e1[k][i] = e1[k]; T.e2[k][i] = e2[k]; } T.id[i] = id;
      if (mo) { V3 A1 = p1[q[0]], f1 = p1[q[1]] - A1, f2 = p1[q[2]] - A1; for (int k = 0; k < 3; k++) { b.add(p1[q[k]]); M.v0[k][i] = A1[k] - A[k]; M.e1[k][i] = f1[k] - e1[k]; M.e2[k][i] = f2[k] - e2[k]; } } }
    if (!mo) b = a;
    tri.push_back(T); if (mo) triM.push_back(M); return u32(tri.size() - 1);
  });
}
void BVH::buildSpheres(const Sphere* s, u32 n) {
  nodes.clear(); nodesM.clear(); tri.clear(); triM.clear(); sph.clear(); motion = true; spheres = true; empty = n == 0; if (!n) return;
  std::vector<BP> bp(n);
  for (u32 i = 0; i < n; i++) { V3 r(s[i].r); bp[i].lo = pk(vmin(s[i].c0, s[i].c1) - r, i); bp[i].hi = pk(vmax(s[i].c0, s[i].c1) + r, 0); }
  Builder B(bp); B.run();
  collapse(B, *this, [&](u32 f, u32 c, Box3& a, Box3& b) -> u32 {
    SphBlock T; memset(&T, 0, sizeof T); for (auto& x : T.id) x = NONE;
    for (u32 i = 0; i < c; i++) { u32 id = pid(bp[f + i]); const Sphere& q = s[id]; V3 r(q.r); a.add(q.c0 - r); a.add(q.c0 + r); b.add(q.c1 - r); b.add(q.c1 + r); for (int k = 0; k < 3; k++) { T.c[k][i] = q.c0[k]; T.d[k][i] = q.c1[k] - q.c0[k]; } T.r[i] = q.r; T.id[i] = id; }
    sph.push_back(T); return u32(sph.size() - 1);
  });
}

template <bool M, bool SPH, bool ANY> static bool trav(const BVH& B, V3 o, V3 d, float tmax, float time, Hit& h) {
  auto inv = [](float v) { return 1.0f / (std::fabs(v) < 1e-9f ? std::copysign(1e-9f, v) : v); };
  const float ix = inv(d.x), iy = inv(d.y), iz = inv(d.z);
  const __m256 vix = _mm256_set1_ps(ix), viy = _mm256_set1_ps(iy), viz = _mm256_set1_ps(iz);
  const __m256 ox = _mm256_set1_ps(o.x * ix), oy = _mm256_set1_ps(o.y * iy), oz = _mm256_set1_ps(o.z * iz);
  const int nx = ix < 0 ? 3 : 0, ny = iy < 0 ? 4 : 1, nz = iz < 0 ? 5 : 2, fx = 3 - nx, fy = 5 - ny, fz = 7 - nz;
  const __m256 vt = _mm256_set1_ps(time), zero = _mm256_setzero_ps();
  __m256 vmaxt = _mm256_set1_ps(tmax);
  struct E { u32 c; float t; } st[160]; int sp = 0; u32 cur = 0; bool found = false; float best = tmax;
  const Node8* nodes = B.nodes.data(); const Node8M* nm = B.nodesM.data();
  for (;;) {
    if (!(cur & LEAF)) {
      const Node8& n = nodes[cur];
      auto pl = [&](int i) { __m256 v = _mm256_load_ps(n.b[i]); if constexpr (M) v = _mm256_fmadd_ps(_mm256_load_ps(nm[cur].d[i]), vt, v); return v; };
      __m256 t0 = _mm256_max_ps(_mm256_max_ps(_mm256_fmsub_ps(pl(nx), vix, ox), _mm256_fmsub_ps(pl(ny), viy, oy)), _mm256_max_ps(_mm256_fmsub_ps(pl(nz), viz, oz), zero));
      __m256 t1 = _mm256_min_ps(_mm256_min_ps(_mm256_fmsub_ps(pl(fx), vix, ox), _mm256_fmsub_ps(pl(fy), viy, oy)), _mm256_min_ps(_mm256_fmsub_ps(pl(fz), viz, oz), vmaxt));
      u32 m = u32(_mm256_movemask_ps(_mm256_cmp_ps(t0, t1, _CMP_LE_OQ)));
      if (m) {
        if (!(m & (m - 1))) { cur = n.child[_tzcnt_u32(m)]; continue; }
        if constexpr (ANY) { cur = n.child[_tzcnt_u32(m)]; m &= m - 1; while (m) { st[sp++] = {n.child[_tzcnt_u32(m)], 0}; m &= m - 1; } continue; }
        else {
          alignas(32) float tn[8]; _mm256_store_ps(tn, t0); int b0 = sp;
          while (m) { int i = _tzcnt_u32(m); m &= m - 1; E e{n.child[i], tn[i]}; int k = sp++; while (k > b0 && st[k - 1].t < e.t) { st[k] = st[k - 1]; k--; } st[k] = e; }
          cur = st[--sp].c; continue;
        }
      }
    } else {
      u32 bi = cur & ~LEAF;
      if constexpr (!SPH) {
        const TriBlock& T = B.tri[bi]; const TriBlockM* Q = M ? &B.triM[bi] : nullptr;
        auto L = [&](const float* a, const float* b) { __m256 v = _mm256_load_ps(a); if constexpr (M) v = _mm256_fmadd_ps(_mm256_load_ps(b), vt, v); return v; };
        __m256 ax = L(T.v0[0], M ? Q->v0[0] : nullptr), ay = L(T.v0[1], M ? Q->v0[1] : nullptr), az = L(T.v0[2], M ? Q->v0[2] : nullptr);
        __m256 e1x = L(T.e1[0], M ? Q->e1[0] : nullptr), e1y = L(T.e1[1], M ? Q->e1[1] : nullptr), e1z = L(T.e1[2], M ? Q->e1[2] : nullptr);
        __m256 e2x = L(T.e2[0], M ? Q->e2[0] : nullptr), e2y = L(T.e2[1], M ? Q->e2[1] : nullptr), e2z = L(T.e2[2], M ? Q->e2[2] : nullptr);
        __m256 dx = _mm256_set1_ps(d.x), dy = _mm256_set1_ps(d.y), dz = _mm256_set1_ps(d.z);
        __m256 px = _mm256_fmsub_ps(dy, e2z, _mm256_mul_ps(dz, e2y)), py = _mm256_fmsub_ps(dz, e2x, _mm256_mul_ps(dx, e2z)), pz = _mm256_fmsub_ps(dx, e2y, _mm256_mul_ps(dy, e2x));
        __m256 det = _mm256_fmadd_ps(e1x, px, _mm256_fmadd_ps(e1y, py, _mm256_mul_ps(e1z, pz)));
        __m256 idet = _mm256_div_ps(_mm256_set1_ps(1.f), det);
        __m256 tx = _mm256_sub_ps(_mm256_set1_ps(o.x), ax), ty = _mm256_sub_ps(_mm256_set1_ps(o.y), ay), tz = _mm256_sub_ps(_mm256_set1_ps(o.z), az);
        __m256 u = _mm256_mul_ps(_mm256_fmadd_ps(tx, px, _mm256_fmadd_ps(ty, py, _mm256_mul_ps(tz, pz))), idet);
        __m256 qx = _mm256_fmsub_ps(ty, e1z, _mm256_mul_ps(tz, e1y)), qy = _mm256_fmsub_ps(tz, e1x, _mm256_mul_ps(tx, e1z)), qz = _mm256_fmsub_ps(tx, e1y, _mm256_mul_ps(ty, e1x));
        __m256 v = _mm256_mul_ps(_mm256_fmadd_ps(dx, qx, _mm256_fmadd_ps(dy, qy, _mm256_mul_ps(dz, qz))), idet);
        __m256 t = _mm256_mul_ps(_mm256_fmadd_ps(e2x, qx, _mm256_fmadd_ps(e2y, qy, _mm256_mul_ps(e2z, qz))), idet);
        const __m256 ep = _mm256_set1_ps(-2e-5f), one = _mm256_set1_ps(1.00004f);
        __m256 m = _mm256_and_ps(_mm256_and_ps(_mm256_cmp_ps(u, ep, _CMP_GE_OQ), _mm256_cmp_ps(v, ep, _CMP_GE_OQ)), _mm256_and_ps(_mm256_cmp_ps(_mm256_add_ps(u, v), one, _CMP_LE_OQ), _mm256_and_ps(_mm256_cmp_ps(t, zero, _CMP_GT_OQ), _mm256_cmp_ps(t, vmaxt, _CMP_LT_OQ))));
        u32 k = u32(_mm256_movemask_ps(m));
        if (k) {
          if constexpr (ANY) return true;
          alignas(32) float tt[8], uu[8], vv[8]; _mm256_store_ps(tt, t); _mm256_store_ps(uu, u); _mm256_store_ps(vv, v);
          while (k) { int i = _tzcnt_u32(k); k &= k - 1; if (tt[i] < best && T.id[i] != NONE) { best = tt[i]; h.t = tt[i]; h.u = uu[i]; h.v = vv[i]; h.prim = T.id[i]; found = true; } }
          vmaxt = _mm256_set1_ps(best);
        }
      } else {
        const SphBlock& T = B.sph[bi];
        auto C = [&](int k) { return _mm256_fmadd_ps(_mm256_load_ps(T.d[k]), vt, _mm256_load_ps(T.c[k])); };
        __m256 cx = _mm256_sub_ps(C(0), _mm256_set1_ps(o.x)), cy = _mm256_sub_ps(C(1), _mm256_set1_ps(o.y)), cz = _mm256_sub_ps(C(2), _mm256_set1_ps(o.z));
        float dd = dot(d, d), idd = 1 / dd; __m256 dx = _mm256_set1_ps(d.x), dy = _mm256_set1_ps(d.y), dz = _mm256_set1_ps(d.z);
        __m256 tc = _mm256_mul_ps(_mm256_fmadd_ps(cx, dx, _mm256_fmadd_ps(cy, dy, _mm256_mul_ps(cz, dz))), _mm256_set1_ps(idd));
        __m256 qx = _mm256_fnmadd_ps(tc, dx, cx), qy = _mm256_fnmadd_ps(tc, dy, cy), qz = _mm256_fnmadd_ps(tc, dz, cz);
        __m256 q2 = _mm256_fmadd_ps(qx, qx, _mm256_fmadd_ps(qy, qy, _mm256_mul_ps(qz, qz))), r = _mm256_load_ps(T.r);
        __m256 s = _mm256_fmsub_ps(r, r, q2); __m256 th = _mm256_mul_ps(_mm256_sqrt_ps(_mm256_max_ps(s, zero)), _mm256_set1_ps(std::sqrt(idd)));
        __m256 t = _mm256_sub_ps(tc, th);
        __m256 m = _mm256_and_ps(_mm256_cmp_ps(s, zero, _CMP_GT_OQ), _mm256_and_ps(_mm256_cmp_ps(t, zero, _CMP_GT_OQ), _mm256_cmp_ps(t, vmaxt, _CMP_LT_OQ)));
        u32 k = u32(_mm256_movemask_ps(m));
        if (k) { if constexpr (ANY) return true; alignas(32) float tt[8]; _mm256_store_ps(tt, t); while (k) { int i = _tzcnt_u32(k); k &= k - 1; if (tt[i] < best && T.id[i] != NONE) { best = tt[i]; h.t = tt[i]; h.prim = T.id[i]; found = true; } } vmaxt = _mm256_set1_ps(best); }
      }
    }
    // pop
    for (;;) { if (!sp) return found; E e = st[--sp]; if (e.t < best) { cur = e.c; break; } }
  }
}
bool BVH::closest(V3 o, V3 d, float tmax, float time, Hit& h) const {
  if (empty) return false;
  if (spheres) return trav<true, true, false>(*this, o, d, tmax, time, h);
  return motion ? trav<true, false, false>(*this, o, d, tmax, time, h) : trav<false, false, false>(*this, o, d, tmax, time, h);
}
bool BVH::occluded(V3 o, V3 d, float tmax, float time) const {
  if (empty) return false; Hit h;
  if (spheres) return trav<true, true, true>(*this, o, d, tmax, time, h);
  return motion ? trav<true, false, true>(*this, o, d, tmax, time, h) : trav<false, false, true>(*this, o, d, tmax, time, h);
}
