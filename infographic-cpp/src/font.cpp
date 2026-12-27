#include "font.h"
Font gBold, gSemi;
vector<int> utf8cp(const string& s) { vector<int> r; for (size_t i = 0; i < s.size();) { u8 c = s[i]; if (c < 0x80) { r.push_back(c); i++; } else if (c < 0xE0) { r.push_back((c & 31) << 6 | (s[i + 1] & 63)); i += 2; } else { r.push_back((c & 15) << 12 | (s[i + 1] & 63) << 6 | (s[i + 2] & 63)); i += 3; } } return r; }
void Font::load(const char* path, float r, float m) { FILE* f = fopen(path, "rb"); if (!f) { fprintf(stderr, "no font %s\n", path); exit(2); } fseek(f, 0, SEEK_END); b.resize(ftell(f)); fseek(f, 0, SEEK_SET); fread(b.data(), 1, b.size(), f); fclose(f); upm = u16_(tab("head") + 18); res = r; margin = m; }
size_t Font::tab(const char* t) { int n = u16_(4); for (int i = 0; i < n; i++) if (!memcmp(&b[12 + 16 * i], t, 4)) return u32_(12 + 16 * i + 8); return 0; }
int Font::gid(int cp) {
    size_t c = tab("cmap"); int n = u16_(c + 2); for (int i = 0; i < n; i++) { size_t s = c + u32_(c + 4 + 8 * i + 4); if (u16_(s) != 4) continue; int sc = u16_(s + 6) / 2;
        for (int k = 0; k < sc; k++) { int end = u16_(s + 14 + 2 * k); if (cp > end) continue; int st = u16_(s + 16 + 2 * sc + 2 * k); if (cp < st) return 0; int del = s16_(s + 16 + 4 * sc + 2 * k); size_t ro = s + 16 + 6 * sc + 2 * k; int r = u16_(ro); if (!r) return (cp + del) & 0xFFFF; int g = u16_(ro + r + 2 * (cp - st)); return g ? (g + del) & 0xFFFF : 0; } } return 0;
}
void Font::outline(int g, vector<std::array<float, 4>>& seg, float ox, float oy, const float* m, int depth) {
    size_t loca = tab("loca"), glyf = tab("glyf"); bool lng = u16_(tab("head") + 50) != 0; size_t a = lng ? u32_(loca + 4 * g) : 2 * u16_(loca + 2 * g), e = lng ? u32_(loca + 4 * g + 4) : 2 * u16_(loca + 2 * g + 2); if (a == e || depth > 5) return;
    size_t p = glyf + a; int nc = s16_(p); p += 10;
    if (nc < 0) { int fl; do { fl = u16_(p); int gi = u16_(p + 2); p += 4; float dx, dy; if (fl & 1) { dx = s16_(p); dy = s16_(p + 2); p += 4; } else { dx = int8_t(b[p]); dy = int8_t(b[p + 1]); p += 2; } float q[4] = {1, 0, 0, 1}; auto f2 = [&] { float v = s16_(p) / 16384.f; p += 2; return v; };
            if (fl & 8) { q[0] = q[3] = f2(); } else if (fl & 64) { q[0] = f2(); q[3] = f2(); } else if (fl & 128) { q[0] = f2(); q[1] = f2(); q[2] = f2(); q[3] = f2(); }
            float mm[4] = {q[0] * m[0] + q[1] * m[2], q[0] * m[1] + q[1] * m[3], q[2] * m[0] + q[3] * m[2], q[2] * m[1] + q[3] * m[3]}; outline(gi, seg, ox + dx * m[0] + dy * m[2], oy + dx * m[1] + dy * m[3], mm, depth + 1); } while (fl & 32); return; }
    vector<int> ends(nc); for (auto& x : ends) { x = u16_(p); p += 2; } int np = nc ? ends.back() + 1 : 0; p += 2 + u16_(p); vector<u8> fl; while (int(fl.size()) < np) { u8 f = b[p++]; fl.push_back(f); if (f & 8) { int r = b[p++]; while (r--) fl.push_back(f); } }
    vector<float> X(np), Y(np); int v = 0; for (int i = 0; i < np; i++) { if (fl[i] & 2) { int d = b[p++]; v += (fl[i] & 16) ? d : -d; } else if (!(fl[i] & 16)) { v += s16_(p); p += 2; } X[i] = v; } v = 0; for (int i = 0; i < np; i++) { if (fl[i] & 4) { int d = b[p++]; v += (fl[i] & 32) ? d : -d; } else if (!(fl[i] & 32)) { v += s16_(p); p += 2; } Y[i] = v; }
    float k = 1.f / upm; auto T = [&](float x, float y) { return std::array<float, 2>{(x * m[0] + y * m[2] + ox) * k, (x * m[1] + y * m[3] + oy) * k}; };
    int s = 0; for (int c = 0; c < nc; c++) { int n = ends[c] - s + 1; struct P { float x, y; bool on; }; vector<P> q; for (int i = 0; i < n; i++) { P a{X[s + i], Y[s + i], bool(fl[s + i] & 1)}, z{X[s + (i + 1) % n], Y[s + (i + 1) % n], bool(fl[s + (i + 1) % n] & 1)}; q.push_back(a); if (!a.on && !z.on) q.push_back({(a.x + z.x) / 2, (a.y + z.y) / 2, true}); }
        size_t st = 0; while (st < q.size() && !q[st].on) st++; std::rotate(q.begin(), q.begin() + st, q.end()); q.push_back(q[0]);
        for (size_t i = 0; i + 1 < q.size();) { auto A = T(q[i].x, q[i].y); if (q[i + 1].on) { auto B = T(q[i + 1].x, q[i + 1].y); seg.push_back({A[0], A[1], B[0], B[1]}); i++; } else { auto C = T(q[i + 1].x, q[i + 1].y), B = T(q[i + 2].x, q[i + 2].y); auto pr = A; const int N = 14; for (int j = 1; j <= N; j++) { float t = float(j) / N, u = 1 - t; std::array<float, 2> r{u * u * A[0] + 2 * u * t * C[0] + t * t * B[0], u * u * A[1] + 2 * u * t * C[1] + t * t * B[1]}; seg.push_back({pr[0], pr[1], r[0], r[1]}); pr = r; } i += 2; } }
        s = ends[c] + 1; }
}
// контуры буквы могут накладываться: режем отрезки в пересечениях и оставляем только внешнюю границу объединения
static vector<std::array<float, 4>> unionEdges(const vector<std::array<float, 4>>& in) {
    vector<std::array<float, 4>> cut; for (size_t i = 0; i < in.size(); i++) { auto& a = in[i]; double ax = a[0], ay = a[1], rx = a[2] - ax, ry = a[3] - ay; vector<double> ts{0, 1}; for (size_t j = 0; j < in.size(); j++) { if (i == j) continue; auto& b = in[j]; double sx = b[2] - b[0], sy = b[3] - b[1], den = rx * sy - ry * sx; if (std::fabs(den) < 1e-15) continue; double t = ((b[0] - ax) * sy - (b[1] - ay) * sx) / den, u = ((b[0] - ax) * ry - (b[1] - ay) * rx) / den; if (t > 1e-5 && t < 1 - 1e-5 && u > -1e-5 && u < 1 + 1e-5) ts.push_back(t); }
        std::sort(ts.begin(), ts.end()); for (size_t k = 0; k + 1 < ts.size(); k++) if (ts[k + 1] - ts[k] > 1e-6) cut.push_back({float(ax + rx * ts[k]), float(ay + ry * ts[k]), float(ax + rx * ts[k + 1]), float(ay + ry * ts[k + 1])}); }
    auto wind = [&](double x, double y) { int w = 0; for (auto& s : in) if ((s[1] <= y) != (s[3] <= y)) { double xc = s[0] + (y - s[1]) / (s[3] - s[1]) * (s[2] - s[0]); if (x < xc) w += s[3] > s[1] ? 1 : -1; } return w; };
    vector<std::array<float, 4>> out; for (auto& s : cut) { double mx = (s[0] + s[2]) * .5, my = (s[1] + s[3]) * .5, dx = s[2] - s[0], dy = s[3] - s[1], l = std::hypot(dx, dy); if (l < 1e-7) continue; double nx = -dy / l * 2.5e-4, ny = dx / l * 2.5e-4; if ((wind(mx + nx, my + ny) != 0) != (wind(mx - nx, my - ny) != 0)) out.push_back(s); } return out;
}
const Glyph& Font::glyph(int cp) {
    if (cp >= int(cache.size())) cp = '?'; if (cache[cp]) return *cache[cp]; Glyph* G = new Glyph; int g = gid(cp); size_t hm = tab("hmtx"); int nh = u16_(tab("hhea") + 34); G->adv = float(u16_(hm + 4 * min(g, nh - 1))) / upm;
    vector<std::array<float, 4>> seg; float I[4] = {1, 0, 0, 1}; outline(g, seg, 0, 0, I, 0); cache[cp] = G; if (seg.empty()) return *G;
    seg = unionEdges(seg); float x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9; for (auto& s : seg) { x0 = min({x0, s[0], s[2]}); x1 = max({x1, s[0], s[2]}); y0 = min({y0, s[1], s[3]}); y1 = max({y1, s[1], s[3]}); }
    G->empty = false; G->res = res; G->x0 = x0 - margin; G->y0 = y0 - margin; G->w = int((x1 - x0 + 2 * margin) * res) + 2; G->h = int((y1 - y0 + 2 * margin) * res) + 2; G->sdf.assign(size_t(G->w) * G->h, 0); int W = G->w;
    vector<float> px(W), D(W), Wn(W); for (int i = 0; i < W; i++) px[i] = G->x0 + i / res;
    for (int j = 0; j < G->h; j++) { float y = G->y0 + j / res; std::fill(D.begin(), D.end(), 1e9f); std::fill(Wn.begin(), Wn.end(), 0.f);
        for (auto& s : seg) { float dx = s[2] - s[0], dy = s[3] - s[1], L = dx * dx + dy * dy; if (L < 1e-14f) continue; float iL = 1 / L, qy = y - s[1], ax = s[0]; float* d = D.data(); const float* X = px.data();
            for (int i = 0; i < W; i++) { float qx = X[i] - ax, t = (qx * dx + qy * dy) * iL; t = t < 0 ? 0 : (t > 1 ? 1 : t); float ex = qx - t * dx, ey = qy - t * dy, e = ex * ex + ey * ey; d[i] = e < d[i] ? e : d[i]; }
            if ((s[1] <= y) != (s[3] <= y)) { float xc = s[0] + (y - s[1]) / dy * dx, w = 1.f; float* n = Wn.data(); for (int i = 0; i < W; i++) n[i] += X[i] < xc ? w : 0.f; } }
        for (int i = 0; i < W; i++) { float d = std::sqrt(D[i]); G->sdf[size_t(j) * W + i] = (int(Wn[i] + .5f) & 1) ? -d : d; } }
    return *G;
}
TextLine::TextLine(Font& f, const string& s, bool tabular) { float x = 0, wd = 0; if (tabular) for (int c = '0'; c <= '9'; c++) wd = max(wd, f.glyph(c).adv); for (int c : utf8cp(s)) { const Glyph& g = f.glyph(c); bool d = tabular && c >= '0' && c <= '9'; it.push_back({&g, d ? x + (wd - g.adv) * .5f : x, c}); x += d ? wd : g.adv; } width = x; }
