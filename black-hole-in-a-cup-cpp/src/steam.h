// steam.h - vapour over the cup: thin folded sheets carried upward, lit by the window
#pragma once
#include "film.h"
struct Steam {
  bool on = false; int nx = 76, ny = 76, nz = 120; V3 lo{-7.2f, -6.2f, 6.2f}, hi{7.2f, 8.2f, 27.f}; std::vector<float> d; std::vector<V3> l;   // density, light
  void build(const Params& P);
  void march(V3 o, V3 dir, float tmax, float jit, V3& L, float& T) const;
};
