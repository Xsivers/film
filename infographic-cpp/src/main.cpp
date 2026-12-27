// Главная программа: разбор команд, кадр за кадром, плитки в потоках, накопление с добором шумных мест, журнал времени.
#include "scene.h"
#include "post.h"
#include "png.h"
#include "render.h"
#include <windows.h>
#include <ctime>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static const char* DATA = "../data/"; static const char* ROOT = "./";
static string stamp() { time_t t = time(nullptr); char b[64]; strftime(b, 64, "%Y-%m-%d %H:%M:%S", localtime(&t)); return b; }
static bool exists(const string& p) { struct stat s; return stat(p.c_str(), &s) == 0 && s.st_size > 0; }
// строка журнала запуска: появляется сразу и обновляется после каждого кадра, поэтому верна и при остановке
struct RunLog { string key, tail; double t0 = nowSec(); int frames = 0, first, last, lo = 99, hi = 0; void th(int n) { lo = min(lo, n); hi = max(hi, n); }   // если BUSY.txt появился или исчез посреди запуска, в журнале будет «4-12», а не последнее число
    void write() {
        string path = string(ROOT) + "runs.csv"; std::ifstream in(path); std::stringstream ss; ss << in.rdbuf(); in.close(); string all = ss.str(); if (all.empty()) all = "start,kind,width,height,quality,first,last,frames,seconds,device,threads\n";
        char b[128]; snprintf(b, 128, "%d,%d,%d,%.1f,", first, last, frames, nowSec() - t0); string line = key + b + "CPU," + (lo == hi ? std::to_string(lo) : std::to_string(lo) + "-" + std::to_string(hi)) + "\n"; size_t p = all.find(key); if (p == string::npos) all += line; else { size_t e = all.find('\n', p); all.replace(p, e - p + 1, line); }
        std::ofstream o(path, std::ios::binary); o << all; } };
int main(int argc, char** argv) {
    vector<string> a; vector<int> list; string kind; bool force = false;
    for (int i = 1; i < argc; i++) { string s = argv[i]; if (s == "--frames") { std::stringstream q(argv[++i]); string c; while (std::getline(q, c, ',')) list.push_back(atoi(c.c_str())); } else if (s == "--kind") kind = argv[++i]; else if (s == "--force") force = true; else if (s == "--crop") { sscanf(argv[++i], "%f,%f,%f,%f", &gCrop[0], &gCrop[1], &gCrop[2], &gCrop[3]); } else a.push_back(s); }
    if (a.size() < 6) { fprintf(stderr, "film <from> <to> <width> <height> <quality> <out folder> [--frames a,b,c] [--kind name] [--force]\n"); return 1; }
    int from = atoi(a[0].c_str()), to = atoi(a[1].c_str()), W = atoi(a[2].c_str()), H = atoi(a[3].c_str()); Quality q = qualityByName(a[4]); string out = a[5]; CreateDirectoryA(out.c_str(), nullptr);
    if (list.empty()) for (int f = from; f <= to; f++) list.push_back(f); if (kind.empty()) kind = q.name == "final" ? "final" : (list.size() == 1 || argc > 7 ? "test" : "draft");
    loadCamera((string(DATA) + "camera.csv").c_str()); gBold.load((string(DATA) + "font/Unbounded-ExtraBold.ttf").c_str(), 256, 0.12f); gSemi.load((string(DATA) + "font/Unbounded-SemiBold.ttf").c_str(), 192, 0.25f);
    RunLog log; log.first = list.front(); log.last = list.back(); log.th(threadCount()); log.key = stamp() + "," + kind + "," + std::to_string(W) + "," + std::to_string(H) + "," + q.name + ","; log.write();
    string fc = out + "/frames.csv"; if (!exists(fc)) { std::ofstream o(fc); o << "frame,seconds\n"; }
    for (int f : list) {
        if (f < 0 || f >= int(gCam.size())) continue; char nm[64]; snprintf(nm, 64, "/f%04d.png", f); string path = out + nm; if (!force && exists(path)) continue;
        double t = nowSec(); log.th(threadCount()); vector<u8> px; renderFrame(f, W, H, q, px); if (!writePNG(path, W, H, px)) { fprintf(stderr, "cannot write %s\n", path.c_str()); return 3; }
        double s = nowSec() - t; { std::ofstream o(fc, std::ios::app); char b[64]; snprintf(b, 64, "%d,%.2f\n", f, s); o << b; } log.frames++; log.th(threadCount()); log.write(); printf("F%d %.2f s  %s\n", f, s, frameInfo().c_str()); fflush(stdout);
    }
    return 0;
}
