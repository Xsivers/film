// tex.h - computed surfaces: wood, and cream stirred into coffee by a fluid solver
#pragma once
#include "core.h"
struct WTexel { u8 r, g, b, rough; signed char nx, ny; u8 h, pad; };
struct WoodS { V3 c; float rough; float nx, ny; };
struct WoodLayer { float x0, y0, x1, y1, st; int w = 0, h = 0; std::vector<WTexel> t; };
extern WoodLayer g_wood[2];
WoodS woodSample(float x, float y, bool fine);
void plankAt(float x, int& i, float& xa, float& xb);   // boards of the table
void initWood(const std::string& cacheDir);

// cream: concentration on the coffee surface, one map per film frame
constexpr int CN = 1536; constexpr float CREAM_R = 4.45f;
struct CreamMap { int frame = -1; std::vector<u8> c; std::vector<float> haze; int hn = 192; float sharp(float x, float y) const; float hazeAt(float x, float y) const; };
extern CreamMap g_cream;
void creamLoad(const std::string& cacheDir, int filmFrame);   // computes the whole film of cream once
float creamOmega(float r, float t);                           // speed of the coffee, rad/s
V3 creamColor(float c);                                       // Kubelka-Munk mix of coffee and cream
