// main.cpp - command line, thread rule, logs
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "render.h"
#include "room.h"
#include "tex.h"
#include "material.h"
#include <ctime>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static bool exists(const std::string& f) { struct _stat64 s; return _stat64(f.c_str(), &s) == 0; }
static int allowedThreads() { int n = 4; if (FILE* f = fopen("THREADS.txt", "r")) { if (fscanf(f, "%d", &n) != 1) n = 4; fclose(f); } if (exists("BUSY.txt")) n = std::min(n, 4); if (const char* e = getenv("COFFEE_THREADS")) n = std::min(n, std::max(1, atoi(e))); return std::min(n, omp_get_num_procs()); }
static int waitThreads() { int n; while ((n = allowedThreads()) <= 0) Sleep(5000); return n; }
static std::string now() { char b[32]; time_t t = time(nullptr); strftime(b, 32, "%Y-%m-%d %H:%M:%S", localtime(&t)); return b; }
struct RunLog {
  std::string file, start, tail; int frames = 0, thr = 0; std::string kind, q; int w, h, a, b; Timer tm; DWORD pid = GetCurrentProcessId();
  // the line is written at the start and renewed after every frame, so a stopped run is counted too
  void write() {
    HANDLE m = CreateMutexA(nullptr, FALSE, "coffee_runs_csv"); WaitForSingleObject(m, 5000); std::vector<std::string> L; { std::ifstream f(file); std::string s; while (std::getline(f, s)) if (!s.empty()) L.push_back(s); }
    if (L.empty()) L.push_back("start,kind,width,height,quality,first,last,frames,seconds,device,threads"); char s[400]; std::string head = start + "," + kind + "," + std::to_string(w) + "," + std::to_string(h) + "," + q + "," + std::to_string(a) + "," + std::to_string(b) + ",";
    snprintf(s, 400, "%s%d,%.1f,cpu,%d", head.c_str(), frames, tm.s(), thr); bool ok = false; for (auto& l : L) if (l.compare(0, head.size(), head) == 0) { l = s; ok = true; } if (!ok) L.push_back(s);
    { std::ofstream f(file, std::ios::trunc); for (auto& l : L) f << l << "\n"; } ReleaseMutex(m); CloseHandle(m); }
};
int main(int argc, char** argv) {
  SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); setvbuf(stdout, nullptr, _IOLBF, 1024);
  if (argc < 7) { printf("coffee <from> <to> <width> <height> <quality> <out folder> [step=1] [kind=..] [list=a,b,c] [stats]\n"); return 1; }
  std::string root = argv[0]; for (auto& c : root) if (c == '\\') c = '/'; root = root.substr(0, root.rfind('/')); root = root.substr(0, root.rfind('/')); if (const char* e = getenv("COFFEE_ROOT")) root = e;
  int from = atoi(argv[1]), to = atoi(argv[2]), w = atoi(argv[3]), h = atoi(argv[4]), step = 1; Quality q = qualityByName(argv[5]); std::string out = argv[6]; std::vector<int> fr; std::string kind = q.preview ? "animatic" : (q.name == "final" ? "final" : "test"); bool stats = false;
  for (int i = 7; i < argc; i++) { std::string a = argv[i]; if (a.rfind("step=", 0) == 0) step = atoi(a.c_str() + 5); if (a.rfind("kind=", 0) == 0) kind = a.substr(5); if (a.rfind("spp=", 0) == 0) q.spp = atoi(a.c_str() + 4); if (a == "stats") stats = true; if (a.rfind("list=", 0) == 0) { std::stringstream s(a.substr(5)); std::string t; while (std::getline(s, t, ',')) fr.push_back(atoi(t.c_str())); } }
  startWatch(); if (fr.empty()) for (int f = from; f <= to; f += step) fr.push_back(f);
  CreateDirectoryA(out.c_str(), nullptr); std::string cache = root + "/cache"; CreateDirectoryA(cache.c_str(), nullptr);
  RunLog log; log.file = root + "/runs.csv"; log.start = now(); log.kind = kind; log.q = q.name; log.w = w; log.h = h; log.a = fr.front(); log.b = fr.back(); log.thr = g_allowed = g_threads = waitThreads();
  // what is computed once for the whole film (noise, models, wood, the flow of the cream and of the disc) has its own line in the log
  { char b[64]; snprintf(b, 64, "/disc3/d%04d.bin", dsim::F1); RunLog pr = log; pr.kind = "prepare"; pr.tm = Timer(); bool need = !exists(cache + b) || !exists(cache + "/cream/c1095.bin"); if (need) pr.write();
    initSampling(cache); room::init(); initModels(cache, q.detail); initWood(cache); initMaterials(); if (!q.preview) { creamLoad(cache, fr.front()); dsim::prepare(cache); } if (need) pr.write(); }
  log.tm = Timer(); log.write(); FrameScene S; Buffers B; RenderCtx C; std::vector<u8> rgb; if (const char* e = getenv("COFFEE_CROP")) sscanf(e, "%d,%d,%d,%d", C.crop, C.crop + 1, C.crop + 2, C.crop + 3);
  for (int f : fr) {
    char nm[32]; snprintf(nm, 32, "/f%04d.png", f); std::string fn = out + nm; if (exists(fn)) continue;
    g_allowed = waitThreads(); log.thr = g_allowed; freeThreads(); double c0 = cpuSec(); Timer t; creamLoad(cache, f); buildFrame(f / FPS, f, S, q.detail); double t1 = t.s(), c1 = cpuSec(); C.S = &S; C.q = q; C.cache = cache; renderFrame(C, w, h, B); if (const char* e = getenv("COFFEE_DUMP")) { char d[300]; snprintf(d, 300, "%s_%04d.buf", e, f); B.dump(d); } S.release(); double t2 = t.s(), c2 = cpuSec(); finish(C, B, rgb); double t3 = t.s(); if (!writePNG(fn, B.w, B.h, rgb)) { printf("cannot write %s\n", fn.c_str()); return 2; }
    double s = t.s(); { bool nw = !exists(out + "/frames.csv"); FILE* c = fopen((out + "/frames.csv").c_str(), "a"); if (c) { if (nw) fprintf(c, "frame,seconds\n"); fprintf(c, "%d,%.3f\n", f, s); fclose(c); } } log.frames++; log.write();
    if (stats) { PROCESS_MEMORY_COUNTERS m; GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m); printf("f%04d %.2fs  geo %.2f bvh %.2f cache %.2f render %.2f post %.2f png %.2f  tris %zu  peak %zu MB thr %d/%d  cpu %.1f: scene %.1f cache %.1f trace %.1f post %.1f  calm %.0f%%\n", f, s, S.tGeo, S.tBvh, C.tCache, t2 - t1, t3 - t2, s - t3, S.tris, size_t(m.PeakWorkingSetSize >> 20), g_threads, g_allowed, cpuSec() - c0, c1 - c0, C.cCache, c2 - c1 - C.cCache, cpuSec() - c2, 100 * C.calm); }
  }
  log.write(); return 0;
}
