// material.h - what a point of a surface looks like
#pragma once
#include "render.h"
struct View { V3 L, T{1, 1, 1}; bool hit = false, hole = false; Hit h; V3 P, d, o; bool sph = false; };
struct Surf {
  V3 P, Ng, N, Nc, N0;        // point, face normal, shading normal, normal of the coat, smooth normal without relief
  V3 alb, emit, rest; float F0 = 0.04f, rough = 0.1f, coat = 1; bool metal = false; V3 tint{1, 1, 1};
  float sss = 0, thin = 0;    // radius of light spreading under the surface; share of light that comes through thin walls
  u8 mat = 0, tag = 0; float heat = 0; V3 Esun, Esoft, Ethru; // cached light
  V3 bubble; float bub = 0;   // reflecting bubble on the coffee
};
void initMaterials();
void surface(const RenderCtx& C, const View& V, float tm, bool fine, Surf& s);
V3 matAverage(u8 m);
