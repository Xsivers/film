// core.h - vectors, noise, sampling, easing. No library but the standard one.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <vector>
#include <atomic>
#include <array>
#include <string>
#include <functional>
#include <chrono>
#include <thread>
#include <initializer_list>
#include <immintrin.h>
#include <omp.h>

typedef uint32_t u32; typedef uint64_t u64; typedef uint8_t u8; typedef uint16_t u16;
constexpr float PI = 3.14159265358979f, TAU = 2 * PI, BIG = 1e30f;

// The library functions of this compiler are slow (they run on the old x87 unit). These are inline and good to about one part in a million.
inline float fexp(float x) { x = std::min(std::max(x, -87.f), 88.f) * 1.44269504f; float k = std::floor(x + .5f), f = x - k; float p = 1.f + f * (.693147182f + f * (.240226507f + f * (.0555041087f + f * (.00961812911f + f * (.00133335581f + f * .000154035304f))))); u32 b = u32(int(k) + 127) << 23; float s; memcpy(&s, &b, 4); return p * s; }
inline float flog(float x) { u32 b; x = std::max(x, 1e-37f); memcpy(&b, &x, 4); int e = int((b - 0x3f3504f3u) & 0xff800000u) >> 23; b -= u32(e) << 23; float m; memcpy(&m, &b, 4); float s = (m - 1) / (m + 1), z = s * s; return 2 * s * (1 + z * (.333333333f + z * (.2f + z * (.142857143f + z * .111111111f)))) + e * .693147181f; }
inline float fpow(float x, float p) { return x <= 0 ? 0.f : fexp(p * flog(x)); }
struct SC { float s, c; };
inline SC fsincos(float x) { float k = std::floor(x * .636619772f + .5f), r = (x - k * 1.57079625f) - k * 7.54978995e-8f, z = r * r; float s = r * (1 + z * (-.166666667f + z * (.00833333333f + z * (-.000198412698f + z * 2.75573192e-6f)))), c = 1 + z * (-.5f + z * (.0416666667f + z * (-.00138888889f + z * 2.48015873e-5f))); int q = int(k) & 3; float a = (q & 1) ? c : s, b = (q & 1) ? s : c; return {(q & 2) ? -a : a, ((q + 1) & 2) ? -b : b}; }
inline float fsin(float x) { return fsincos(x).s; }
inline float fcos(float x) { return fsincos(x).c; }
inline float fatan2(float y, float x) { float ax = std::fabs(x), ay = std::fabs(y), hi = std::max(ax, ay), lo = std::min(ax, ay); if (hi <= 0) return 0; float a = lo / hi, o = 0; if (a > .414213562f) { a = (a - 1) / (a + 1); o = .785398163f; } float z = a * a; float r = o + a * (1 + z * (-.333333333f + z * (.2f + z * (-.142857143f + z * (.111111111f + z * (-.0909090909f + z * .0769230769f)))))); if (ay > ax) r = 1.57079633f - r; if (x < 0) r = 3.14159265f - r; return std::copysign(r, y); }
inline float facos(float x) { x = std::min(std::max(x, -1.f), 1.f); return fatan2(std::sqrt(std::max(0.f, 1 - x * x)), x); }
inline float fasin(float x) { x = std::min(std::max(x, -1.f), 1.f); return fatan2(x, std::sqrt(std::max(0.f, 1 - x * x))); }
inline float p5(float x) { float q = x * x; return q * q * x; }

struct V2 { float x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float len(V2 a) { return std::sqrt(dot(a, a)); }

struct V3 {
  float x, y, z;
  constexpr V3() : x(0), y(0), z(0) {}
  constexpr V3(float a) : x(a), y(a), z(a) {}
  constexpr V3(float a, float b, float c) : x(a), y(b), z(c) {}
  float& operator[](int i) { return (&x)[i]; }
  float operator[](int i) const { return (&x)[i]; }
  V3& operator+=(V3 b) { x += b.x; y += b.y; z += b.z; return *this; }
  V3& operator-=(V3 b) { x -= b.x; y -= b.y; z -= b.z; return *this; }
  V3& operator*=(V3 b) { x *= b.x; y *= b.y; z *= b.z; return *this; }
  V3& operator*=(float b) { x *= b; y *= b; z *= b; return *this; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 operator/(V3 a, V3 b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(float s, V3 a) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator/(V3 a, float s) { float k = 1 / s; return {a.x * k, a.y * k, a.z * k}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len2(V3 a) { return dot(a, a); }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = dot(a, a); return l > 0 ? a * (1 / std::sqrt(l)) : V3(0, 0, 1); }
inline float maxc(V3 a) { return std::max(a.x, std::max(a.y, a.z)); }
inline float lum(V3 a) { return 0.2126f * a.x + 0.7152f * a.y + 0.0722f * a.z; }
inline V3 vmin(V3 a, V3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline V3 vmax(V3 a, V3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline V3 vexp(V3 a) { return {fexp(a.x), fexp(a.y), fexp(a.z)}; }
inline V3 vpow(V3 a, float p) { return {fpow(a.x, p), fpow(a.y, p), fpow(a.z, p)}; }
inline V3 refl(V3 d, V3 n) { return d - n * (2 * dot(d, n)); }

struct H3 { u16 x = 0, y = 0, z = 0; };   // three half floats
inline H3 pack(V3 a) { __m128i h = _mm_cvtps_ph(_mm_set_ps(0, a.z, a.y, a.x), 0); H3 r; r.x = u16(_mm_extract_epi16(h, 0)); r.y = u16(_mm_extract_epi16(h, 1)); r.z = u16(_mm_extract_epi16(h, 2)); return r; }
inline V3 unpack(H3 a) { alignas(16) float f[4]; _mm_store_ps(f, _mm_cvtph_ps(_mm_set_epi16(0, 0, 0, 0, 0, short(a.z), short(a.y), short(a.x)))); return {f[0], f[1], f[2]}; }

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float sat(float x) { return clampf(x, 0, 1); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 mix(V3 a, V3 b, V3 t) { return a + (b - a) * t; }
inline float lin(float a, float b, float x) { return sat((x - a) / (b - a)); }          // 0..1 ramp
inline float smooth(float a, float b, float x) { float t = lin(a, b, x); return t * t * (3 - 2 * t); }
inline float smoother(float a, float b, float x) { float t = lin(a, b, x); return t * t * t * (t * (6 * t - 15) + 10); }
inline float sq(float x) { return x * x; }
inline float fract(float x) { return x - std::floor(x); }
inline float gauss(float x, float s) { return fexp(-0.5f * sq(x / s)); }

// orthonormal basis
inline void basis(V3 n, V3& a, V3& b) {
  float s = std::copysign(1.f, n.z), k = -1.f / (s + n.z), m = n.x * n.y * k;
  a = V3(1 + s * n.x * n.x * k, s * m, -s * n.x); b = V3(m, s + n.y * n.y * k, -n.y);
}
inline V3 rotAxis(V3 v, V3 k, float a) { float c = fcos(a), s = fsin(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }

// ---------- monotone cubic keyframes ----------
struct Key { float t, v; };
float keys(std::initializer_list<Key> k, float t);

// ---------- hashing, noise ----------
inline u32 hashu(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline u32 hash3i(int x, int y, int z) {
  u32 h = u32(x) * 0x8da6b343u ^ u32(y) * 0xd8163841u ^ u32(z) * 0xcb1ab31fu;
  h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h;
}
inline float h01(u32 h) { return (h >> 8) * (1.f / 16777216.f); }
inline float rnd1(int a, int b = 0, int c = 0) { return h01(hashu(hash3i(a, b, c))); }
inline V3 rnd3(int a, int b = 0, int c = 0) { u32 h = hash3i(a, b, c); return {h01(hashu(h)), h01(hashu(h + 0x9e3779b9u)), h01(hashu(h + 0x3c6ef372u))}; }
inline float grad3(u32 h, float x, float y, float z) {
  h &= 15; float u = h < 8 ? x : y, v = h < 4 ? y : ((h == 12 || h == 14) ? x : z);
  return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}
inline float noise(V3 p) {  // gradient noise, about -1..1; the eight corners at once
  float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z), x = p.x - fx, y = p.y - fy, z = p.z - fz;
  float u = x * x * x * (x * (x * 6 - 15) + 10), v = y * y * y * (y * (y * 6 - 15) + 10), w = z * z * z * (z * (z * 6 - 15) + 10);
  constexpr u32 A = 0x8da6b343u, B = 0xd8163841u, C = 0xcb1ab31fu; auto S = [](u32 q) { return _mm256_set1_epi32(int(q)); };
  __m256i h = _mm256_xor_si256(_mm256_xor_si256(_mm256_add_epi32(S(u32(int(fx)) * A), _mm256_setr_epi32(0, int(A), 0, int(A), 0, int(A), 0, int(A))), _mm256_add_epi32(S(u32(int(fy)) * B), _mm256_setr_epi32(0, 0, int(B), int(B), 0, 0, int(B), int(B)))), _mm256_add_epi32(S(u32(int(fz)) * C), _mm256_setr_epi32(0, 0, 0, 0, int(C), int(C), int(C), int(C))));
  h = _mm256_xor_si256(h, _mm256_srli_epi32(h, 13)); h = _mm256_mullo_epi32(h, S(0x5bd1e995u)); h = _mm256_and_si256(_mm256_xor_si256(h, _mm256_srli_epi32(h, 15)), S(15));
  __m256 X = _mm256_sub_ps(_mm256_set1_ps(x), _mm256_setr_ps(0, 1, 0, 1, 0, 1, 0, 1)), Y = _mm256_sub_ps(_mm256_set1_ps(y), _mm256_setr_ps(0, 0, 1, 1, 0, 0, 1, 1)), Z = _mm256_sub_ps(_mm256_set1_ps(z), _mm256_setr_ps(0, 0, 0, 0, 1, 1, 1, 1));
  __m256 a = _mm256_blendv_ps(Y, X, _mm256_castsi256_ps(_mm256_cmpgt_epi32(S(8), h))), b = _mm256_blendv_ps(_mm256_blendv_ps(Z, X, _mm256_castsi256_ps(_mm256_cmpeq_epi32(_mm256_and_si256(h, S(13)), S(12)))), Y, _mm256_castsi256_ps(_mm256_cmpgt_epi32(S(4), h)));
  a = _mm256_xor_ps(a, _mm256_castsi256_ps(_mm256_slli_epi32(h, 31))); b = _mm256_xor_ps(b, _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_and_si256(h, S(2)), 30)));
  __m256 k = _mm256_mul_ps(_mm256_blend_ps(_mm256_set1_ps(1 - u), _mm256_set1_ps(u), 0xaa), _mm256_mul_ps(_mm256_blend_ps(_mm256_set1_ps(1 - v), _mm256_set1_ps(v), 0xcc), _mm256_blend_ps(_mm256_set1_ps(1 - w), _mm256_set1_ps(w), 0xf0)));
  __m256 r = _mm256_mul_ps(_mm256_add_ps(a, b), k); __m128 q = _mm_add_ps(_mm256_castps256_ps128(r), _mm256_extractf128_ps(r, 1)); q = _mm_add_ps(q, _mm_movehl_ps(q, q)); return _mm_cvtss_f32(_mm_add_ss(q, _mm_movehdup_ps(q)));
}
inline float noise(float x, float y = 0.37f, float z = 0.71f) { return noise(V3(x, y, z)); }
inline float fbm(V3 p, int oct = 4, float gain = 0.5f, float lac = 2.03f) {
  float a = 1, s = 0, n = 0;
  for (int i = 0; i < oct; i++) { s += a * noise(p); n += a; a *= gain; p = p * lac + V3(17.3f, 9.1f, 4.7f); }
  return s / n;
}
inline V3 noiseV(V3 p) { return {noise(p), noise(p + V3(31.4f, 7.7f, 12.9f)), noise(p + V3(-11.2f, 47.1f, 23.5f))}; }
// cellular: distance to nearest point, id of the cell
inline float cell(V3 p, u32& id, float* second = nullptr, V3* centre = nullptr) {
  int X = int(std::floor(p.x)), Y = int(std::floor(p.y)), Z = int(std::floor(p.z));
  float d1 = 1e9f, d2 = 1e9f; id = 0;
  for (int k = -1; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    V3 r = rnd3(X + i, Y + j, Z + k); V3 c = V3(float(X + i), float(Y + j), float(Z + k)) + r;
    float d = len2(c - p);
    if (d < d1) { d2 = d1; d1 = d; id = hash3i(X + i, Y + j, Z + k); if (centre) *centre = c; } else if (d < d2) d2 = d;
  }
  if (second) *second = std::sqrt(d2);
  return std::sqrt(d1);
}

// the same, when only points nearer than r matter: looks into the few cells that reach so far
inline float cellNear(V3 p, float r, u32& id) {
  float best = 1e9f; id = 0; for (int k = int(std::floor(p.z - r)); k <= int(std::floor(p.z + r)); k++) for (int j = int(std::floor(p.y - r)); j <= int(std::floor(p.y + r)); j++) for (int i = int(std::floor(p.x - r)); i <= int(std::floor(p.x + r)); i++) { float d = len2(V3(float(i), float(j), float(k)) + rnd3(i, j, k) - p); if (d < best) { best = d; id = hash3i(i, j, k); } }
  return best < r * r ? std::sqrt(best) : 1e9f;
}

// ---------- plain random stream ----------
struct Rng {
  u64 s; explicit Rng(u64 seed = 1) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567ull) { next(); next(); }
  u32 next() { u64 o = s; s = o * 6364136223846793005ull + 1442695040888963407ull; u32 x = u32(((o >> 18) ^ o) >> 27), r = u32(o >> 59); return (x >> r) | (x << ((32 - r) & 31)); }
  float f() { return (next() >> 8) * (1.f / 16777216.f); }
  float f(float a, float b) { return a + (b - a) * f(); }
};

// ---------- low discrepancy points with a blue noise shift per pixel ----------
constexpr int SEQ_N = 256, SEQ_D = 32, BN = 128;
extern V2 g_seq[SEQ_D][SEQ_N];
extern float g_bn[BN * BN];
extern u16 g_bnOff[SEQ_D * 2][2];
void initSampling(const std::string& cacheDir);
struct Sampler {
  int px, py, idx, frame, dim = 0; float fs;
  Sampler(int x, int y, int i, int f) : px(x), py(y), idx(i), frame(f) { fs = fract(f * 0.61803398875f); }
  V2 u2() {
    int d = dim++;
    if (d >= SEQ_D) { u32 h = hashu(hash3i(px * 7919 + idx, py, d * 131 + frame)); return {h01(h), h01(hashu(h + 77))}; }
    V2 q = g_seq[d][idx & (SEQ_N - 1)];
    float a = g_bn[((py + g_bnOff[2 * d][1]) & (BN - 1)) * BN + ((px + g_bnOff[2 * d][0]) & (BN - 1))];
    float b = g_bn[((py + g_bnOff[2 * d + 1][1]) & (BN - 1)) * BN + ((px + g_bnOff[2 * d + 1][0]) & (BN - 1))];
    return {std::min(fract(q.x + a + fs), 0.9999999f), std::min(fract(q.y + b + fs * 1.3247f), 0.9999999f)};
  }
  float u1() { return u2().x; }
};
inline V2 diskMap(V2 u) {  // concentric
  float a = 2 * u.x - 1, b = 2 * u.y - 1; if (a == 0 && b == 0) return {0, 0};
  float r, p; if (std::fabs(a) > std::fabs(b)) { r = a; p = (PI / 4) * (b / a); } else { r = b; p = PI / 2 - (PI / 4) * (a / b); }
  return {r * fcos(p), r * fsin(p)};
}
inline V3 cosDir(V3 n, V2 u) { V2 d = diskMap(u); V3 a, b; basis(n, a, b); float z = std::sqrt(std::max(0.f, 1 - d.x * d.x - d.y * d.y)); return norm(a * d.x + b * d.y + n * z); }

double cpuSec();   // processor time of the whole program so far
struct Timer { std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now(); double s() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); } };

struct Box3 { V3 lo{1e15f}, hi{-1e15f}; void add(V3 p) { lo = vmin(lo, p); hi = vmax(hi, p); } void add(const Box3& b) { lo = vmin(lo, b.lo); hi = vmax(hi, b.hi); } V3 c() const { return (lo + hi) * 0.5f; } float area() const { V3 e = hi - lo; return (e.x < 0) ? 0 : 2 * (e.x * e.y + e.y * e.z + e.z * e.x); } };

extern int g_threads, g_allowed;  // threads for short loops that meet at the end; threads allowed for this frame
void freeThreads();   // short loops use only as many threads as other programs leave free
extern std::atomic<bool> g_short; void startWatch();   // true outside of the long loops over the picture
