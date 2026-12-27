// Свой разбор TTF: контуры → поля расстояний букв. Единица длины — кегль (em).
#pragma once
#include "common.h"
struct Glyph { float adv = 0; bool empty = true; float x0 = 0, y0 = 0; int w = 0, h = 0; float res = 0; vector<float> sdf;   // sdf < 0 внутри
    float dist(float x, float y) const {                    // координаты в em от начала буквы и базовой линии
        if (empty) return 1e3f; float u = (x - x0) * res, v = (y - y0) * res, cu = clampT(u, 0.f, w - 1.001f), cv = clampT(v, 0.f, h - 1.001f); int i = int(cu), j = int(cv); float a = cu - i, b = cv - j; const float* p = &sdf[size_t(j) * w + i];
        float d = (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[w] * (1 - a) + p[w + 1] * a) * b; float ou = u - cu, ov = v - cv; return (ou || ov) ? d + std::sqrt(ou * ou + ov * ov) / res : d; } };
struct Font { vector<u8> b; int upm = 1000; float res; float margin; std::array<Glyph*, 0x500> cache{};
    void load(const char* path, float pxPerEm, float marginEm); const Glyph& glyph(int cp); 
    private: int gid(int cp); void outline(int g, vector<std::array<float, 4>>& seg, float ox, float oy, const float* m, int depth); size_t tab(const char* t); u32 u16_(size_t o) { return b[o] << 8 | b[o + 1]; } int s16_(size_t o) { return int16_t(u16_(o)); } u32 u32_(size_t o) { return u32(u16_(o)) << 16 | u16_(o + 2); } };
struct TextLine { struct Item { const Glyph* g; float x; int cp; }; vector<Item> it; float width = 0;     // строка с раскладкой по ширинам букв
    TextLine() {} TextLine(Font& f, const string& utf8, bool tabular = false); float dist(float x, float y) const { float d = 1e3f; for (auto& i : it) if (!i.g->empty) { float lx = x - i.x; if (lx > i.g->x0 - 0.3f && lx < i.g->x0 + i.g->w / i.g->res + 0.3f) d = min(d, i.g->dist(lx, y)); } return d; } };
extern Font gBold, gSemi;                                   // ExtraBold — числа, SemiBold — подписи
vector<int> utf8cp(const string& s);
