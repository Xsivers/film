#include "geo.h"
Models g_models;
void Mesh::append(const Mesh& m) {
  u32 b = u32(p.size()); p.insert(p.end(), m.p.begin(), m.p.end()); n.insert(n.end(), m.n.begin(), m.n.end()); r.insert(r.end(), m.r.begin(), m.r.end()); tag.insert(tag.end(), m.tag.begin(), m.tag.end());
  for (u32 i : m.idx) idx.push_back(i + b);
}
void Mesh::centre() { V3 s; for (auto& q : p) s += q; c = p.empty() ? V3() : s / float(p.size()); }

void Mesh::makeRep(float cell) {  // one vertex for every small patch of similar direction
  size_t N = p.size(); rep.resize(N); size_t T = 1; while (T < N * 2) T <<= 1; std::vector<u32> h(T, 0xffffffffu); std::vector<u64> key(T);
  for (size_t i = 0; i < N; i++) { V3 q = p[i] / cell; int a = std::fabs(n[i].x) > std::fabs(n[i].y) ? (std::fabs(n[i].x) > std::fabs(n[i].z) ? 0 : 2) : (std::fabs(n[i].y) > std::fabs(n[i].z) ? 1 : 2); int o = a * 2 + (n[i][a] > 0);
    u64 k = (u64(int(std::floor(q.x)) + 100000) * 262144 + u64(int(std::floor(q.y)) + 100000)) * 262144 + u64(int(std::floor(q.z)) + 100000); k = k * 8 + o; size_t s = (k * 0x9E3779B97F4A7C15ull >> 20) & (T - 1); while (h[s] != 0xffffffffu && key[s] != k) s = (s + 1) & (T - 1); if (h[s] == 0xffffffffu) { h[s] = u32(i); key[s] = k; } rep[i] = h[s]; }
  // of a broken piece the patch is lit where it is farthest from the crack, not in the shadow of its neighbour
  bool cut = false; for (u8 t : tag) cut |= t == 1; if (!cut) return;
  std::vector<u8> far(N, 9); for (size_t i = 0; i < N; i++) if (tag[i] == 1) far[i] = 0; for (int it = 1; it < 6; it++) for (size_t t = 0; t < idx.size(); t += 3) { u8 m = std::min({far[idx[t]], far[idx[t + 1]], far[idx[t + 2]]}); for (int c = 0; c < 3; c++) far[idx[t + c]] = std::min<int>(far[idx[t + c]], m + 1); }
  std::vector<u32> best(N, 0xffffffffu); for (size_t i = 0; i < N; i++) { u32& b = best[rep[i]]; if (b == 0xffffffffu || far[i] > far[b]) b = u32(i); } for (size_t i = 0; i < N; i++) rep[i] = best[rep[i]];
}
Mesh polygonize(const Sdf& f, V3 lo, V3 hi, float h) {
  int nx = int((hi.x - lo.x) / h) + 2, ny = int((hi.y - lo.y) / h) + 2, nz = int((hi.z - lo.z) / h) + 2; const int B = 8;
  std::vector<float> v(size_t(nx) * ny * nz, 1e3f);
  auto at = [&](int i, int j, int k) { return (size_t(k) * ny + j) * nx + i; };
  auto P = [&](float i, float j, float k) { return lo + V3(i, j, k) * h; };
  int bx = (nx + B - 1) / B, by = (ny + B - 1) / B, bz = (nz + B - 1) / B;
#pragma omp parallel for schedule(dynamic, 4) num_threads(g_threads)
  for (int b = 0; b < bx * by * bz; b++) {
    int I = b % bx, J = (b / bx) % by, K = b / (bx * by);
    float d = f(P((I + .5f) * B - .5f, (J + .5f) * B - .5f, (K + .5f) * B - .5f));
    bool skip = std::fabs(d) > h * B * 0.95f + h;
    for (int k = K * B; k < std::min((K + 1) * B, nz); k++) for (int j = J * B; j < std::min((J + 1) * B, ny); j++) for (int i = I * B; i < std::min((I + 1) * B, nx); i++) v[at(i, j, k)] = skip ? std::copysign(1e3f, d) : f(P(float(i), float(j), float(k)));
  }
  std::vector<int> id(v.size(), -1); Mesh m;
  for (int k = 0; k < nz - 1; k++) for (int j = 0; j < ny - 1; j++) for (int i = 0; i < nx - 1; i++) {
    float c[8]; int s = 0; for (int q = 0; q < 8; q++) { c[q] = v[at(i + (q & 1), j + ((q >> 1) & 1), k + (q >> 2))]; s += c[q] < 0; }
    if (s == 0 || s == 8) continue;
    V3 a; int n = 0;
    static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (auto& e : E) if ((c[e[0]] < 0) != (c[e[1]] < 0)) { float t = c[e[0]] / (c[e[0]] - c[e[1]]); V3 A(float(e[0] & 1), float((e[0] >> 1) & 1), float(e[0] >> 2)), Z(float(e[1] & 1), float((e[1] >> 1) & 1), float(e[1] >> 2)); a += mix(A, Z, t); n++; }
    a = a / float(n); id[at(i, j, k)] = int(m.p.size()); m.p.push_back(P(i + a.x, j + a.y, k + a.z));
  }
  auto quad = [&](int a, int b, int c, int d, bool flip) { if (a < 0 || b < 0 || c < 0 || d < 0) return; if (flip) std::swap(b, d); u32 q[6] = {u32(a), u32(b), u32(c), u32(a), u32(c), u32(d)}; m.idx.insert(m.idx.end(), q, q + 6); };
  for (int k = 1; k < nz - 1; k++) for (int j = 1; j < ny - 1; j++) for (int i = 1; i < nx - 1; i++) {
    bool s = v[at(i, j, k)] < 0;
    if (s != (v[at(i + 1, j, k)] < 0)) quad(id[at(i, j - 1, k - 1)], id[at(i, j, k - 1)], id[at(i, j, k)], id[at(i, j - 1, k)], !s);
    if (s != (v[at(i, j + 1, k)] < 0)) quad(id[at(i - 1, j, k - 1)], id[at(i - 1, j, k)], id[at(i, j, k)], id[at(i, j, k - 1)], !s);
    if (s != (v[at(i, j, k + 1)] < 0)) quad(id[at(i - 1, j - 1, k)], id[at(i, j - 1, k)], id[at(i, j, k)], id[at(i - 1, j, k)], !s);
  }
  size_t N = m.p.size(); m.n.resize(N); m.tag.assign(N, 0);
#pragma omp parallel for schedule(dynamic, 1024) num_threads(g_threads)
  for (size_t q = 0; q < N; q++) {
    V3 p = m.p[q]; const float e = h * 0.35f; V3 g;
    for (int it = 0; it < 4; it++) {
      float d = f(p); g = V3(f(p + V3(e, 0, 0)) - f(p - V3(e, 0, 0)), f(p + V3(0, e, 0)) - f(p - V3(0, e, 0)), f(p + V3(0, 0, e)) - f(p - V3(0, 0, e))) / (2 * e);
      float g2 = std::max(len2(g), 0.05f); V3 st = g * (d / g2); float l = len(st); if (l > h * 0.5f) st = st * (h * 0.5f / l); if (it < 3) p = p - st;
    }
    m.p[q] = p; m.n[q] = norm(g);
  }
  m.r = m.p; m.centre(); return m;
}

// ---------- 2D profiles ----------
struct Prof { std::vector<V2> p; std::vector<float> w; };
static Prof curve(std::initializer_list<std::array<float, 3>> pts, int sub) {  // Catmull-Rom through (x, y, half thickness)
  std::vector<std::array<float, 3>> k(pts); Prof o; int n = int(k.size());
  for (int i = 0; i < n - 1; i++) for (int s = 0; s < sub; s++) {
    float t = float(s) / sub; auto &a = k[std::max(i - 1, 0)], &b = k[i], &c = k[i + 1], &d = k[std::min(i + 2, n - 1)]; std::array<float, 3> q;
    for (int j = 0; j < 3; j++) q[j] = 0.5f * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t * t * t);
    o.p.push_back({q[0], q[1]}); o.w.push_back(q[2]);
  }
  o.p.push_back({k[n - 1][0], k[n - 1][1]}); o.w.push_back(k[n - 1][2]); return o;
}
static float distProf(const Prof& c, V2 q, float* wOut = nullptr, float* tOut = nullptr) {
  float best = 1e9f;
  for (size_t i = 0; i + 1 < c.p.size(); i++) { V2 a = c.p[i], e = c.p[i + 1] - a, d = q - a; float t = sat(dot(d, e) / std::max(dot(e, e), 1e-12f)); float r = len(d - e * t), w = mix(c.w[i], c.w[i + 1], t); if (wOut) { if (r - w < best) { best = r - w; *wOut = w; if (tOut) *tOut = (i + t) / (c.p.size() - 1); } } else best = std::min(best, r - w); }
  return best;
}
static float rawDist(const Prof& c, V2 q, float& t, float& w) { float best = 1e9f; for (size_t i = 0; i + 1 < c.p.size(); i++) { V2 a = c.p[i], e = c.p[i + 1] - a, d = q - a; float s = sat(dot(d, e) / std::max(dot(e, e), 1e-12f)); float r = len(d - e * s); if (r < best) { best = r; t = (i + s) / (c.p.size() - 1); w = mix(c.w[i], c.w[i + 1], s); } } return best; }
struct Table2 { float x0, y0, h; int nx, ny; std::vector<float> v;
  void build(const std::function<float(V2)>& f, float X0, float Y0, float X1, float Y1, float H) { x0 = X0; y0 = Y0; h = H; nx = int((X1 - X0) / H) + 2; ny = int((Y1 - Y0) / H) + 2; v.resize(size_t(nx) * ny);
#pragma omp parallel for num_threads(g_threads)
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) v[size_t(j) * nx + i] = f({x0 + i * h, y0 + j * h}); }
  float operator()(float x, float y) const { float a = clampf((x - x0) / h, 0, nx - 1.001f), b = clampf((y - y0) / h, 0, ny - 1.001f); int i = int(a), j = int(b); a -= i; b -= j; const float* q = &v[size_t(j) * nx + i]; return mix(mix(q[0], q[1], a), mix(q[nx], q[nx + 1], a), b); } };
static Table2 tCup, tSaucer, tCupIn; static Prof pCupWall, pSaucer;
static const Prof& handleProf() { static Prof h = curve({{3.55f, 5.55f, .27f}, {4.35f, 5.86f, .245f}, {5.35f, 6.0f, .22f}, {6.25f, 5.55f, .21f}, {6.55f, 4.6f, .205f}, {6.15f, 3.55f, .21f}, {5.25f, 2.72f, .215f}, {4.3f, 2.25f, .24f}, {3.4f, 2.05f, .28f}}, 8); return h; }

static void initProfiles() {
  // wall of the cup as a mid line with half thickness; z from the foot of the cup
  pCupWall = curve({{0, .62f, .17f}, {1.2f, .62f, .17f}, {2.2f, .68f, .175f}, {2.95f, .98f, .165f}, {3.42f, 1.6f, .15f}, {3.75f, 2.5f, .135f}, {3.95f, 3.5f, .122f}, {4.08f, 4.6f, .11f}, {4.18f, 5.6f, .10f}, {4.29f, 6.3f, .093f}, {4.33f, 6.51f, .088f}}, 10);
  Prof foot = curve({{2.28f, .60f, .16f}, {2.32f, .35f, .13f}, {2.36f, .12f, .12f}}, 4);
  tCup.build([=](V2 q) { return smin(distProf(pCupWall, q), distProf(foot, q), 0.28f); }, 0, -0.6f, 5.4f, 7.4f, 0.02f);
  tCupIn.build([=](V2 q) { float t, w; return rawDist(pCupWall, q, t, w); }, 0, -0.6f, 5.4f, 7.4f, 0.02f);
  pSaucer = curve({{0, .30f, .115f}, {1.6f, .30f, .115f}, {2.55f, .30f, .115f}, {2.86f, .36f, .12f}, {3.25f, .47f, .125f}, {4.2f, .58f, .12f}, {5.4f, .86f, .11f}, {6.4f, 1.22f, .10f}, {7.15f, 1.52f, .095f}, {7.5f, 1.60f, .09f}}, 10);
  Prof sf = curve({{3.7f, .5f, .13f}, {3.74f, .28f, .12f}, {3.78f, .11f, .11f}}, 4);
  tSaucer.build([=](V2 q) { return smin(distProf(pSaucer, q), distProf(sf, q), 0.22f); }, 0, -0.5f, 8.4f, 2.6f, 0.02f);
}
float cupInnerR(float zw) {  // zw in table coordinates
  float z = zw - dim::saucerTop, best = 0; const Prof& c = pCupWall;
  for (size_t i = 0; i + 1 < c.p.size(); i++) if (c.p[i].y <= z && c.p[i + 1].y >= z && c.p[i + 1].y > c.p[i].y) { float t = (z - c.p[i].y) / (c.p[i + 1].y - c.p[i].y); best = std::max(best, mix(c.p[i].x - c.w[i], c.p[i + 1].x - c.w[i + 1], t)); }
  return best;
}
float saucerH(float r) { const Prof& c = pSaucer; for (size_t i = 0; i + 1 < c.p.size(); i++) if (c.p[i].x <= r && c.p[i + 1].x >= r) { float t = (r - c.p[i].x) / std::max(c.p[i + 1].x - c.p[i].x, 1e-6f); return mix(c.p[i].y + c.w[i], c.p[i + 1].y + c.w[i + 1], t); } return 1.6f; }

static float sdCup(V3 q) {  // q.z from the table
  V3 p = q - V3(0, 0, dim::saucerTop); float r = std::sqrt(p.x * p.x + p.y * p.y); float d = tCup(r, p.z);
  // handle on the right, turned a little to the viewer
  const float ha = -0.20f; float c = std::cos(ha), s = std::sin(ha); float u = p.x * c + p.y * s, v = -p.x * s + p.y * c;
  if (u > 2.6f && std::fabs(v) < 1.6f) {
    float t, w; float a = rawDist(handleProf(), {u, p.z}, t, w); float e = std::fabs(t - 0.5f) * 2; float b = 0.40f + 0.16f * e * e * e;  // wider where it meets the body
    float k = std::sqrt(sq(a / w) + sq(v / b)); float h = (k - 1) * w;
    float t2, w2; float in = rawDist(pCupWall, {r, p.z}, t2, w2); (void)in;
    // keep the handle out of the bowl
    float inner = r - (cupInnerR(q.z) + w2);
    h = std::max(h, -inner - 0.02f);
    d = smin(d, h, 0.34f);
  }
  return d;
}
static float sdSaucer(V3 p) { float r = std::sqrt(p.x * p.x + p.y * p.y); return tSaucer(r, p.z); }
static float sdRoundBox(V3 p, V3 b, float r) { V3 q(std::fabs(p.x) - b.x + r, std::fabs(p.y) - b.y + r, std::fabs(p.z) - b.z + r); return len(vmax(q, V3(0))) + std::min(maxc(q), 0.f) - r; }
static float sdSugar(V3 p, int seed) {
  float d = sdRoundBox(p, V3(.78f, .78f, .78f), .13f);
  if (d > 0.25f) return d;
  V3 o(seed * 7.3f, seed * 3.1f, 0); d += 0.045f * noise(p * 2.3f + o) + 0.02f * noise(p * 6.f + o);
  u32 id; float c = cell(p * 11.f + o, id); d += (c - 0.5f) * 0.026f;   // crystals
  return d;
}
static float sdBiscuit(V3 p) {
  // a butter biscuit with a scalloped edge, small holes and a baked, uneven top
  float bx = 2.15f, by = 1.55f; float lx = p.x, ly = p.y;
  float teethX = 0.07f * std::cos(lx * TAU / 0.538f), teethY = 0.07f * std::cos(ly * TAU / 0.517f);
  float ax = std::fabs(lx) - bx - (std::fabs(ly) < by ? teethY : 0.07f), ay = std::fabs(ly) - by - (std::fabs(lx) < bx ? teethX : 0.07f);
  float d2 = std::sqrt(sq(std::max(ax + .22f, 0.f)) + sq(std::max(ay + .22f, 0.f))) + std::min(std::max(ax, ay) + .22f, 0.f) - .22f;
  float h = 0.30f + 0.022f * noise(V3(lx, ly, 3) * 0.9f) - 0.03f * smooth(-0.9f, 0.f, d2);
  float dz = std::fabs(p.z) - h; float d = smax(d2, dz, 0.16f);
  if (d < 0.3f) {
    // frame groove and pin holes
    float g = std::fabs(d2 + 0.42f); d += 0.045f * std::exp(-sq(g / 0.055f)) * (p.z > 0 ? 1 : 0);
    if (p.z > 0) { float hx = lx / 0.62f, hy = ly / 0.62f; float fx = hx - std::round(hx), fy = hy - std::round(hy); if (std::fabs(std::round(hx)) <= 2 && std::fabs(std::round(hy)) <= 1) d += 0.11f * std::exp(-(fx * fx + fy * fy) * sq(0.62f / 0.075f)); }
    d += 0.012f * noise(p * 5.f) + 0.009f * noise(p * 13.f) ;
    u32 id; float c = cell(p * 6.5f, id); if (h01(id) > 0.72f) d += 0.03f * std::exp(-sq(c / 0.22f));  // little pores
  }
  return d;
}

static Mesh plank(int i, float x0, float x1, float y0, float y1, float step) {
  // cross section: worn, uneven edges; top at z = 0
  Mesh m; const float th = 2.6f; float w = x1 - x0; std::vector<V2> cs; int nt = std::max(8, int(w / step));
  float r0 = 0.16f + 0.08f * rnd1(i, 1), r1 = 0.16f + 0.08f * rnd1(i, 2);
  for (int k = 0; k <= 3; k++) cs.push_back({x0, -th + (th - r0) * k / 3.f});
  for (int k = 1; k <= 6; k++) { float a = PI / 2 * k / 6; cs.push_back({x0 + r0 - r0 * std::cos(a), -r0 + r0 * std::sin(a)}); }
  for (int k = 1; k < nt; k++) cs.push_back({mix(x0 + r0, x1 - r1, float(k) / nt), 0});
  for (int k = 0; k <= 6; k++) { float a = PI / 2 * (1 - k / 6.f); cs.push_back({x1 - r1 + r1 * std::cos(a), -r1 + r1 * std::sin(a)}); }
  for (int k = 1; k <= 3; k++) cs.push_back({x1, -r1 - (th - r1) * k / 3.f});
  for (int k = 1; k < 6; k++) cs.push_back({mix(x1, x0, k / 6.f), -th});
  int nc = int(cs.size()), nl = int((y1 - y0) / step);
  for (int j = 0; j <= nl; j++) for (int c = 0; c < nc; c++) {
    float y = mix(y0, y1, float(j) / nl); V2 q = cs[c]; float edge = std::min(q.x - x0, x1 - q.x); float dz = 0;
    if (q.y > -0.4f) { dz = 0.035f * noise(V3(q.x * .13f, y * .05f, i * 3.7f)) - 0.04f * smooth(0.9f, 0.f, edge) * (0.5f + 0.5f * noise(V3(q.x * .5f, y * .35f, i * 9.1f + 4))); }
    m.p.push_back({q.x, y, q.y + dz});
  }
  for (int j = 0; j < nl; j++) for (int c = 0; c < nc; c++) { u32 a = j * nc + c, b = j * nc + (c + 1) % nc, d = a + nc, e = b + nc; u32 q[6] = {a, e, b, a, d, e}; m.idx.insert(m.idx.end(), q, q + 6); }
  for (int e = 0; e < 2; e++) { V3 s; for (int c = 0; c < nc; c++) s += m.p[e * nl * nc + c]; u32 ce = u32(m.p.size()); m.p.push_back(s / float(nc)); for (int c = 0; c < nc; c++) { u32 a = e * nl * nc + c, b = e * nl * nc + (c + 1) % nc; if (e) m.idx.insert(m.idx.end(), {ce, a, b}); else m.idx.insert(m.idx.end(), {ce, b, a}); } }
  m.n.assign(m.p.size(), V3());
  for (size_t t = 0; t < m.idx.size(); t += 3) { V3 g = cross(m.p[m.idx[t + 1]] - m.p[m.idx[t]], m.p[m.idx[t + 2]] - m.p[m.idx[t]]); for (int k = 0; k < 3; k++) m.n[m.idx[t + k]] += g; }
  for (auto& q : m.n) q = norm(q);
  m.r = m.p; for (auto& q : m.r) q.z = q.z; m.tag.assign(m.p.size(), 0); m.centre(); return m;
}

// ---------- spoon ----------
static void spoonSection(float s, float& w, float& t, float& D, float& lift) {
  // s from the tip of the bowl; half width, half thickness, depth of the bowl. Every profile runs over into the next without a kink
  const float SM = 2.15f, SN = 4.75f; float c = .5f + .5f * std::cos(PI * lin(SM, SN, s)); float hw = 0.205f + 0.035f * smooth(5.5f, 9.f, s) + 0.22f * smooth(SPOON_L - 2.7f, SPOON_L - 0.8f, s), ht = 0.165f - 0.03f * smooth(SPOON_L - 2.7f, SPOON_L - 0.6f, s); lift = 0;
  if (s < SM) { float u = std::sqrt(std::max(0.f, 1 - sq(1 - s / SM))); w = 1.40f * std::pow(u, .94f); D = .60f * u * (.35f + .65f * u); } else { w = hw + (1.40f - hw) * std::pow(c, 1.12f); D = .60f * std::pow(.5f + .5f * std::cos(PI * lin(SM, 4.35f, s)), 1.2f); }
  t = mix(.052f, ht, smooth(3.3f, 5.0f, s));
  float end = std::sqrt(std::max(0.f, 1 - sq(lin(SPOON_L - 0.55f, SPOON_L, s)))); hw *= end; ht *= std::sqrt(end);
  if (s > SN) { w = hw; t = ht; }
}
void sweepSpoon(const SpoonLine& l, std::vector<V3>& p, std::vector<V3>& r, std::vector<u32>* idx, float) {
  int n = int(l.c.size()); const int M = 56; p.resize(size_t(n) * M); r.resize(p.size());
  for (int i = 0; i < n; i++) {
    V3 T = norm(l.c[std::min(i + 1, n - 1)] - l.c[std::max(i - 1, 0)]); V3 U = norm(l.up[i] - T * dot(l.up[i], T)), S = cross(T, U);
    float w, t, D, lift; spoonSection(l.s[i], w, t, D, lift); float k = l.thin.empty() ? 1 : l.thin[i];
    for (int j = 0; j < M; j++) {
      float a = TAU * j / M, c = std::cos(a), s = std::sin(a); float cc = std::copysign(std::pow(std::fabs(c), 0.95f), c), ss = std::copysign(std::pow(std::fabs(s), 0.92f), s);
      float x = w * cc, y = t * ss - D * (1 - cc * cc) * (1 - .18f * cc * cc);
      p[i * M + j] = l.c[i] + (S * x + U * y) * k; r[i * M + j] = V3(l.s[i], x, y);
    }
  }
  if (idx) { idx->clear(); for (int i = 0; i < n - 1; i++) for (int j = 0; j < M; j++) { u32 a = i * M + j, b = i * M + (j + 1) % M, c = a + M, d = b + M; u32 q[6] = {a, b, d, a, d, c}; idx->insert(idx->end(), q, q + 6); } }
}

// ---------- the knot: an elastic rod with contact, pulled at both ends ----------
std::vector<V3> relaxKnot(float L, float rad, float target, int iters, float tail) {
  const int N = 260; std::vector<V3> x(N), v(N); float ds = L / (N - 1);
  // long trefoil as a start
  std::vector<V3> c; for (int i = 0; i <= 4000; i++) { float t = -2.35f + 4.7f * i / 4000.f; float t2 = t * t; float X = t * t2 - 3 * t, Y = t2 * t2 - 4 * t2, Z = t2 * t2 * t / 5 - 2 * t; c.push_back(V3(X, Y * 0.62f, Z * 0.55f)); }
  // resample to equal length
  std::vector<float> a(c.size(), 0.f); for (size_t i = 1; i < c.size(); i++) a[i] = a[i - 1] + len(c[i] - c[i - 1]); float sc = L / a.back();
  size_t j = 0; for (int i = 0; i < N; i++) { float s = a.back() * i / (N - 1); while (j + 2 < c.size() && a[j + 1] < s) j++; float t = (s - a[j]) / std::max(a[j + 1] - a[j], 1e-9f); x[i] = mix(c[j], c[j + 1], t) * sc; }
  V3 e0 = x[0], e1 = x[N - 1]; int gap = int(2.6f * rad / ds) + 2;
  for (int it = 0; it < iters; it++) {
    float f = sat(it / (iters * 0.75f)); f = f * f * (3 - 2 * f);
    V3 g0 = mix(e0, V3(-target, 0, 0), f), g1 = mix(e1, V3(target, 0, 0), f);
    std::vector<V3> y = x;
    for (int i = 1; i < N - 1; i++) { V3 b = (x[i - 1] + x[i + 1]) * 0.5f - x[i]; y[i] += b * 0.45f; }           // bending, first order
    for (int i = 2; i < N - 2; i++) { V3 b = (x[i - 2] + x[i + 2]) * 0.5f - x[i]; y[i] += b * 0.10f; }
    for (auto& q : y) q.z *= 0.9995f;
    y[0] = g0; y[N - 1] = g1; int nt = std::max(2, int(tail / ds) + 1);   // straight ends of the given length
    auto ends = [&]() { for (int i = 0; i < nt; i++) { y[i] = mix(y[i], g0 + V3(ds * i, 0, 0), f); y[N - 1 - i] = mix(y[N - 1 - i], g1 - V3(ds * i, 0, 0), f); } }; ends();
    for (int k = 0; k < 14; k++) {
      for (int i = 0; i < N; i++) for (int m = i + gap; m < N; m++) { V3 d = y[m] - y[i]; float l2 = len2(d); if (l2 < sq(2 * rad) && l2 > 1e-10f) { float l = std::sqrt(l2); V3 q = d * ((2 * rad - l) / l * 0.5f); y[i] -= q; y[m] += q; } }
      for (int s = 0; s < 6; s++) for (int i = 0; i < N - 1; i++) { V3 d = y[i + 1] - y[i]; float l = len(d); V3 q = d * ((l - ds) / l * 0.5f); if (i > 0) y[i] += q; if (i + 1 < N - 1) y[i + 1] -= q; }
      ends();
    }
    x = y;
  }
  for (int s = 0; s < 6; s++) { auto y = x; for (int i = 1; i < N - 1; i++) y[i] = (x[i - 1] + x[i] * 2 + x[i + 1]) * 0.25f; x = y; }
  return x;
}

// ---------- broken bodies: Voronoi cells with uneven borders, cut out of the solid ----------
static std::vector<Mesh> shatter(const Mesh& whole, const Sdf& body, int count, float wob, float h, int seed) {
  Rng R(seed); std::vector<V3> site; size_t N = whole.p.size(); std::vector<float> dist(N, 1e9f); size_t cur = R.next() % N;
  for (int k = 0; k < count; k++) { V3 c = whole.p[cur]; site.push_back(c); float best = -1; size_t bi = 0; for (size_t i = 0; i < N; i++) { dist[i] = std::min(dist[i], len2(whole.p[i] - c)); } for (int t = 0; t < 14; t++) { size_t i = R.next() % N; float s = dist[i] * (t < 4 ? 1.f : .55f); if (s > best) { best = s; bi = i; } } cur = bi; }
  auto warp = [=](V3 p) { V3 o(seed * 1.7f, 0, 0); return p + noiseV(p * .85f + o) * wob + noiseV(p * 3.7f + o) * (wob * .22f); };
  std::vector<Box3> box(count); for (size_t i = 0; i < N; i++) { V3 q = warp(whole.p[i]); int b = 0; float bd = 1e9f; for (int k = 0; k < count; k++) { float d = len2(q - site[k]); if (d < bd) { bd = d; b = k; } } box[b].add(whole.p[i]); }
  std::vector<Mesh> out;
  for (int k = 0; k < count; k++) { if (box[k].hi.x < box[k].lo.x) continue; std::vector<std::pair<V3, V3>> pl; for (int j = 0; j < count; j++) if (j != k && len(site[j] - site[k]) < 7) pl.push_back({(site[j] + site[k]) * .5f, norm(site[j] - site[k])});
    auto cellF = [&](V3 p) { V3 q = warp(p); float d = -1e9f; for (auto& e : pl) d = std::max(d, dot(q - e.first, e.second)); return d * .85f + .002f; };
    Mesh m = polygonize([&](V3 p) { float b = body(p); return b > .6f ? b : std::max(b, cellF(p)); }, box[k].lo - V3(.32f), box[k].hi + V3(.32f), h); if (m.idx.size() < 60) continue;
    for (size_t i = 0; i < m.p.size(); i++) m.tag[i] = cellF(m.p[i]) > body(m.p[i]) - h * .12f; out.push_back(m); }
  return out;
}
// a piece of a plank: borders along the grain wander, ends are splintered
static Mesh boardPiece(int id, int pl, float xa, float xb, int k, int nk, float ya, float yb, float step) {
  Mesh m; const float th = 2.4f; float w = xb - xa; auto border = [&](int q, float y) { if (q == 0) return xa; if (q == nk) return xb; return xa + w * q / nk + .55f * noise(V3(y * .10f, pl * 3.1f, q * 7.7f)) + .10f * noise(V3(y * .9f, pl * 3.1f, q * 7.7f)); };
  auto endY = [&](float y, float x) { return y + 1.7f * noise(V3(x * 1.1f, y, 1)) + 1.1f * noise(V3(x * 4.3f, y, 2)) + .4f * noise(V3(x * 11.f, y, 3)); };
  int nt = std::max(6, int(w / nk / step * 1.3f)), nl = std::max(6, int((yb - ya) / step)); std::vector<V2> cs; // u across 0..1, z
  for (int i = 0; i <= nt; i++) cs.push_back({float(i) / nt, 0}); for (int i = 1; i <= 3; i++) cs.push_back({1, -th * i / 3}); for (int i = 1; i <= 4; i++) cs.push_back({1 - i / 4.f, -th}); for (int i = 1; i < 3; i++) cs.push_back({0, -th + th * i / 3}); int nc = int(cs.size());
  auto P = [&](float v, V2 c) { float ym = mix(ya, yb, v), x = mix(border(k, ym), border(k + 1, ym), c.x); float tz = -c.y / th; float y = mix(endY(ya, x + tz * .7f), endY(yb, x + tz * .7f), v); x = mix(border(k, y), border(k + 1, y), c.x); x += .12f * tz * noise(V3(x * 2, y * .4f, id)); return V3(x, y, c.y); };
  for (int j = 0; j <= nl; j++) for (int c = 0; c < nc; c++) { m.p.push_back(P(float(j) / nl, cs[c])); m.tag.push_back(c <= nt ? 0 : 1); }
  for (int j = 0; j < nl; j++) for (int c = 0; c < nc; c++) { u32 a = j * nc + c, b = j * nc + (c + 1) % nc, d = a + nc, e = b + nc; u32 q[6] = {a, e, b, a, d, e}; m.idx.insert(m.idx.end(), q, q + 6); }
  for (int e = 0; e < 2; e++) { u32 b0 = u32(m.p.size()); V3 s; for (int c = 0; c < nc; c++) { V3 q = m.p[e * nl * nc + c]; m.p.push_back(q); m.tag.push_back(1); s += q; } u32 ce = u32(m.p.size()); m.p.push_back(s / float(nc)); m.tag.push_back(1); for (int c = 0; c < nc; c++) { u32 a = b0 + c, b = b0 + (c + 1) % nc; if (e) m.idx.insert(m.idx.end(), {ce, a, b}); else m.idx.insert(m.idx.end(), {ce, b, a}); } }
  m.n.assign(m.p.size(), V3()); for (size_t t = 0; t < m.idx.size(); t += 3) { V3 g = cross(m.p[m.idx[t + 1]] - m.p[m.idx[t]], m.p[m.idx[t + 2]] - m.p[m.idx[t]]); for (int q = 0; q < 3; q++) m.n[m.idx[t + q]] += g; } for (auto& q : m.n) q = norm(q); m.r = m.p; m.centre(); return m;
}

// ---------- cache ----------
static void wr(FILE* f, const Mesh& m) { auto W = [&](auto& v) { u32 n = u32(v.size()); fwrite(&n, 4, 1, f); fwrite(v.data(), sizeof(v[0]), n, f); }; W(m.p); W(m.n); W(m.r); W(m.idx); W(m.tag); fwrite(&m.c, sizeof(V3), 1, f); }
static bool rd(FILE* f, Mesh& m) { bool ok = true; auto R = [&](auto& v) { u32 n = 0; ok &= fread(&n, 4, 1, f) == 1; if (n > 50000000) { ok = false; return; } v.resize(n); ok &= fread(v.data(), sizeof(v[0]), n, f) == n; }; R(m.p); R(m.n); R(m.r); R(m.idx); R(m.tag); ok &= fread(&m.c, sizeof(V3), 1, f) == 1; return ok; }

static void finishModels() {
  Models& M = g_models; for (auto& t : M.saucer.tag) t = 2; for (auto& m : M.saucerShards) for (auto& t : m.tag) if (t == 0) t = 2;
  auto turnOut = [](Mesh& m) { for (size_t t = 0; t + 2 < m.idx.size(); t += 3) std::swap(m.idx[t + 1], m.idx[t + 2]); for (auto& q : m.n) q = -q; };   // the boards are built inside out: without this their stored light is that of the inside, black
  for (int i = 0; i < M.planks; i++) turnOut(M.plank[i]); for (auto& m : M.boards) turnOut(m);
  M.cup.makeRep(.16f); M.saucer.makeRep(.18f); M.sugarA.makeRep(.16f); M.sugarB.makeRep(.16f); M.biscuit.makeRep(.16f); for (int i = 0; i < M.planks; i++) M.plank[i].makeRep(1.1f);
  for (auto* l : {&M.cupShards, &M.saucerShards, &M.biscuitShards}) for (auto& m : *l) m.makeRep(.2f);
  for (auto& m : M.boards) m.makeRep(1.3f);
}
constexpr u32 GEO_VERSION = 6;
void initModels(const std::string& dir, int detail) {
  initProfiles(); Models& M = g_models; std::string fn = dir + "/geo" + std::to_string(detail) + ".bin"; Timer tm;
  auto io = [&](FILE* f, bool write) { bool ok = true; auto one = [&](Mesh& m) { if (write) wr(f, m); else ok = ok && rd(f, m); };
    one(M.cup); one(M.saucer); one(M.sugarA); one(M.sugarB); one(M.biscuit); int n = M.planks; if (write) fwrite(&n, 4, 1, f); else { ok = ok && fread(&n, 4, 1, f) == 1; M.planks = n; } for (int i = 0; i < M.planks && ok; i++) one(M.plank[i]);
    for (auto* l : {&M.cupShards, &M.saucerShards, &M.biscuitShards, &M.boards}) { u32 k = u32(l->size()); if (write) fwrite(&k, 4, 1, f); else { ok = ok && fread(&k, 4, 1, f) == 1; if (ok) l->resize(k); } if (ok) for (auto& m : *l) one(m); }
    u32 k = u32(M.knot.size()); if (write) { fwrite(&k, 4, 1, f); fwrite(M.knot.data(), 12, k, f); } else { ok = ok && fread(&k, 4, 1, f) == 1; if (ok) { M.knot.resize(k); ok = fread(M.knot.data(), 12, k, f) == k; } } return ok; };
  if (FILE* f = fopen(fn.c_str(), "rb")) { u32 v = 0; bool ok = fread(&v, 4, 1, f) == 1 && v == GEO_VERSION && io(f, false); fclose(f); if (ok) { finishModels(); return; } M = Models(); }
  float k = detail == 0 ? 2.2f : 1.f;
  M.cup = polygonize(sdCup, {-4.8f, -4.8f, .2f}, {7.2f, 4.8f, 7.4f}, 0.066f * k);
  M.saucer = polygonize(sdSaucer, {-7.9f, -7.9f, -.2f}, {7.9f, 7.9f, 2.f}, 0.080f * k);
  M.sugarA = polygonize([](V3 p) { return sdSugar(p, 1); }, V3(-1), V3(1), 0.036f * k); M.sugarB = polygonize([](V3 p) { return sdSugar(p, 2); }, V3(-1), V3(1), 0.036f * k);
  M.biscuit = polygonize(sdBiscuit, {-2.5f, -1.9f, -.5f}, {2.5f, 1.9f, .5f}, 0.042f * k);
  // planks run away from the viewer
  float x = -62; int i = 0; while (x < 60 && i < 12) { float w = 9.2f + 4.2f * rnd1(i, 77); M.plank[i] = plank(i, x + 0.10f, x + w - 0.10f, -60, 74, 0.55f * k); x += w; i++; } M.planks = i;
  M.knot = relaxKnot(10.5f, 0.235f, 2.9f, 900, 0.f); { for (auto& q : M.knot) q = q * 1.5f; int m = int(M.knot.size() * (1 - KNOT_L / (10.5f * 1.5f)) / 2); M.knot = std::vector<V3>(M.knot.begin() + m, M.knot.end() - m); }   // tied tight, then opened a little, so that the crossings are seen
  M.cupShards = shatter(M.cup, sdCup, detail ? 52 : 20, .42f, .072f * k, 3); M.saucerShards = shatter(M.saucer, sdSaucer, detail ? 44 : 18, .5f, .085f * k, 5); M.biscuitShards = shatter(M.biscuit, sdBiscuit, 13, .35f, .06f * k, 8);
  { int id = 0; Rng R(19); float X = -62; for (int p = 0; p < M.planks; p++) { float w = 9.2f + 4.2f * rnd1(p, 77); int nk = 3; for (int q = 0; q < nk; q++) { float y = -60; while (y < 73) { float ln = R.f(15, 34), y1 = y + ln > 64 ? 74 : y + ln; float mx = X + w * (q + .5f) / nk, my = .5f * (y + y1), far = std::sqrt(mx * mx + my * my); M.boards.push_back(boardPiece(id++, p, X, X + w, q, nk, y, y1, (far < 30 ? .62f : 1.3f) * k)); y = y1; } } X += w; } }
  if (FILE* f = fopen(fn.c_str(), "wb")) { u32 v = GEO_VERSION; fwrite(&v, 4, 1, f); io(f, true); fclose(f); }
  finishModels(); printf("models built in %.1f s: cup %zu saucer %zu sugar %zu biscuit %zu tris\n", tm.s(), M.cup.idx.size() / 3, M.saucer.idx.size() / 3, M.sugarA.idx.size() / 3, M.biscuit.idx.size() / 3); size_t a = 0, b = 0, c = 0; for (auto& m : M.cupShards) a += m.idx.size() / 3; for (auto& m : M.saucerShards) b += m.idx.size() / 3; for (auto& m : M.boards) c += m.idx.size() / 3; printf("shards: cup %zu (%zu tris) saucer %zu (%zu) boards %zu (%zu)\n", M.cupShards.size(), a, M.saucerShards.size(), b, M.boards.size(), c);
}
