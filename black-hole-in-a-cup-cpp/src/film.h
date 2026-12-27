// film.h - time line, camera, the fall of every body into the hole
#pragma once
#include "geo.h"
#include "bvh.h"
constexpr int FRAMES = 450; constexpr float FPS = 30;
constexpr float T_POP = 12.0f, T_DROP = 14.03f;   // the pop; the drop lets go
constexpr float DROP_R = .165f, DROP_W = 1.75f, DROP_H = .62f; extern float g_dropLand; extern V3 g_dropAt;   // size of the drop, how wide and how flat it lies; when and where it lands

struct Cam { V3 pos, f, r, u; float tw, th, focus, ap; };
struct Params {
  float t = 0;
  // the hole
  float rs = 0; V3 hole; V3 e1{1, 0, 0}, e2{0, 1, 0}, n{0, 0, 1};      // disc frame
  float din = 1, dout = 1, dGain = 0, dDens = 0, dPhase = 0;            // disc: radii, glow, density, integral of the turning speed
  // light
  float sun = 1, sky = 1, room = 1, expo = 1, flash = 0;
  float roomTurn = 0;                                                             // the window slides towards the hole
  float wall = 1;                                                                 // sun on the wall behind the viewer, seen in the steel
  float ring = 0;                                                                 // light that circles on the photon sphere
  float roomTwist = 0, roomPull = 0, under = 1;                                    // the kitchen itself runs into the hole
  // coffee
  float level = dim::level, funnelA = 0, funnelW = 1, spout = 0, creamT = 0; bool coffeeOn = true;
  Cam cam;
};
Params paramsAt(float t);

struct FrameScene {
  int frame = 0; float t = 0; Params p, p0, p1;                          // middle, shutter open, shutter close
  std::vector<V3> v0, v1, n, rest; std::vector<float> heat; std::vector<u32> idx; std::vector<u8> mat, tag; // mat per triangle, tag per vertex
  std::vector<u32> rep; std::vector<V3> Esun, Esoft, Ethru;                      // light cache: irradiance by the sun, by everything else
  std::vector<Sphere> sph; std::vector<u8> sphMat;
  BVH bvh, sbvh;
  double tGeo = 0, tBvh = 0; size_t tris = 0;
  void release();   // gives the memory back once the frame is traced
};
void buildFrame(float t, int frame, FrameScene& S, int detail);
float coffeeHeight(const Params& P, float r, float phi, float t);
constexpr float SHUTTER = 0.5f / FPS;
