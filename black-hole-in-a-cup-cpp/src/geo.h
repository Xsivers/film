// geo.h - modelling: signed distance bodies turned into meshes, sweeps, planks
#pragma once
#include "core.h"
struct Mesh {
  std::vector<V3> p, n, r;       // position, normal, rest coordinate used by the textures
  std::vector<u32> idx;
  std::vector<u8> tag;           // 0 = skin, 1 = fresh fracture, 2 = skin of the saucer
  std::vector<u32> rep;          // vertex that carries the light cache for this one
  V3 c{0, 0, 0};                 // centre of mass (roughly)
  void append(const Mesh& m);
  void centre();
  void makeRep(float cell);
};
enum Mat : u8 { M_PORC = 0, M_COFFEE, M_STEEL, M_SUGAR, M_BISCUIT, M_WOOD, M_DROP, M_CRUMB, M_CREAM, M_COUNT };

// ---- polygonizer: naive surface nets, vertices pushed onto the true surface ----
typedef std::function<float(V3)> Sdf;
Mesh polygonize(const Sdf& f, V3 lo, V3 hi, float h);

inline float smin(float a, float b, float k) { float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * h * k * (1 / 6.f); }
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }

// measures of the set (centimetres); the table top is z = 0
namespace dim {
constexpr float saucerTop = 0.42f;     // where the foot of the cup stands
constexpr float rimR = 4.38f, rimZ = 7.02f;
constexpr float level = 5.95f;         // coffee surface
}
float cupInnerR(float z);              // radius of the inner wall at height z
float saucerH(float r);                // top surface of the saucer
struct Models {
  Mesh cup, saucer, sugarA, sugarB, biscuit, plank[12]; int planks = 0;
  std::vector<Mesh> cupShards, saucerShards, biscuitShards, boards;   // broken bodies; boards = splintered planks
  std::vector<V3> knot;               // centre line of the knotted handle, unit: cm
};
extern Models g_models;
void initModels(const std::string& cacheDir, int detail);

// swept spoon: rings along a centre line
struct SpoonLine { std::vector<V3> c, up; std::vector<float> s, thin; };  // s: arc length on the unbent spoon, thin: section scale
constexpr float SPOON_L = 13.6f, KNOT_L = 11.2f;
void sweepSpoon(const SpoonLine& l, std::vector<V3>& p, std::vector<V3>& r, std::vector<u32>* idx, float knotted);
