#include "atmo.h"
static inline F3 lut2(const vector<F3>& t, int W, int H, float u, float v) { u = clampT(u, 0.f, W - 1.001f); v = clampT(v, 0.f, H - 1.001f); int i = int(u), j = int(v); float a = u - i, b = v - j; const F3* p = &t[size_t(j) * W + i]; return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[W] * (1 - a) + p[W + 1] * a) * b; }
F3 Atmo::trans(float r, float mu) const {
    r = clampT(r, RG + 0.0005f, RT); float H = std::sqrt(RT * RT - RG * RG), rho = std::sqrt(max(0.f, r * r - RG * RG));
    float muH = -std::sqrt(max(0.f, 1 - (RG / r) * (RG / r))), vis = sat((mu - muH) / 0.0095f + 0.5f); if (vis <= 0) return F3(0.f);
    float m = max(mu, muH), d = max(0.f, -r * m + std::sqrt(max(0.f, r * r * (m * m - 1) + RT * RT))), dm = RT - r, dx = rho + H; return lut2(T, TW, TH, (d - dm) / (dx - dm) * (TW - 1), rho / H * (TH - 1)) * (vis * vis * (3 - 2 * vis));
}
F3 Atmo::multi(float r, float mus) const { return lut2(M, MW, MH, (mus * 0.5f + 0.5f) * (MW - 1), sat((r - RG) / (RT - RG)) * (MH - 1)); }
void Atmo::build(float mie) {
    if (!T.empty() && std::fabs(mie - mieK) < 1e-4f) return; mieK = mie; T.assign(TW * TH, F3(1.f)); float H = std::sqrt(RT * RT - RG * RG);
    parallelFor(TH, [&](int j) { for (int i = 0; i < TW; i++) { float rho = H * j / (TH - 1), r = std::sqrt(rho * rho + RG * RG), dm = RT - r, dx = rho + H, d = dm + (dx - dm) * i / (TW - 1); float mu = d < 1e-4f ? 1 : clampT((H * H - rho * rho - d * d) / (2 * r * d), -1.f, 1.f); F3 od(0.f); const int N = 48; for (int k = 0; k < N; k++) { float t = d * (k + 0.5f) / N, h = std::sqrt(r * r + t * t + 2 * r * mu * t) - RG; F3 sr, e; float sm; density(max(h, 0.f), sr, sm, e); od += e * (d / N); } T[j * TW + i] = expv(-od); } });
    M.assign(MW * MH, F3(0.f)); vector<F3> out(MW * MH);
    parallelFor(MH, [&](int j) { for (int i = 0; i < MW; i++) { float mus = i / float(MW - 1) * 2 - 1, r = RG + 0.01f + (RT - RG - 0.02f) * j / (MH - 1); V3 s(std::sqrt(max(0.f, 1 - mus * mus)), 0, mus), o(0, 0, r); F3 L2(0.f), f(0.f); const int Q = 8;
        for (int a = 0; a < Q; a++) for (int b = 0; b < Q; b++) { double ph = 2 * PI * (a + .5) / Q, ct = 1 - 2 * (b + .5) / Q, st = std::sqrt(1 - ct * ct); V3 d(st * std::cos(ph), st * std::sin(ph), ct); double t0, t1, tm; bool g = false; raySphere(o, d, RT, t0, t1); tm = t1; if (raySphere(o, d, RG, t0, t1) && t0 > 0) { tm = t0; g = true; }
            F3 th(1.f), l(0.f), ff(0.f); const int N = 20; float dt = float(tm / N); for (int k = 0; k < N; k++) { V3 p = o + d * (dt * (k + .5)); float pr = float(len(p)); F3 sr, e; float sm; density(max(pr - RG, 0.f), sr, sm, e); F3 sc = sr + F3(sm), st2 = expv(e * -dt); F3 I = (F3(1.f) - st2) / maxv(e, 1e-9f); l += th * I * sc * trans(pr, float(dot(p, s) / pr)) * (1 / (4 * PIf)); ff += th * I * sc; th *= st2; }
            if (g) { V3 p = norm(o + d * tm); l += th * trans(RG + .001f, float(dot(p, s))) * F3(.3f, .24f, .17f) * (max(0.f, float(dot(p, s))) / PIf); }
            L2 += l * (1.f / (Q * Q)); f += ff * (1.f / (Q * Q)); }
        out[j * MW + i] = L2 / (F3(1.f) - f); } }); M = out;
}
void Atmo::march(const V3& o0, const V3& d, double t0, double t1, int N, int warp, F3& L, F3& Tr) const {
    L = F3(0.f); Tr = F3(1.f); V3 o = o0 * 1e-3; double a, b; t0 *= 1e-3; t1 *= 1e-3; if (!raySphere(o, d, RT, a, b)) return; t0 = max(t0, a); t1 = min(t1, b); if (t1 <= t0) return;
    float cs = float(dot(d, sun)), g = 0.8f, pR = 3 / (16 * PIf) * (1 + cs * cs), pM = 3 / (8 * PIf) * ((1 - g * g) * (1 + cs * cs)) / ((2 + g * g) * std::pow(max(1e-4f, 1 + g * g - 2 * g * cs), 1.5f)); double pt = t0;
    for (int i = 0; i < N; i++) { double x = (i + 1.0) / N, nt; if (warp == 1) nt = t0 + (t1 - t0) * x * x; else if (warp == 2) nt = t1 - (t1 - t0) * (1 - x) * (1 - x); else nt = t0 + (t1 - t0) * x; float dt = float(nt - pt); V3 p = o + d * (pt + dt * 0.5); pt = nt; float r = float(len(p)), mus = float(dot(p, sun)) / r; F3 sr, e; float sm; density(max(r - RG, 0.f), sr, sm, e);
        F3 st = expv(e * -dt), I = (F3(1.f) - st) / maxv(e, 1e-9f), sT = trans(r, mus), sS = (sr * pR + F3(sm * pM)) * sT + (sr + F3(sm)) * multi(r, mus); L += Tr * I * sS * E0; Tr *= st; }
}
void Atmo::frame(const Camera& c, const V3& s, bool ground, bool fog) {
    fc = c; sun = s; camP = c.pos + V3(0, 0, RE); camR = len(camP); camH = camR - RE; double cr = max(camR, RE + 0.5); dip = std::acos(min(1.0, RE / cr)); if (!ground) return;
    V3 U = camP / camR, sh = norm(sun - U * dot(sun, U)), sd = cross(U, sh); S.assign(SW * SH, F3(0.f));
    parallelFor(SH, [&](int j) { double v = (j + 0.0) / (SH - 1) * 2 - 1, el = v < 0 ? -dip - v * v * (PI / 2 - dip) : -dip + v * v * (PI / 2 + dip); if (j == SH / 2 || std::fabs(v) < 1e-6) el = -dip + 1e-5; for (int i = 0; i < SW; i++) { double az = PI * i / (SW - 1); V3 d = (sh * std::cos(az) + sd * std::sin(az)) * std::cos(el) + U * std::sin(el); double a, b, t1 = 1e9; if (el < -dip && raySphere(camP, d, RE, a, b) && a > 0) t1 = a; F3 L, Tr; march(camP, d, 0, t1, 40, 1, L, Tr); S[j * SW + i] = L; } }); if (!fog) return;
    FL.assign(size_t(FX) * FY * FZ, F3(0.f)); FT.assign(size_t(FX) * FY * FZ, F3(1.f));
    parallelFor(FY, [&](int y) { for (int x = 0; x < FX; x++) { V3 d = c.dir(c.W * double(x) / (FX - 1), c.H * double(y) / (FY - 1)); F3 L(0.f), Tr(1.f); double pt = 0; for (int k = 0; k < FZ; k++) { double t = 200.0 * std::pow(4000.0, k / double(FZ - 1)); F3 l, tr; march(camP, d, pt, t, 2, 0, l, tr); L += Tr * l; Tr *= tr; pt = t; size_t q = (size_t(k) * FY + y) * FX + x; FL[q] = L; FT[q] = Tr; } } });
}
F3 Atmo::sky(const V3& d) const {
    V3 U = camP / camR; double sl = clampT(dot(d, U), -1.0, 1.0), el = std::asin(sl); V3 h = d - U * sl, sh = sun - U * dot(sun, U); double c = dot(h, sh) / max(1e-12, len(h) * len(sh)), az = std::acos(clampT(c, -1.0, 1.0)); double q = el + dip, v = q < 0 ? -std::sqrt(min(1.0, -q / (PI / 2 - dip))) : std::sqrt(min(1.0, q / (PI / 2 + dip)));
    float fv = float((v * 0.5 + 0.5) * (SH - 1)), mid = (SH - 1) * 0.5f; if (v >= 0) fv = max(fv, mid + 0.51f); else fv = min(fv, mid - 0.51f); return lut2(S, SW, SH, float(az / PI * (SW - 1)), fv);
}
void Atmo::haze(double px, double py, double t, F3& L, F3& Tr) const {
    float u = clampT(float(px / fc.W * (FX - 1)), 0.f, FX - 1.001f), v = clampT(float(py / fc.H * (FY - 1)), 0.f, FY - 1.001f); double k = t <= 200 ? 0 : std::log(t / 200.0) / std::log(4000.0) * (FZ - 1); float f = t < 200 ? float(t / 200) : 1; float w = clampT(float(k), 0.f, FZ - 1.001f);
    int i = int(u), j = int(v), n = int(w); float a = u - i, b = v - j, c = w - n; auto S3 = [&](const vector<F3>& G) { auto P = [&](int z) { const F3* p = &G[(size_t(z) * FY + j) * FX + i]; return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[FX] * (1 - a) + p[FX + 1] * a) * b; }; return P(n) * (1 - c) + P(n + 1) * c; }; L = S3(FL) * f; Tr = mix(F3(1.f), S3(FT), f);
}
void SpaceLut::build(const Atmo& A, const V3& o, int N) { // o — от центра Земли
    double R = len(o); on = R > RE + 24e3; if (!on) return; z = o / R; s = norm(A.sun - z * dot(A.sun, z)); V3 t = cross(z, s); int NI = NA + NB + NC; L.resize(size_t(NI) * NP); T.resize(NI);
    parallelFor(NI, [&](int i) { bool sky = i < NA; double im; if (sky) im = 140e3 * sq(i / double(NA - 1)); else if (i < NA + NB) im = -140e3 * sq(max(2e-3, (i - NA) / double(NB - 1))); else im = -140e3 - (RE - 140e3) * sq((i - NA - NB) / double(NC - 1)); double sn = min(1.0, (RE + im) / R), cs = -std::sqrt(max(0.0, 1 - sn * sn));
        for (int j = 0; j < NP; j++) { double ph = PI * sq(j / double(NP - 1)); V3 d = z * cs + (s * std::cos(ph) + t * std::sin(ph)) * sn; double a, b, t1 = 1e9; if (!sky && raySphere(o, d, RE, a, b) && a > 0) t1 = a; F3 l, tr; A.march(o, d, 0, t1, N, sky ? 0 : 2, l, tr); L[size_t(i) * NP + j] = l; if (!j) T[i] = tr; } });
}
