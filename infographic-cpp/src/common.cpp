#include "common.h"
#include <windows.h>
#include <thread>
#include <atomic>
#include <fstream>
#include <sstream>
#include <chrono>

const SobolTab gSob;
double nowSec() { static LARGE_INTEGER f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q; }(); LARGE_INTEGER c; QueryPerformanceCounter(&c); return double(c.QuadPart) / double(f.QuadPart); }

double cpuSec() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); auto f = [](FILETIME t) { return (double(t.dwHighDateTime) * 4294967296.0 + t.dwLowDateTime) * 1e-7; }; return f(k) + f(u); }
// Пока на машине рендерится другой фильм (файл BUSY.txt), берём не больше 4 потоков и самый низкий приоритет.
int threadCount() {
    bool busy = GetFileAttributesA("BUSY.txt") != INVALID_FILE_ATTRIBUTES;
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    int hw = max(1, int(std::thread::hardware_concurrency()));
    int n = busy ? min(4, hw) : hw;
    if (const char* e = std::getenv("FILM_THREADS")) n = min(n, max(1, atoi(e)));
    return n;
}
static thread_local int tIndex = 31; int threadIndex() { return tIndex; }
void parallelFor(int n, const std::function<void(int)>& fn) {
    int T = min(threadCount(), n); if (T <= 1) { for (int i = 0; i < n; i++) fn(i); return; }
    std::atomic<int> next{0}; vector<std::thread> th;
    for (int t = 0; t < T; t++) th.emplace_back([&, t] { tIndex = min(t, 30); for (int i; (i = next.fetch_add(1)) < n;) fn(i); });
    for (auto& t : th) t.join();
}

F3 hsvShift(const F3& c, float hueDeg, float satMul, float valMul) { // поворот тона вокруг серой оси в линейном RGB
    float a = hueDeg * PIf / 180, cs = std::cos(a), sn = std::sin(a), k = (1 - cs) / 3, q = std::sqrt(1.f / 3) * sn;
    F3 r{c.x * (cs + k) + c.y * (k - q) + c.z * (k + q), c.x * (k + q) + c.y * (cs + k) + c.z * (k - q), c.x * (k - q) + c.y * (k + q) + c.z * (cs + k)};
    float l = lum(r); r = F3(l) + (r - F3(l)) * satMul; return maxv(r * valMul, 0.002f);
}

vector<CamRow> gCam;
void loadCamera(const char* path) {
    std::ifstream in(path); string line; std::getline(in, line); gCam.clear();
    while (std::getline(in, line)) {
        vector<double> v; std::stringstream s(line); string c; while (std::getline(s, c, ',')) v.push_back(atof(c.c_str()));
        if (v.size() < 17) continue;
        gCam.push_back({{v[2], v[3], v[4]}, {v[5], v[6], v[7]}, {v[8], v[9], v[10]}, v[11], {v[12], v[13], v[14]}, v[15], v[16]});
    }
}
CamRow camAt(double f) {
    f = clampT(f, 0.0, double(gCam.size() - 1)); int i = min(int(f), int(gCam.size()) - 2); double k = f - i; const CamRow &a = gCam[i], &b = gCam[i + 1];
    return {mix(a.pos, b.pos, k), mix(a.tgt, b.tgt, k), norm(mix(a.up, b.up, k)), mix(a.fov, b.fov, k), norm(mix(a.sun, b.sun, k)), mix(a.wave, b.wave, k), mix(a.count, b.count, k)};
}
Camera makeCamera(const CamRow& r, int W, int H) {
    Camera c; c.pos = r.pos; c.fw = norm(r.tgt - r.pos); c.rt = norm(cross(c.fw, r.up)); c.up = cross(c.rt, c.fw); c.W = W; c.H = H; c.F = H * 0.5 / std::tan(r.fov * PI / 360); return c;
}
EarthFrame::EarthFrame() {
    double p = 24.75 * PI / 180, l = 55.35 * PI / 180;
    E = {-std::sin(l), std::cos(l), 0}; N = {-std::sin(p) * std::cos(l), -std::sin(p) * std::sin(l), std::cos(p)}; U = {std::cos(p) * std::cos(l), std::cos(p) * std::sin(l), std::sin(p)};
}
const EarthFrame gEarth;

#ifdef PROF
u64 gProf[32], gProfN[32]; struct ProfOut { ~ProfOut() { static const char* N[32] = {"primary", "crowdShade", "shadow", "contactAO", "personSurf", "ground trace", "ground shade", "digits", "city", "labels", "dust", "hero", "heroShade", "map", "sample", "space", "#cells", "#near", "#nearhit", "#build", "#far", "#tiny", "a", "b", "c", "d", "e", "f", "g", "h", "i", "j"}; for (int i = 0; i < 32; i++) if (gProfN[i]) printf("%-14s n %10llu  avg %7.0f cyc  total %6.2f Gcyc\n", N[i], (unsigned long long)gProfN[i], double(gProf[i]) / gProfN[i], gProf[i] * 1e-9); } } gProfOut;
#endif
