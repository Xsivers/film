// Атмосфера: рассеяние Рэлея и Ми, озон, многократное рассеяние (по схеме Hillaire 2020), всё на процессоре. Метры снаружи, километры внутри.
#pragma once
#include "common.h"
struct Atmo {
    static constexpr float RG = 6371.f, RT = 6471.f; static constexpr int TW = 256, TH = 64, MW = 32, MH = 32, SW = 128, SH = 256, FX = 64, FY = 36, FZ = 48;
    float mieK = 1; float E0 = 5.2f;                                   // множитель дымки, сила солнца на границе атмосферы
    vector<F3> T, M, S; vector<F3> FL, FT;                              // пропускание, многократное рассеяние, небо от камеры, объём дымки
    V3 sun, camP; double camR = 0, camH = 0, dip = 0; Camera fc;
    void build(float mie);                                             // таблицы среды
    void frame(const Camera& c, const V3& sunDir, bool nearGround, bool fog = true);     // таблицы кадра
    F3 trans(float rkm, float mu) const;                               // до космоса, с тенью Земли
    F3 multi(float rkm, float mus) const;
    F3 sunAt(const V3& p) const { V3 q = p + V3(0, 0, RE); double r = len(q); return trans(float(r * 1e-3), float(dot(q, sun) / r)) * E0; }   // освещённость площадки лицом к солнцу
    void march(const V3& o, const V3& d, double t0, double t1, int N, int warp, F3& L, F3& Tr) const;   // o — от центра Земли, м
    F3 sky(const V3& d) const;                                         // без солнечного диска
    void haze(double px, double py, double t, F3& L, F3& Tr) const;      // дымка между камерой и точкой
    void density(float hkm, F3& scaR, float& scaM, F3& ext) const { float r = std::exp(-hkm / 8.f), m = std::exp(-hkm / 1.2f) * mieK, o = max(0.f, 1 - std::fabs(hkm - 25) / 15); scaR = F3(5.802e-3f, 13.558e-3f, 33.1e-3f) * r; scaM = 3.996e-3f * m; ext = scaR + F3(4.44e-3f * m) + F3(0.650e-3f, 1.881e-3f, 0.085e-3f) * o; }
};
// пересечение луча со сферой с центром в нуле: ближний и дальний корень
inline bool raySphere(const V3& o, const V3& d, double R, double& t0, double& t1) { double b = dot(o, d), c = dot(o, o) - R * R, h = b * b - c; if (h < 0) return false; h = std::sqrt(h); // устойчиво при большом b
    double q = b < 0 ? -b + h : -b - h; double a1 = q, a2 = q != 0 ? c / q : 0; t0 = min(a1, a2); t1 = max(a1, a2); return true; }
// взгляд снаружи атмосферы: дымка на луче зависит только от высоты, на которой луч проходит мимо Земли, и от азимута к светилу — таблица вместо сорока шагов на каждый луч
struct SpaceLut { static constexpr int NA = 96, NB = 64, NC = 48, NP = 160; vector<F3> L, T; V3 z, s; bool on = false;
    void build(const Atmo& A, const V3& o, int N);
    void get(const V3& d, double im, bool sky, F3& l, F3& t) const { double u; int b, n; if (sky) { u = std::sqrt(clampT(im / 140e3, 0.0, 1.0)); b = 0; n = NA; } else if (im > -140e3) { u = std::sqrt(clampT(-im / 140e3, 0.0, 1.0)); b = NA; n = NB; } else { u = std::sqrt(clampT((-im - 140e3) / (RE - 140e3), 0.0, 1.0)); b = NA + NB; n = NC; }
        float x = float(u * (n - 1)); int i = min(int(x), n - 2); float a = x - i; i += b; V3 h = d - z * dot(d, z); double hl = len(h); float ph = hl > 1e-9 ? std::acos(clampT(float(dot(h, s) / hl), -1.f, 1.f)) : 0.f, y = std::sqrt(ph / PIf) * (NP - 1); int j = min(int(y), NP - 2); float c = y - j; const F3 *p = &L[size_t(i) * NP + j], *q = p + NP; l = (p[0] * (1 - c) + p[1] * c) * (1 - a) + (q[0] * (1 - c) + q[1] * c) * a; t = T[i] * (1 - a) + T[i + 1] * a; } };
// рассеянный свет окружения как сферические гармоники (9 коэффициентов на канал)
struct SH9 { F3 c[9]; void clear() { for (auto& x : c) x = F3(0); } static void basis(const F3& n, float* b) { b[0] = 0.282095f; b[1] = 0.488603f * n.y; b[2] = 0.488603f * n.z; b[3] = 0.488603f * n.x; b[4] = 1.092548f * n.x * n.y; b[5] = 1.092548f * n.y * n.z; b[6] = 0.315392f * (3 * n.z * n.z - 1); b[7] = 1.092548f * n.x * n.z; b[8] = 0.546274f * (n.x * n.x - n.y * n.y); }
    void add(const F3& n, const F3& L, float w) { float b[9]; basis(n, b); for (int i = 0; i < 9; i++) c[i] += L * (b[i] * w); }
    F3 irr(const F3& n) const { float b[9]; basis(n, b); static const float A[9] = {3.141593f, 2.094395f, 2.094395f, 2.094395f, 0.785398f, 0.785398f, 0.785398f, 0.785398f, 0.785398f}; F3 r(0.f); for (int i = 0; i < 9; i++) r += c[i] * (b[i] * A[i]); return maxv(r, 0.f); }
    F3 rad(const F3& n) const { float b[9]; basis(n, b); static const float A[9] = {1, .8f, .8f, .8f, .5f, .5f, .5f, .5f, .5f}; F3 r(0.f); for (int i = 0; i < 9; i++) r += c[i] * (b[i] * A[i]); return maxv(r, 0.f); } };
