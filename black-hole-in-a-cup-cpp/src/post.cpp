#include "render.h"
// ---------- PNG by hand: filters, one dynamic Huffman block per chunk, no matches ----------
namespace {
u32 crcT[256]; bool crcInit = [] { for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1; crcT[i] = c; } return true; }();
u32 crc(u32 c, const u8* p, size_t n) { while (n--) c = crcT[(c ^ *p++) & 255] ^ (c >> 8); return c; }
struct Bits { std::vector<u8> o; u64 b = 0; int n = 0; void put(u32 v, int k) { b |= u64(v) << n; n += k; while (n >= 8) { o.push_back(u8(b)); b >>= 8; n -= 8; } } void flush() { if (n > 0) { o.push_back(u8(b)); b = 0; n = 0; } } };
void huff(const std::vector<u32>& f, std::vector<u8>& L, int maxL) {
  int n = int(f.size()); L.assign(n, 0); std::vector<u32> g(f);
  for (;;) {
    struct N { u64 w; int l, r; }; std::vector<N> t; std::vector<std::pair<u64, int>> hp; for (int i = 0; i < n; i++) if (g[i]) { t.push_back({g[i], -1 - i, 0}); hp.push_back({g[i], int(t.size()) - 1}); }
    if (hp.size() == 1) { L[-1 - t[0].l] = 1; return; } auto cmp = [](auto& a, auto& b) { return a.first > b.first; }; std::make_heap(hp.begin(), hp.end(), cmp);
    while (hp.size() > 1) { std::pop_heap(hp.begin(), hp.end(), cmp); auto a = hp.back(); hp.pop_back(); std::pop_heap(hp.begin(), hp.end(), cmp); auto b = hp.back(); hp.pop_back(); t.push_back({a.first + b.first, a.second, b.second}); hp.push_back({a.first + b.first, int(t.size()) - 1}); std::push_heap(hp.begin(), hp.end(), cmp); }
    int mx = 0; std::vector<std::pair<int, int>> st{{int(t.size()) - 1, 0}}; while (!st.empty()) { auto [i, d] = st.back(); st.pop_back(); if (t[i].l < 0) { L[-1 - t[i].l] = u8(std::min(d, 255)); mx = std::max(mx, d); } else { st.push_back({t[i].l, d + 1}); st.push_back({t[i].r, d + 1}); } }
    if (mx <= maxL) return; for (auto& x : g) if (x) x = (x >> 2) + 1;
  }
}
void codes(const std::vector<u8>& L, std::vector<u32>& c) { int cnt[16] = {0}; for (u8 l : L) cnt[l]++; cnt[0] = 0; u32 nx[16], k = 0; for (int i = 1; i < 16; i++) { k = (k + cnt[i - 1]) << 1; nx[i] = k; } c.assign(L.size(), 0); for (size_t i = 0; i < L.size(); i++) if (L[i]) { u32 v = nx[L[i]]++, r = 0; for (int b = 0; b < L[i]; b++) { r = (r << 1) | (v & 1); v >>= 1; } c[i] = r; } }
}
bool writePNG(const std::string& fn, int w, int h, const std::vector<u8>& rgb) {
  size_t st = size_t(w) * 3; std::vector<u8> raw((st + 1) * h);
#pragma omp parallel for num_threads(g_threads)
  for (int y = 0; y < h; y++) {
    const u8 *c = &rgb[y * st], *p = y ? c - st : nullptr; u8* best = &raw[y * (st + 1)]; std::vector<u8> t(st); long bs = -1;
    for (int f = 1; f <= 4; f++) { long s = 0; for (size_t i = 0; i < st; i++) { int a = i >= 3 ? c[i - 3] : 0, b = p ? p[i] : 0, d = (p && i >= 3) ? p[i - 3] : 0, q; if (f == 1) q = a; else if (f == 2) q = b; else if (f == 3) q = (a + b) >> 1; else { int e = a + b - d, ea = abs(e - a), eb = abs(e - b), ed = abs(e - d); q = ea <= eb && ea <= ed ? a : (eb <= ed ? b : d); } t[i] = u8(c[i] - q); s += t[i] < 128 ? t[i] : 256 - t[i]; } if (bs < 0 || s < bs) { bs = s; best[0] = u8(f); memcpy(best + 1, t.data(), st); } }
  }
  Bits z; z.o.reserve(raw.size()); z.o.push_back(0x78); z.o.push_back(0x5e); const size_t CH = 1 << 18;
  for (size_t p = 0; p < raw.size(); p += CH) {
    size_t e = std::min(p + CH, raw.size()); std::vector<u32> f(257, 0); for (size_t i = p; i < e; i++) f[raw[i]]++; f[256] = 1; std::vector<u8> L; huff(f, L, 15); std::vector<u32> c; codes(L, c);
    z.put(e == raw.size(), 1); z.put(2, 2); z.put(0, 5); z.put(0, 5); z.put(15, 4); // 257 literals, 1 distance, 19 code lengths
    static const int ord[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15}; for (int i : ord) z.put(i < 16 ? 4 : 0, 3);
    auto len4 = [&](u32 v) { u32 r = 0; for (int b = 0; b < 4; b++) r = (r << 1) | ((v >> b) & 1); z.put(r, 4); }; for (u8 l : L) len4(l); len4(0);
    for (size_t i = p; i < e; i++) z.put(c[raw[i]], L[raw[i]]); z.put(c[256], L[256]);
  }
  z.flush(); u32 a = 1, b = 0; for (size_t i = 0; i < raw.size();) { size_t e = std::min(i + 5552, raw.size()); for (; i < e; i++) { a += raw[i]; b += a; } a %= 65521; b %= 65521; } u32 ad = (b << 16) | a; for (int k = 3; k >= 0; k--) z.o.push_back(u8(ad >> (8 * k)));
  std::string tmp = fn + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; auto be = [](u8* q, u32 v) { q[0] = u8(v >> 24); q[1] = u8(v >> 16); q[2] = u8(v >> 8); q[3] = u8(v); };
  auto chunk = [&](const char* id, const u8* d, u32 n) { u8 q[4]; be(q, n); fwrite(q, 1, 4, f); fwrite(id, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc(0xffffffffu, (const u8*)id, 4); c = crc(c, d, n) ^ 0xffffffffu; be(q, c); fwrite(q, 1, 4, f); };
  const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10}; fwrite(sig, 1, 8, f); u8 hd[13] = {0}; be(hd, u32(w)); be(hd + 4, u32(h)); hd[8] = 8; hd[9] = 2; chunk("IHDR", hd, 13); u8 sr = 0; chunk("sRGB", &sr, 1); chunk("IDAT", z.o.data(), u32(z.o.size())); chunk("IEND", nullptr, 0); bool ok = fclose(f) == 0;
  remove(fn.c_str()); return ok && rename(tmp.c_str(), fn.c_str()) == 0;
}

// ---------- film curve ----------
static V3 tone(V3 c) {
  // channels leak a little into each other, so strong light runs to white like on film; then a curve with toe and shoulder
  V3 m(0.90f * c.x + 0.075f * c.y + 0.025f * c.z, 0.045f * c.x + 0.91f * c.y + 0.045f * c.z, 0.035f * c.x + 0.085f * c.y + 0.88f * c.z);
  static const float A = 1.42f, D = .965f, H = 14.f, I = .18f, O = .155f, Ha = std::pow(H, A), Had = std::pow(H, A * D), Ia = std::pow(I, A), Iad = std::pow(I, A * D), B = (-Ia + Ha * O) / ((Had - Iad) * O), CC = (Had * Ia - Ha * Iad * O) / ((Had - Iad) * O);
  auto cv = [&](float x) { x = std::max(x, 0.f); float p = fpow(x, A); return p / (fpow(p, D) * B + CC); };
  V3 o(cv(m.x), cv(m.y), cv(m.z)); float l = lum(o); o = mix(V3(l), o, 1.12f + .06f * (1 - l));
  o += V3(.004f, -.0005f, -.004f) * smooth(.25f, .8f, l) + V3(-.0015f, .0002f, .0022f) * smooth(.15f, .0f, l) * smooth(0.f, .01f, l); return {sat(o.x), sat(o.y), sat(o.z)};
}
static float srgb(float x) { return x <= 0.0031308f ? 12.92f * x : 1.055f * fpow(x, 1 / 2.4f) - 0.055f; }

void finish(const RenderCtx& C, Buffers& B, std::vector<u8>& rgb) {
  freeThreads();
  const int w = B.w, h = B.h; size_t n = size_t(w) * h; std::vector<V3> c(n); const Params& P = C.S->p;
#pragma omp parallel for num_threads(g_threads)
  for (size_t i = 0; i < n; i++) { V3 s; for (int k = 0; k < 2; k++) s += unpack(B.sun[k][i]) + unpack(B.soft[k][i]) + unpack(B.spec[k][i]) + unpack(B.satin[k][i]); c[i] = s * 0.5f; }
  if (C.q.denoise) denoise(C, B, c);
  B.release();
#pragma omp parallel for num_threads(g_threads)
  for (size_t i = 0; i < n; i++) c[i] *= P.expo;
  // bloom: blurred copies of the picture at growing size
  int bw = w / 2, bh = h / 2; std::vector<V3> lo(size_t(bw) * bh); for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) { V3 s; for (int k = 0; k < 4; k++) { V3 q = c[size_t(2 * y + (k >> 1)) * w + 2 * x + (k & 1)]; s += q * (1 / std::max(1.f, maxc(q) / 40)); } lo[size_t(y) * bw + x] = s * .25f; }
  std::vector<std::vector<V3>> lev; std::vector<std::pair<int, int>> dimv; lev.push_back(lo); dimv.push_back({bw, bh});
  while (std::min(dimv.back().first, dimv.back().second) > 12 && lev.size() < 7) { auto [a, b] = dimv.back(); int c2 = a / 2, d2 = b / 2; const auto& s = lev.back(); std::vector<V3> q(size_t(c2) * d2); static const float K[4] = {1 / 8.f, 3 / 8.f, 3 / 8.f, 1 / 8.f}; for (int y = 0; y < d2; y++) for (int x = 0; x < c2; x++) { V3 t; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) t += s[size_t(std::clamp(2 * y + j - 1, 0, b - 1)) * a + std::clamp(2 * x + i - 1, 0, a - 1)] * (K[i] * K[j]); q[size_t(y) * c2 + x] = t; } lev.push_back(q); dimv.push_back({c2, d2}); }
  auto up = [&](const std::vector<V3>& s, int a, int b, float x, float y) { x = clampf(x, 0, a - 1.001f); y = clampf(y, 0, b - 1.001f); int i = int(x), j = int(y); float u = x - i, v = y - j; const V3* q = &s[size_t(j) * a + i]; return mix(mix(q[0], q[1], u), mix(q[a], q[a + 1], u), v); };
  for (int k = int(lev.size()) - 1; k > 0; k--) { auto [a, b] = dimv[k]; auto [a2, b2] = dimv[k - 1]; auto& t = lev[k - 1]; float g = 0.62f; for (int y = 0; y < b2; y++) for (int x = 0; x < a2; x++) t[size_t(y) * a2 + x] = t[size_t(y) * a2 + x] * 0.5f + up(lev[k], a, b, (x + .5f) * a / a2 - .5f, (y + .5f) * b / b2 - .5f) * g; }
  rgb.resize(n * 3); const float bl = 0.040f;
#pragma omp parallel for num_threads(g_threads)
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    size_t i = size_t(y) * w + x; V3 v = c[i] * (1 - bl) + up(lev[0], bw, bh, (x + .5f) * bw / w - .5f, (y + .5f) * bh / h - .5f) * bl; v += V3(1.0f, .86f, .66f) * (P.flash * 3.2f);
    float vx = (x + B.cx + .5f) / B.W * 2 - 1, vy = (y + B.cy + .5f) / B.H * 2 - 1; v *= 1 - 0.16f * smooth(0.55f, 1.65f, std::sqrt(vx * vx * .8f + vy * vy)); V3 o = tone(v);
    for (int k = 0; k < 3; k++) { float g = srgb(o[k]); float gr = (g_bn[((y + C.S->frame * 37) & (BN - 1)) * BN + ((x + C.S->frame * 71) & (BN - 1))] - .5f) * 0.020f * std::sqrt(std::max(0.f, g * (1.05f - g) * 4)); g = g * 255 + gr * 255 + (g_bn[((y + 31 * k + 5) & (BN - 1)) * BN + ((x + 53 * k + C.S->frame * 13) & (BN - 1))] - .5f); rgb[3 * i + k] = u8(clampf(g + .5f, 0, 255)); }
  }
}
