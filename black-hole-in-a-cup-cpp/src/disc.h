// disc.h - the disc of coffee, cream and sugar around the hole
#pragma once
#include "film.h"
// The pattern of the disc is a flow of its own, solved on a grid of angle and logarithm of the radius:
// shear of the orbits, slow fall inward, eddies, fresh cream and coffee from outside. One map per film frame.
namespace dsim { constexpr int NP = 2048, NR = 768; constexpr float Y0 = -2.35f, Y1 = 0.14f; constexpr int F0 = 82, F1 = 346; void prepare(const std::string& cacheDir); bool load(const std::string& cacheDir, int frame, std::vector<u8>& c, std::vector<u8>& d); }
struct DiscS { float dens, cream, rel; };
struct Disc {
  bool on = false; float r0 = 1, r1 = 2, gain = 0; std::vector<DiscS> tex; std::vector<float> cdf; std::vector<V3> ring; V3 meanL; struct Rad { float in, x, g, hot, om; V3 cof, cre; }; std::vector<Rad> rad; int loaded = -1; std::vector<u8> rawC, rawD;
  void build(const Params& P, int frame, const std::string& cacheDir);
  DiscS at(const Params& P, float r, float phi) const;
  V3 color(const Params& P, float r, const DiscS& s) const;      // source function
  float tau(const Params& P, float r, const DiscS& s) const;     // optical depth seen from the pole
  void segment(const Params& P, V3 x0, V3 x1, float jitter, V3& L, V3& T) const;   // glow and absorption along x0..x1
  bool sample(const Params& P, V3 p, V2 u, V3& dir, float& dist, V3& E) const;     // a point on the disc as a light
  bool cross(const Params& P, V3 o, V3 d, float tmax, V3& L, float& T) const;      // straight ray through the thin disc, for light and shadow rays
};
float discOmega(const Params& P, float r);
