#include "steam.h"
#include "room.h"
void Steam::build(const Params& P) {
  float t = P.t; float amt = t < T_POP ? smooth(4.1f, 2.7f, t) : smooth(T_POP + .15f, T_POP + 1.7f, t); on = amt > .01f; if (!on) return; d.assign(size_t(nx) * ny * nz, 0.f); l.assign(d.size(), V3());
  // the vapour rises at 7.5 cm/s; when the funnel opens it is drawn down again and turns
  float s = t < T_POP ? t : t - T_POP + 20; float rise = 7.5f * s, tw = 0, squeeze = 1; if (t < T_POP && t > 2.3f) { float u = t - 2.3f; rise = 7.5f * 2.3f + 7.5f * u - 9.f * u * u; tw = 1.5f * u * u; squeeze = 1 - .45f * smooth(2.5f, 4.f, t); }
  float puff = t >= T_POP ? fexp(-(t - T_POP) * 1.6f) : 0;
#pragma omp parallel for schedule(dynamic, 2) num_threads(g_threads)
  for (int k = 0; k < nz; k++) for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
    V3 p(lo.x + (hi.x - lo.x) * (i + .5f) / nx, lo.y + (hi.y - lo.y) * (j + .5f) / ny, lo.z + (hi.z - lo.z) * (k + .5f) / nz); float h = p.z - 6.2f; float x = p.x - .10f * h - .35f * fsin(h * .28f - s * .9f) * lin(0, 8, h), y = p.y - .05f * h; float a = tw * fexp(-h * .12f); float c = fcos(a), sn = fsin(a); float X = (x * c + y * sn) / squeeze, Y = (-x * sn + y * c) / squeeze;
    float R = 2.9f + .085f * h, r2 = (X * X + Y * Y) / (R * R); if (r2 > 2.2f) continue; float env = fexp(-r2 * 1.5f) * smooth(0, .8f, h) * smooth(20.f, 6.f, h) * smooth(2.2f, 1.4f, r2); if (env < .004f) continue;
    V3 q(X * .30f, Y * .30f, h * .15f - rise * .15f); float g = .25f + .95f * smooth(0, 9, h); V3 w = noiseV(V3(q.x, q.y, q.z) * .8f + V3(0, 0, s * .10f)) * (g * .9f) + noiseV(q * 2.1f + V3(5, 1, s * .16f)) * (g * .32f); q = q + w;
    float n = noise(q * 1.45f + V3(3, 7, s * .12f)), n2 = noise(q * 2.3f + V3(13, 2, s * .1f)); float sheet = fexp(-sq(n / .085f)) * smooth(-.25f, .35f, noise(q * .9f + V3(21, 5, 0))) + .55f * fexp(-sq(n2 / .10f)) * smooth(0.f, .45f, n + .15f); float base = .10f + .20f * smooth(-.2f, .6f, noise(q * .7f));
    float v = env * (sheet + base * .5f) * amt * (1 + 2 * puff); if (v < .002f) continue; size_t id = (size_t(k) * ny + j) * nx + i; d[id] = v * .085f;
    V3 e(0); for (int u = 0; u < 4; u++) e += room::sunThrough(P, p, {(u & 1) * .5f + .25f, (u >> 1) * .5f + .25f}); l[id] = e * (.25f * .105f) + V3(.62f, .68f, .78f) * (P.sky * .55f);
  }
}
void Steam::march(V3 o, V3 dir, float tmax, float jit, V3& L, float& T) const {
  if (!on) return; float t0 = 0, t1 = tmax; for (int c = 0; c < 3; c++) { float iv = 1 / (std::fabs(dir[c]) < 1e-6f ? 1e-6f : dir[c]); float a = (lo[c] - o[c]) * iv, b = (hi[c] - o[c]) * iv; if (a > b) std::swap(a, b); t0 = std::max(t0, a); t1 = std::min(t1, b); } if (t0 >= t1) return;
  int n = int(clampf((t1 - t0) / .55f, 4, 40)); float ds = (t1 - t0) / n; V3 ex = hi - lo;
  for (int i = 0; i < n; i++) { V3 p = o + dir * (t0 + (i + jit) * ds); float x = clampf((p.x - lo.x) / ex.x * nx - .5f, 0, nx - 1.01f), y = clampf((p.y - lo.y) / ex.y * ny - .5f, 0, ny - 1.01f), z = clampf((p.z - lo.z) / ex.z * nz - .5f, 0, nz - 1.01f); int a = int(x), b = int(y), c = int(z); x -= a; y -= b; z -= c; size_t q = (size_t(c) * ny + b) * nx + a; const size_t sy = nx, sz = size_t(nx) * ny;
    auto I = [&](const float* f) { return mix(mix(mix(f[0], f[1], x), mix(f[sy], f[sy + 1], x), y), mix(mix(f[sz], f[sz + 1], x), mix(f[sz + sy], f[sz + sy + 1], x), y), z); }; float v = I(&d[q]); if (v < 1e-4f) continue; int A = a + (x > jit), Bq = b + (y > .5f), Cq = c + (z > .5f); V3 e = l[(size_t(Cq) * ny + Bq) * nx + A]; float al = 1 - fexp(-v * ds); L += e * (T * al); T *= 1 - al; }
}
