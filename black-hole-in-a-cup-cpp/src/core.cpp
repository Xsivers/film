#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include "core.h"
int g_threads = 4, g_allowed = 4;
V2 g_seq[SEQ_D][SEQ_N];
float g_bn[BN * BN];
u16 g_bnOff[SEQ_D * 2][2];
std::atomic<bool> g_short{true}; static std::atomic<bool> g_busy{false};
// Other programs of a higher priority may hold most of the machine. A loop that ends with a meeting of all threads must not wait for threads that get no processor.
void freeThreads() {
  static const int LEAST = getenv("COFFEE_LEAST") ? atoi(getenv("COFFEE_LEAST")) : 4;
  static u64 b0 = 0, t0 = 0, m0 = 0; FILETIME i, k, u, a, b, pk, pu; if (!GetSystemTimes(&i, &k, &u)) return; GetProcessTimes(GetCurrentProcess(), &a, &b, &pk, &pu); auto q = [](FILETIME f) { return (u64(f.dwHighDateTime) << 32) | f.dwLowDateTime; };
  const int N = omp_get_num_procs(); const u64 t = q(k) + q(u), busy = t - q(i), m = q(pk) + q(pu); if (!t0) { t0 = t; b0 = busy; m0 = m; g_threads = g_allowed; return; }   // kernel time holds the idle time too
  if (t - t0 > u64(N) * 3000000) { double other = (double(busy - b0) - double(m - m0)) / double(t - t0) * N; g_threads = int(std::lround(N - other)); g_busy = other > 3; t0 = t; b0 = busy; m0 = m; } g_threads = g_threads = std::clamp(g_threads, std::min(LEAST, g_allowed), g_allowed); }
// Windows keeps a ready thread in the queue of one group of processors. If a stronger program holds that group, the thread waits there for seconds while another group has time to spare.
// So on a loaded machine a watch looks thirty times a second at the short loops and puts every thread that has not moved on into the next queue. It changes the place in line, not the priority of the work.
static DWORD WINAPI watchLoop(void*) {
  struct T { DWORD id; HANDLE h; ULONG64 c; int g; bool moved, seen; }; std::vector<T> v; const DWORD self = GetCurrentThreadId(), pid = GetCurrentProcessId(); const int N = omp_get_num_procs(), G = std::max(1, N / 4); const DWORD_PTR all = (DWORD_PTR(1) << N) - 1;
  for (int tick = 0;; tick++) { Sleep(33); if (!g_busy && v.empty()) { tick = -1; continue; }
    if (tick % 15 == 0) { for (auto& t : v) t.seen = false; HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0); THREADENTRY32 e; e.dwSize = sizeof e; if (s != INVALID_HANDLE_VALUE) { for (BOOL ok = Thread32First(s, &e); ok; ok = Thread32Next(s, &e)) if (e.th32OwnerProcessID == pid && e.th32ThreadID != self) { bool have = false; for (auto& t : v) if (t.id == e.th32ThreadID) have = t.seen = true; if (!have) if (HANDLE h = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SET_INFORMATION, FALSE, e.th32ThreadID)) v.push_back({e.th32ThreadID, h, 0, int(v.size()), false, true}); } CloseHandle(s); }
      std::erase_if(v, [](T& t) { if (!t.seen) CloseHandle(t.h); return !t.seen; }); }
    const bool act = g_busy && g_short; for (auto& t : v) { ULONG64 c = 0; if (!QueryThreadCycleTime(t.h, &c)) continue; const bool still = c == t.c; t.c = c; if (act && still) { t.g = (t.g + 1) % G; SetThreadAffinityMask(t.h, DWORD_PTR(15) << (4 * t.g)); t.moved = true; } else if (!act && t.moved) { SetThreadAffinityMask(t.h, all); t.moved = false; } } } }
void startWatch() { if (omp_get_num_procs() < 8 || getenv("NOWATCH")) return; if (HANDLE h = CreateThread(nullptr, 0, watchLoop, nullptr, 0, nullptr)) { SetThreadPriority(h, THREAD_PRIORITY_TIME_CRITICAL); CloseHandle(h); } }
double cpuSec() { FILETIME a, b, k, u; GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); auto s = [](FILETIME f) { return double((u64(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-7; }; return s(k) + s(u); }

float keys(std::initializer_list<Key> kk, float t) {
  const Key* k = kk.begin(); int n = int(kk.size());
  if (t <= k[0].t) return k[0].v;
  if (t >= k[n - 1].t) return k[n - 1].v;
  int i = 0; while (i < n - 2 && t > k[i + 1].t) i++;
  auto slope = [&](int a) { return (k[a + 1].v - k[a].v) / (k[a + 1].t - k[a].t); };
  auto tang = [&](int a) -> float {
    if (a == 0 || a == n - 1) return 0;                       // rest at both ends
    float s0 = slope(a - 1), s1 = slope(a); if (s0 * s1 <= 0) return 0;
    float h0 = k[a].t - k[a - 1].t, h1 = k[a + 1].t - k[a].t;
    float w1 = 2 * h1 + h0, w2 = h1 + 2 * h0; return (w1 + w2) / (w1 / s0 + w2 / s1);
  };
  float h = k[i + 1].t - k[i].t, u = (t - k[i].t) / h, m0 = tang(i) * h, m1 = tang(i + 1) * h;
  float u2 = u * u, u3 = u2 * u;
  return (2 * u3 - 3 * u2 + 1) * k[i].v + (u3 - 2 * u2 + u) * m0 + (-2 * u3 + 3 * u2) * k[i + 1].v + (u3 - u2) * m1;
}

static u32 rev(u32 x) { x = (x << 16) | (x >> 16); x = ((x & 0x00ff00ffu) << 8) | ((x & 0xff00ff00u) >> 8); x = ((x & 0x0f0f0f0fu) << 4) | ((x & 0xf0f0f0f0u) >> 4); x = ((x & 0x33333333u) << 2) | ((x & 0xccccccccu) >> 2); x = ((x & 0x55555555u) << 1) | ((x & 0xaaaaaaaau) >> 1); return x; }
static u32 lk(u32 x, u32 s) { x += s; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; return x; }
static u32 owen(u32 x, u32 s) { return rev(lk(rev(x), s)); }
static u32 sob1(u32 i) { u32 r = 0; for (u32 v = 1u << 31; i; i >>= 1, v ^= v >> 1) if (i & 1) r ^= v; return r; }

// void and cluster (Ulichney): a tile whose error is all high frequency
static void blueNoise() {
  const int N = BN * BN; std::vector<float> e(N, 0.f); std::vector<u8> on(N, 0); std::vector<int> rank(N, 0);
  const int R = 7; const float S = 1.9f; float K[2 * R + 1][2 * R + 1];
  for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) K[j + R][i + R] = std::exp(-(i * i + j * j) / (2 * S * S));
  auto put = [&](int p, float sg) { int x = p % BN, y = p / BN; for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) e[((y + j) & (BN - 1)) * BN + ((x + i) & (BN - 1))] += sg * K[j + R][i + R]; };
  auto tight = [&]() { int b = -1; float v = -1; for (int i = 0; i < N; i++) if (on[i] && e[i] > v) { v = e[i]; b = i; } return b; };
  auto voidp = [&]() { int b = -1; float v = 1e9f; for (int i = 0; i < N; i++) if (!on[i] && e[i] < v) { v = e[i]; b = i; } return b; };
  Rng r(5); int ones = N / 10; for (int c = 0; c < ones;) { int p = r.next() % N; if (!on[p]) { on[p] = 1; put(p, 1); c++; } }
  for (int it = 0; it < 4000; it++) { int a = tight(); on[a] = 0; put(a, -1); int b = voidp(); on[b] = 1; put(b, 1); if (a == b) break; }
  auto on0 = on; auto e0 = e;
  for (int k = ones - 1; k >= 0; k--) { int a = tight(); on[a] = 0; put(a, -1); rank[a] = k; }
  on = on0; e = e0;
  for (int k = ones; k < N; k++) { int a = voidp(); on[a] = 1; put(a, 1); rank[a] = k; }
  for (int i = 0; i < N; i++) g_bn[i] = (rank[i] + 0.5f) / N;
}

void initSampling(const std::string& dir) {
  std::string f = dir + "/bluenoise.bin";
  if (FILE* p = fopen(f.c_str(), "rb")) { size_t n = fread(g_bn, 4, BN * BN, p); fclose(p); if (n != size_t(BN * BN)) blueNoise(); }
  else { blueNoise(); if (FILE* q = fopen(f.c_str(), "wb")) { fwrite(g_bn, 4, BN * BN, q); fclose(q); } }
  for (int d = 0; d < SEQ_D; d++) {
    u32 s = hashu(d * 97 + 13);
    for (int i = 0; i < SEQ_N; i++) {
      u32 j = d == 0 ? u32(i) : (owen(u32(i) << 24, s) >> 24);
      // index shuffled in nested order, so every power of two prefix stays a net
      j = d == 0 ? j : (rev(lk(rev(u32(i)), s)) & 255);
      g_seq[d][i] = {owen(rev(j), hashu(s + 1)) * 2.3283064e-10f, owen(sob1(j), hashu(s + 2)) * 2.3283064e-10f};
    }
    for (int k = 0; k < 2; k++) { g_bnOff[2 * d + k][0] = u16(hashu(d * 31 + k * 7 + 1) & 127); g_bnOff[2 * d + k][1] = u16(hashu(d * 57 + k * 11 + 5) & 127); }
  }
}
