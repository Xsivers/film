// render.h - path tracer with bent light
#pragma once
#include "film.h"
#include "disc.h"
#include "steam.h"
struct Quality { std::string name; int spp = 4; bool gi = true, denoise = true; int detail = 1; bool preview = false, half = false; };   // half: every second sample goes without the soft light, which is filtered the most
Quality qualityByName(const std::string& n);
struct Buffers {
  int w = 0, h = 0, W = 0, H = 0, cx = 0, cy = 0;   // size of this piece, of the whole picture, corner of the piece
  // two halves of the samples, so that the filter can measure the noise
  std::vector<H3> alb[2], sun[2], soft[2], spec[2], satin[2], fres, nrm; std::vector<V3> pos; std::vector<float> dep, dep2; std::vector<u8> met; std::vector<u16> cnt;
  void init(int W, int H); void release();
  bool dump(const char* f) const; bool load(const char* f);
};
struct RenderCtx { const FrameScene* S; Disc disc; Steam steam; Quality q; double tCache = 0, cCache = 0, calm = 0; std::string cache; int crop[4] = {0, 0, 0, 0}; };   // crop: only this window of the picture, for tests
void renderFrame(RenderCtx& C, int w, int h, Buffers& B);
void denoise(const RenderCtx& C, Buffers& B, std::vector<V3>& out);
void finish(const RenderCtx& C, Buffers& B, std::vector<u8>& rgb);     // filter, bloom, film curve, grain
bool writePNG(const std::string& f, int w, int h, const std::vector<u8>& rgb);
