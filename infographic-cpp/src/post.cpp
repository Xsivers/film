#include "post.h"
#include "planet.h"
static inline float curve(float x) { // плёночная кривая (по Uchimura): мягкая тень, прямая середина, плавное плечо
    x = max(0.f, x); constexpr float P = 1.0f, a = 1.06f, m = .20f, l = .30f, c = 1.16f, l0 = (P - m) * l / a, S0 = m + l0, S1 = m + a * l0, C2 = a * P / (P - S1); float w0 = 1 - sstep(0.f, m, x), w2 = x < m + l0 ? 0.f : 1.f, w1 = 1 - w0 - w2; float T = m * std::pow(x / m, c), S = P - (P - S1) * std::exp(-C2 * (x - S0) / P), L = m + a * (x - m); return T * w0 + L * w1 + S * w2; }
void bloom(Film& f, float strength, float) {
    int W = f.W, H = f.H; struct L { int w, h; vector<F3> c; }; vector<L> p; p.push_back({W, H, {}}); const vector<F3>* src = &f.c; int w = W, h = H;
    for (int l = 0; l < 7 && w > 8 && h > 8; l++) { int nw = (w + 1) / 2, nh = (h + 1) / 2; L q{nw, nh, vector<F3>(size_t(nw) * nh)}; parallelFor(nh, [&](int y) { static const float k[6] = {1 / 32.f, 5 / 32.f, 10 / 32.f, 10 / 32.f, 5 / 32.f, 1 / 32.f}; for (int x = 0; x < nw; x++) { F3 s(0.f); for (int j = 0; j < 6; j++) { int yy = clampT(2 * y - 2 + j, 0, h - 1); const F3* r = &(*src)[size_t(yy) * w]; F3 q(0.f); for (int i = 0; i < 6; i++) q += r[clampT(2 * x - 2 + i, 0, w - 1)] * k[i]; s += q * k[j]; } q.c[size_t(y) * nw + x] = s; } }); p.push_back(std::move(q)); src = &p.back().c; w = nw; h = nh; }
    int n = p.size(); for (int l = n - 1; l > 1; l--) { L &a = p[l], &b = p[l - 1]; parallelFor(b.h, [&](int y) { for (int x = 0; x < b.w; x++) { float u = clampT((x + .5f) / 2 - .5f, 0.f, a.w - 1.001f), v = clampT((y + .5f) / 2 - .5f, 0.f, a.h - 1.001f); int i = int(u), j = int(v); float s = u - i, t = v - j; const F3* q = &a.c[size_t(j) * a.w + i]; F3 c = (q[0] * (1 - s) + q[1] * s) * (1 - t) + (q[a.w] * (1 - s) + q[a.w + 1] * s) * t; F3& d = b.c[size_t(y) * b.w + x]; d = d * 0.42f + c * 0.58f; } }); }
    L& a = p[1]; parallelFor(H, [&](int y) { for (int x = 0; x < W; x++) { float u = clampT((x + .5f) / 2 - .5f, 0.f, a.w - 1.001f), v = clampT((y + .5f) / 2 - .5f, 0.f, a.h - 1.001f); int i = int(u), j = int(v); float s = u - i, t = v - j; const F3* q = &a.c[size_t(j) * a.w + i]; F3 c = (q[0] * (1 - s) + q[1] * s) * (1 - t) + (q[a.w] * (1 - s) + q[a.w + 1] * s) * t; F3& d = f.at(x, y); d = d * (1 - strength) + c * strength; } });
}
void tonemap(const Film& f, const Ctx& c, vector<u8>& out) {
    int W = f.W, H = f.H; Film l(W, H); parallelFor(H, [&](int y) { for (int x = 0; x < W; x++) { F3 v = f.c[size_t(y) * W + x] * c.exposure * c.wb; F3 a{curve(v.x), curve(v.y), curve(v.z)}; float L = lum(v), k = L > 1e-6f ? curve(L) / L : 0; F3 b = v * k; F3 o = mix(a, F3(min(b.x, 1.f), min(b.y, 1.f), min(b.z, 1.f)), 0.30f); float g = lum(o); l.at(x, y) = maxv(F3(g) + (o - F3(g)) * c.sat, 0.f); } });
    overlayText(l, c); out.resize(size_t(W) * H * 3);
    parallelFor(H, [&](int y) { for (int x = 0; x < W; x++) { F3 v = l.at(x, y); u32 h = hash3(x, y, c.f + 77); float g = (u2f(h) + u2f(hashu(h)) - 1) * 0.5f; u8* o = &out[(size_t(y) * W + x) * 3]; for (int i = 0; i < 3; i++) { float s = lin2srgb(sat(v[i])); s += g * 0.012f * (0.35f + 1.3f * s * (1 - s)) ; o[i] = u8(clampT(s * 255 + 0.5f + (u2f(hash2(h, i)) - 0.5f) * 0.8f, 0.f, 255.f)); } } });
}
static void drawText(Film& l, Font& f, const string& s, float cx, float cy, float em, F3 col, float alpha, float shadow, bool left, bool tabular = false) { // cy — середина высоты строки
    TextLine t(f, s, tabular); float x0 = left ? cx : cx - t.width * em * 0.5f, base = cy + 0.36f * em; int X0 = max(0, int(x0 - em * 0.4f)), X1 = min(l.W - 1, int(x0 + t.width * em + em * 0.4f)), Y0 = max(0, int(base - 1.2f * em)), Y1 = min(l.H - 1, int(base + 0.5f * em));
    for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) { float u = (x + 0.5f - x0) / em, v = (base - y - 0.5f) / em, d = t.dist(u, v) * em, a = sat(0.5f - d) * alpha; F3& p = l.at(x, y); float d2 = t.dist(u - 0.0f, v + 0.03f), sh = std::exp(-sq(max(0.f, d2) / 0.10f)) * shadow * alpha; p = mix(p, F3(0.01f, 0.012f, 0.02f), sh); p = mix(p, col, a); }
}
void overlayText(Film& l, const Ctx& c) {
    ringOverlay(c, l);
    float k = c.H / 1080.f; if (c.f >= 6 && c.f < 206) { long long v = (long long)(c.row.count + 0.5); string s = std::to_string(v), r; for (size_t i = 0; i < s.size(); i++) { if (i && (s.size() - i) % 3 == 0) r += ' '; r += s[i]; } drawText(l, gBold, r, 960 * k, 976 * k, 92 * k, F3(1.f), 1 - sstep(200.f, 206.f, float(c.f)), 0.72f, false, true); }
    if (c.f >= 334 && c.f < 366) { double x, y; if (c.cam.project(V3(0, 0, 0), x, y)) { float a = sstep(334.f, 342.f, float(c.f)) * (1 - sstep(360.f, 366.f, float(c.f))); drawText(l, gSemi, "все мы", x + 52 * k, y, 60 * k, F3(1.f), a, 0, true); } }
}
