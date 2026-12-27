// PNG без библиотек: фильтры строк, поиск повторов, динамические коды Хаффмана.
#include "png.h"
#include <queue>
static u32 crcTab[256]; static bool crcInit = [] { for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcTab[n] = c; } return true; }();
static u32 crc(const u8* p, size_t n, u32 c = 0xFFFFFFFFu) { for (size_t i = 0; i < n; i++) c = crcTab[(c ^ p[i]) & 255] ^ (c >> 8); return c; }
struct Bits { vector<u8> o; u64 acc = 0; int n = 0; void put(u32 v, int k) { acc |= u64(v) << n; n += k; while (n >= 8) { o.push_back(u8(acc)); acc >>= 8; n -= 8; } } void flush() { if (n) { o.push_back(u8(acc)); acc = 0; n = 0; } } };
static void huffLens(const vector<u32>& f0, int maxLen, vector<u8>& len) {
    vector<u32> f = f0; int N = f.size(); len.assign(N, 0);
    for (;;) {
        struct Nd { u64 w; int a, b, s; }; vector<Nd> nd; auto cmp = [&](int a, int b) { return nd[a].w > nd[b].w; }; std::priority_queue<int, vector<int>, decltype(cmp)> q(cmp);
        for (int i = 0; i < N; i++) if (f[i]) { nd.push_back({f[i], -1, -1, i}); }
        for (int i = 0; i < int(nd.size()); i++) q.push(i);
        if (nd.empty()) return; if (nd.size() == 1) { len[nd[0].s] = 1; return; }
        while (q.size() > 1) { int a = q.top(); q.pop(); int b = q.top(); q.pop(); nd.push_back({nd[a].w + nd[b].w, a, b, -1}); q.push(int(nd.size()) - 1); }
        int mx = 0; vector<std::pair<int, int>> st{{int(nd.size()) - 1, 0}}; while (!st.empty()) { auto [i, d] = st.back(); st.pop_back(); if (nd[i].s >= 0) { len[nd[i].s] = d; mx = max(mx, d); } else { st.push_back({nd[i].a, d + 1}); st.push_back({nd[i].b, d + 1}); } }
        if (mx <= maxLen) return; for (auto& x : f) if (x) x = (x >> 2) + 1;
    }
}
static void huffCodes(const vector<u8>& len, vector<u16>& code) {
    int cnt[16] = {0}; for (u8 l : len) cnt[l]++; cnt[0] = 0; u32 c = 0, nx[16]; for (int b = 1; b < 16; b++) { c = (c + cnt[b - 1]) << 1; nx[b] = c; }
    code.assign(len.size(), 0); for (size_t i = 0; i < len.size(); i++) if (len[i]) { u32 v = nx[len[i]]++, r = 0; for (int b = 0; b < len[i]; b++) r |= ((v >> b) & 1) << (len[i] - 1 - b); code[i] = r; }
}
static const u16 LB[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}; static const u8 LX[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const u16 DB[30] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}; static const u8 DX[30] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static vector<u8> deflate(const vector<u8>& d) {
    Bits b; b.o.reserve(d.size() * 3 / 4); b.put(0x78, 8); b.put(0x01, 8); size_t n = d.size(), pos = 0; vector<int> head(1 << 15, -1);
    struct Tok { u16 l, d; }; vector<Tok> tk; auto lsym = [](int l) { int s = 28; while (LB[s] > l) s--; return s; }; auto dsym = [](int x) { int s = 29; while (DB[s] > x) s--; return s; };
    while (pos < n || n == 0) {
        tk.clear(); vector<u32> lf(286, 0), df(30, 0);
        while (pos < n && tk.size() < 60000) {
            int best = 0, bd = 0;
            if (pos + 4 <= n) { u32 k; memcpy(&k, &d[pos], 4); u32 h = (k * 2654435761u) >> 17; int c = head[h]; head[h] = int(pos);
                for (int tr = 0; tr < 2; tr++) { int cand = tr ? int(pos) - 3 : c; if (cand >= 0 && pos - cand <= 32768) { int l = 0, m = int(min<size_t>(258, n - pos)); while (l < m && d[cand + l] == d[pos + l]) l++; if (l > best) { best = l; bd = int(pos - cand); } } } }
            if (best >= 5) { tk.push_back({u16(best), u16(bd)}); lf[257 + lsym(best)]++; df[dsym(bd)]++; pos += best; } else { tk.push_back({d[pos], 0}); lf[d[pos]]++; pos++; }
        }
        lf[256] = 1; bool any = false; for (u32 x : df) any |= x > 0; if (!any) df[0] = 1;
        vector<u8> ll, dl; huffLens(lf, 15, ll); huffLens(df, 15, dl); vector<u16> lc, dc; huffCodes(ll, lc); huffCodes(dl, dc);
        vector<u8> all(ll); all.insert(all.end(), dl.begin(), dl.end()); struct R { u8 s, x; }; vector<R> rl; vector<u32> cf(19, 0);
        for (size_t i = 0; i < all.size();) { size_t j = i; while (j < all.size() && all[j] == all[i]) j++; int run = int(j - i);
            if (all[i] == 0 && run >= 3) { run = min(run, 138); if (run <= 10) rl.push_back({17, u8(run - 3)}); else rl.push_back({18, u8(run - 11)}); i += run; }
            else { rl.push_back({all[i], 0}); i++; run--; while (run >= 3) { int r = min(run, 6); rl.push_back({16, u8(r - 3)}); i += r; run -= r; } } }
        for (auto& r : rl) cf[r.s]++; vector<u8> cl; huffLens(cf, 7, cl); vector<u16> cc; huffCodes(cl, cc); static const u8 ord[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
        b.put(pos >= n, 1); b.put(2, 2); b.put(286 - 257, 5); b.put(29, 5); b.put(15, 4); for (int i = 0; i < 19; i++) b.put(cl[ord[i]], 3);
        for (auto& r : rl) { b.put(cc[r.s], cl[r.s]); if (r.s == 16) b.put(r.x, 2); else if (r.s == 17) b.put(r.x, 3); else if (r.s == 18) b.put(r.x, 7); }
        for (auto& t : tk) if (!t.d) b.put(lc[t.l], ll[t.l]); else { int s = lsym(t.l); b.put(lc[257 + s], ll[257 + s]); b.put(t.l - LB[s], LX[s]); int e = dsym(t.d); b.put(dc[e], dl[e]); b.put(t.d - DB[e], DX[e]); }
        b.put(lc[256], ll[256]); if (n == 0) break;
    }
    b.flush(); u32 a = 1, c = 0; for (size_t i = 0; i < n;) { size_t m = min<size_t>(n, i + 5000); for (; i < m; i++) { a += d[i]; c += a; } a %= 65521; c %= 65521; } u32 ad = (c << 16) | a; for (int i = 3; i >= 0; i--) b.o.push_back(u8(ad >> (8 * i))); return std::move(b.o);
}
bool writePNG(const string& path, int W, int H, const vector<u8>& rgb) {
    int st = W * 3; vector<u8> raw(size_t(st + 1) * H), prev(st, 0), t[3]; for (auto& x : t) x.resize(st);
    for (int y = 0; y < H; y++) {
        const u8* p = &rgb[size_t(y) * st]; long best = 1L << 30; int bf = 0; static const u8 ft[3] = {1, 2, 4};
        for (int f = 0; f < 3; f++) { long s = 0; for (int i = 0; i < st; i++) { int a = i >= 3 ? p[i - 3] : 0, b = prev[i], c = i >= 3 ? prev[i - 3] : 0, pr;
                if (f == 0) pr = a; else if (f == 1) pr = b; else { int q = a + b - c, pa = std::abs(q - a), pb = std::abs(q - b), pc = std::abs(q - c); pr = (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c); }
                u8 v = u8(p[i] - pr); t[f][i] = v; s += v < 128 ? v : 256 - v; } if (s < best) { best = s; bf = f; } }
        raw[size_t(y) * (st + 1)] = ft[bf]; memcpy(&raw[size_t(y) * (st + 1) + 1], t[bf].data(), st); memcpy(prev.data(), p, st);
    }
    vector<u8> z = deflate(raw); string tmp = path + ".part"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false;
    auto be = [](u8* o, u32 v) { for (int i = 0; i < 4; i++) o[i] = u8(v >> (24 - 8 * i)); };
    auto chunk = [&](const char* ty, const u8* d, u32 n) { u8 h[8]; be(h, n); memcpy(h + 4, ty, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f); u32 c = crc(h + 4, 4); c = crc(d, n, c) ^ 0xFFFFFFFFu; u8 e[4]; be(e, c); fwrite(e, 1, 4, f); };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); u8 ih[13]; be(ih, W); be(ih + 4, H); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0; chunk("IHDR", ih, 13); u8 sr = 0; chunk("sRGB", &sr, 1); chunk("IDAT", z.data(), u32(z.size())); chunk("IEND", nullptr, 0);
    bool ok = fclose(f) == 0; remove(path.c_str()); return ok && rename(tmp.c_str(), path.c_str()) == 0;
}
