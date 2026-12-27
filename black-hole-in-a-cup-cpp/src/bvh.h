// bvh.h - eight wide bounding volume tree with linear motion, for triangles and spheres
#pragma once
#include "core.h"
struct Hit { float t = BIG, u = 0, v = 0; u32 prim = 0xffffffffu; };
struct alignas(32) Node8 { float b[6][8]; u32 child[8]; };          // minx miny minz maxx maxy maxz
struct alignas(32) Node8M { float d[6][8]; };
struct alignas(32) TriBlock { float v0[3][8], e1[3][8], e2[3][8]; u32 id[8]; };
struct alignas(32) TriBlockM { float v0[3][8], e1[3][8], e2[3][8]; };
struct alignas(32) SphBlock { float c[3][8], r[8], d[3][8]; u32 id[8]; };
struct Sphere { V3 c0, c1; float r; };

struct BVH {
  std::vector<Node8> nodes; std::vector<Node8M> nodesM;
  std::vector<TriBlock> tri; std::vector<TriBlockM> triM; std::vector<SphBlock> sph;
  bool motion = false, spheres = false, empty = true; Box3 box;
  void buildTris(const V3* p0, const V3* p1, const u32* idx, u32 nt, bool motion);
  void buildSpheres(const Sphere* s, u32 n);
  bool closest(V3 o, V3 d, float tmax, float time, Hit& h) const;   // true if something nearer than tmax
  bool occluded(V3 o, V3 d, float tmax, float time) const;
  size_t bytes() const { return nodes.size() * sizeof(Node8) + nodesM.size() * sizeof(Node8M) + tri.size() * sizeof(TriBlock) + triM.size() * sizeof(TriBlockM) + sph.size() * sizeof(SphBlock); }
};
