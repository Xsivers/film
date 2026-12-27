// Общая математика: векторы, случайные числа, шум, цвет, поток задач. Только стандартная библиотека.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
#include <functional>
#include <immintrin.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
using std::min; using std::max; using std::vector; using std::string;
constexpr double PI = 3.14159265358979323846; constexpr float PIf = 3.14159265f;
constexpr double RE = 6371000.0;                       // радиус Земли, м
constexpr double CUBE = 1440.0, HALF = 720.0;

template <class T> struct Vec3 {
    T x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(T a) : x(a), y(a), z(a) {}
    Vec3(T a, T b, T c) : x(a), y(b), z(c) {}
    template <class U> explicit Vec3(const Vec3<U>& o) : x(T(o.x)), y(T(o.y)), z(T(o.z)) {}
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3 operator/(const Vec3& o) const { return {x / o.x, y / o.y, z / o.z}; }
    Vec3 operator*(T s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(T s) const { T k = T(1) / s; return {x * k, y * k, z * k}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(const Vec3& o) { x *= o.x; y *= o.y; z *= o.z; return *this; }
    Vec3& operator*=(T s) { x *= s; y *= s; z *= s; return *this; }
    T& operator[](int i) { return (&x)[i]; }
    const T& operator[](int i) const { return (&x)[i]; }
};
template <class T> inline Vec3<T> operator*(T s, const Vec3<T>& v) { return v * s; }
template <class T> inline T dot(const Vec3<T>& a, const Vec3<T>& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
template <class T> inline Vec3<T> cross(const Vec3<T>& a, const Vec3<T>& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
template <class T> inline T len(const Vec3<T>& a) { return std::sqrt(dot(a, a)); }
template <class T> inline Vec3<T> norm(const Vec3<T>& a) { T l = len(a); return l > 0 ? a / l : a; }
typedef Vec3<double> V3; typedef Vec3<float> F3;

template <class T> inline T clampT(T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
inline float sat(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
inline double sat(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
inline F3 mix(const F3& a, const F3& b, float t) { return a + (b - a) * t; }
inline V3 mix(const V3& a, const V3& b, double t) { return a + (b - a) * t; }
inline float sstep(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
inline double sstep(double a, double b, double x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
inline float smoother(float x) { x = sat(x); return x * x * x * (x * (x * 6 - 15) + 10); }
inline float sq(float x) { return x * x; }
inline float cover_(float d, float w) { return sat(0.5f - d / max(w, 1e-5f)); }   // мягкая граница рисунка шириной в луч
inline double sq(double x) { return x * x; }
inline float lum(const F3& c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
inline F3 expv(const F3& a) { return {std::exp(a.x), std::exp(a.y), std::exp(a.z)}; }
inline F3 maxv(const F3& a, float m) { return {max(a.x, m), max(a.y, m), max(a.z, m)}; }
inline F3 minv(const F3& a, float m) { return {min(a.x, m), min(a.y, m), min(a.z, m)}; }

// ---------- цвет
inline float srgb2lin(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
inline float lin2srgb(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1 / 2.4f) - 0.055f; }
inline F3 hexlin(u32 h) { return {srgb2lin(((h >> 16) & 255) / 255.f), srgb2lin(((h >> 8) & 255) / 255.f), srgb2lin((h & 255) / 255.f)}; }
F3 hsvShift(const F3& linRGB, float hueDeg, float satMul, float valMul);

// ---------- случайность
inline u32 hashu(u32 x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline u64 hash64(u64 x) { x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ull; x ^= x >> 27; x *= 0x94d049bb133111ebull; x ^= x >> 31; return x; }
inline u32 hash2(u32 a, u32 b) { return hashu(a * 0x9E3779B1u ^ hashu(b + 0x7F4A7C15u)); }
inline u32 hash3(u32 a, u32 b, u32 c) { return hashu(hash2(a, b) ^ (c * 0x85EBCA6Bu + 0x3C6EF372u)); }
inline float u2f(u32 h) { return (h >> 8) * (1.0f / 16777216.0f); }
struct Rng { u64 s; Rng(u64 seed) : s(hash64(seed + 0x9E3779B97F4A7C15ull)) {}
    u32 u() { s += 0x9E3779B97F4A7C15ull; return u32(hash64(s) >> 32); } float f() { return u2f(u()); } };

// Соболь с перемешиванием Оуэна (Burley 2020)
inline u32 revbits(u32 x) { x = __builtin_bswap32(x); x = ((x >> 4) & 0x0f0f0f0fu) | ((x & 0x0f0f0f0fu) << 4); x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2); x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1); return x; }
inline u32 lkhash(u32 x, u32 seed) { x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; return x; }
inline u32 owen(u32 x, u32 seed) { return revbits(lkhash(revbits(x), seed)); }
inline u32 sobol1(u32 i) { u32 r = 0; for (u32 v = 1u << 31; i; i >>= 1, v ^= v >> 1) if (i & 1) r ^= v; return r; }
struct Smp2 { float x, y; };
struct SobolTab { u32 a[256], b[256]; u8 perm[64][256]; SobolTab() { for (u32 i = 0; i < 256; i++) { a[i] = i; b[i] = revbits(sobol1(i)); } for (u32 k = 0; k < 64; k++) for (u32 i = 0; i < 256; i++) perm[k][i] = u8(owen(i, hashu(k * 77 + 5)) & 255); } };
extern const SobolTab gSob;
inline Smp2 sobol2(u32 i, u32 seed) {                     // (0,2)-последовательность; порядок точек перемешан отдельно для каждой пары измерений (64 готовые перестановки Оуэна)
    u32 j = gSob.perm[seed >> 26][i & 255]; u32 a = revbits(lkhash(gSob.a[j], hashu(seed ^ 0xA511E9B3u))), b = revbits(lkhash(gSob.b[j], hashu(seed ^ 0x63D83595u)));
    return {min(u2f(a), 0.99999994f), min(u2f(b), 0.99999994f)};
}

// ---------- шум
struct Noise { // градиентный шум 3D на AVX2: восемь вершин ячейки сразу
    static inline float g3(double X, double Y, double Z, u32 seed) {
        double fx = std::floor(X), fy = std::floor(Y), fz = std::floor(Z);
        return g3i(int32_t(int64_t(fx)), int32_t(int64_t(fy)), int32_t(int64_t(fz)), float(X - fx), float(Y - fy), float(Z - fz), seed);
    }
    static inline float g3i(int ix, int iy, int iz, float x, float y, float z, u32 seed) {
        const __m256i ox = _mm256_setr_epi32(0, 1, 0, 1, 0, 1, 0, 1), oy = _mm256_setr_epi32(0, 0, 1, 1, 0, 0, 1, 1), oz = _mm256_setr_epi32(0, 0, 0, 0, 1, 1, 1, 1);
        __m256i h = _mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(ix), ox), _mm256_set1_epi32(0x9E3779B1));
        h = _mm256_xor_si256(h, _mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(iy), oy), _mm256_set1_epi32(0x85EBCA77)));
        h = _mm256_xor_si256(h, _mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(iz), oz), _mm256_set1_epi32(0xC2B2AE3D)));
        h = _mm256_xor_si256(h, _mm256_set1_epi32(seed * 0x27D4EB2Fu));
        h = _mm256_mullo_epi32(_mm256_xor_si256(h, _mm256_srli_epi32(h, 15)), _mm256_set1_epi32(0x2C1B3C6D));
        h = _mm256_mullo_epi32(_mm256_xor_si256(h, _mm256_srli_epi32(h, 12)), _mm256_set1_epi32(0x297A2D39));
        h = _mm256_xor_si256(h, _mm256_srli_epi32(h, 15));
        // градиент: три знаковых байта из хеша
        __m256 k = _mm256_set1_ps(1.0f / 512.0f);
        __m256 gx = _mm256_mul_ps(_mm256_cvtepi32_ps(_mm256_sub_epi32(_mm256_and_si256(h, _mm256_set1_epi32(1023)), _mm256_set1_epi32(512))), k);
        __m256 gy = _mm256_mul_ps(_mm256_cvtepi32_ps(_mm256_sub_epi32(_mm256_and_si256(_mm256_srli_epi32(h, 10), _mm256_set1_epi32(1023)), _mm256_set1_epi32(512))), k);
        __m256 gz = _mm256_mul_ps(_mm256_cvtepi32_ps(_mm256_sub_epi32(_mm256_and_si256(_mm256_srli_epi32(h, 20), _mm256_set1_epi32(1023)), _mm256_set1_epi32(512))), k);
        __m256 dx = _mm256_sub_ps(_mm256_set1_ps(x), _mm256_cvtepi32_ps(ox)), dy = _mm256_sub_ps(_mm256_set1_ps(y), _mm256_cvtepi32_ps(oy)), dz = _mm256_sub_ps(_mm256_set1_ps(z), _mm256_cvtepi32_ps(oz));
        __m256 v = _mm256_fmadd_ps(gx, dx, _mm256_fmadd_ps(gy, dy, _mm256_mul_ps(gz, dz)));
        float u = x * x * x * (x * (x * 6 - 15) + 10), w = y * y * y * (y * (y * 6 - 15) + 10), s = z * z * z * (z * (z * 6 - 15) + 10);
        __m128 lo = _mm256_castps256_ps128(v), hi = _mm256_extractf128_ps(v, 1);
        __m128 a = _mm_add_ps(lo, _mm_mul_ps(_mm_set1_ps(s), _mm_sub_ps(hi, lo)));                       // z
        __m128 b = _mm_add_ps(a, _mm_mul_ps(_mm_set1_ps(w), _mm_sub_ps(_mm_movehl_ps(a, a), a)));       // y
        float p = _mm_cvtss_f32(b), q = _mm_cvtss_f32(_mm_shuffle_ps(b, b, 1));
        return (p + (q - p) * u) * 1.45f;                                                              // примерно −1…1
    }
    static inline float g2(double X, double Y, u32 seed) {   // градиентный шум 2D
        double fx = std::floor(X), fy = std::floor(Y); int ix = int32_t(int64_t(fx)), iy = int32_t(int64_t(fy)); float x = float(X - fx), y = float(Y - fy);
        const __m128i ox = _mm_setr_epi32(0, 1, 0, 1), oy = _mm_setr_epi32(0, 0, 1, 1);
        __m128i h = _mm_mullo_epi32(_mm_add_epi32(_mm_set1_epi32(ix), ox), _mm_set1_epi32(0x9E3779B1));
        h = _mm_xor_si128(h, _mm_mullo_epi32(_mm_add_epi32(_mm_set1_epi32(iy), oy), _mm_set1_epi32(0x85EBCA77)));
        h = _mm_xor_si128(h, _mm_set1_epi32(seed * 0x27D4EB2Fu));
        h = _mm_mullo_epi32(_mm_xor_si128(h, _mm_srli_epi32(h, 15)), _mm_set1_epi32(0x2C1B3C6D));
        h = _mm_mullo_epi32(_mm_xor_si128(h, _mm_srli_epi32(h, 12)), _mm_set1_epi32(0x297A2D39));
        h = _mm_xor_si128(h, _mm_srli_epi32(h, 15));
        __m128 k = _mm_set1_ps(1.0f / 512.0f);
        __m128 gx = _mm_mul_ps(_mm_cvtepi32_ps(_mm_sub_epi32(_mm_and_si128(h, _mm_set1_epi32(1023)), _mm_set1_epi32(512))), k);
        __m128 gy = _mm_mul_ps(_mm_cvtepi32_ps(_mm_sub_epi32(_mm_and_si128(_mm_srli_epi32(h, 10), _mm_set1_epi32(1023)), _mm_set1_epi32(512))), k);
        __m128 v = _mm_add_ps(_mm_mul_ps(gx, _mm_sub_ps(_mm_set1_ps(x), _mm_cvtepi32_ps(ox))), _mm_mul_ps(gy, _mm_sub_ps(_mm_set1_ps(y), _mm_cvtepi32_ps(oy))));
        float u = x * x * x * (x * (x * 6 - 15) + 10), w = y * y * y * (y * (y * 6 - 15) + 10);
        __m128 b = _mm_add_ps(v, _mm_mul_ps(_mm_set1_ps(w), _mm_sub_ps(_mm_movehl_ps(v, v), v)));
        float p = _mm_cvtss_f32(b), q = _mm_cvtss_f32(_mm_shuffle_ps(b, b, 1));
        return (p + (q - p) * u) * 1.6f;
    }
};
inline float fbm3(double x, double y, double z, int oct, u32 seed, float gain = 0.5f, float lac = 2.03f) {
    float a = 0.5f, s = 0; for (int i = 0; i < oct; i++) { s += a * Noise::g3(x, y, z, seed + i * 17); x = x * lac + 13.7; y = y * lac - 7.3; z = z * lac + 3.1; a *= gain; } return s;
}
inline float fbm2(double x, double y, int oct, u32 seed, float gain = 0.5f, float lac = 2.03f) {
    float a = 0.5f, s = 0; for (int i = 0; i < oct; i++) { s += a * Noise::g2(x, y, seed + i * 17); double nx = (x * 0.8 - y * 0.6) * lac + 13.7, ny = (x * 0.6 + y * 0.8) * lac - 7.3; x = nx; y = ny; a *= gain; } return s;
}

// ---------- задачи в потоках
int  threadCount();                                             // решает сама: файл BUSY → 4 потока и низкий приоритет
void parallelFor(int n, const std::function<void(int)>& fn);    // динамическая раздача
int threadIndex();                                              // номер рабочего потока 0…31
double nowSec(); double cpuSec();                               // часы и время процессора

// ---------- камера
struct CamRow { V3 pos, tgt, up; double fov; V3 sun; double wave; double count; };
struct Camera { V3 pos, fw, rt, up; double F; int W, H;        // F — фокусное в пикселях
    bool project(const V3& p, double& x, double& y, double* z = nullptr) const { V3 v = p - pos; double d = dot(v, fw); if (z) *z = d; if (d <= 1e-9) return false; x = W * 0.5 + F * dot(v, rt) / d; y = H * 0.5 - F * dot(v, up) / d; return true; }
    V3 dir(double px, double py) const { return norm(fw * F + rt * (px - W * 0.5) - up * (py - H * 0.5)); } };
extern vector<CamRow> gCam;
void loadCamera(const char* path);
CamRow camAt(double f);                                         // линейно между соседними строками
Camera makeCamera(const CamRow& r, int W, int H);

// ---------- система координат Земли
struct EarthFrame { V3 E, N, U; EarthFrame(); V3 toGeo(const V3& w) const { return {w.x * E.x + w.y * N.x + w.z * U.x, w.x * E.y + w.y * N.y + w.z * U.y, w.x * E.z + w.y * N.z + w.z * U.z}; }
    V3 toLocal(const V3& g) const { return {dot(g, E), dot(g, N), dot(g, U)}; } };
extern const EarthFrame gEarth;

// ---------- такты по участкам (только для отладки скорости, включается ключом сборки PROF)
#ifdef PROF
extern u64 gProf[32], gProfN[32]; struct Tick { int k; u64 t; Tick(int k) : k(k), t(__rdtsc()) {} ~Tick() { u64 d = __rdtsc() - t; __atomic_fetch_add(&gProf[k], d, __ATOMIC_RELAXED); __atomic_fetch_add(&gProfN[k], 1, __ATOMIC_RELAXED); } };
#define TICK(k) Tick tick_##k(k)
#define COUNT(k) __atomic_fetch_add(&gProfN[k], 1, __ATOMIC_RELAXED)
#else
#define TICK(k)
#define COUNT(k)
#endif
