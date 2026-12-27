// render.h - scene for one frame and the light simulation
#pragma once
#include "base.h"
#include "bvh.h"
#include "ocean.h"
#include "bottle.h"
#include "show.h"
#include "scene.h"
struct Quality{ int spp=8; int gi=1; int mode=0; float tol=1; }; // mode 1 = simple shapes (animatic)
struct Sub{ float t; xf ship; xf lamp; Cam cam; int frame; xf nestC; v3 flame; float flick; float flash[8]; v3 boltP[8]; float flashSum,flashAmb; };
struct Bn{ static constexpr int N=64; std::vector<float> v; void init(); FI float at(int x,int y)const{return v[(size_t)((y&(N-1))*N+(x&(N-1)))];} };
struct Frame{ int w=0,h=0; float spp=0; std::vector<v3> col,alb,nrm,colB; std::vector<float> dep,var,fv; };
struct Scene{
  Mesh stat,glass,lampM,lampG,cloth,sway; Bvh bStat,bGlass,bLamp,bLampG,bCloth,bSway; struct BoltL{ int n=0; std::vector<float> ax,ay,az,ux,uy,uz,ee,r,k,g; }; std::vector<BoltL> boltL; // lightning as lines, ready for eight at a time
  struct Bub{v3 p;float r;}; std::vector<Bub> bub; Ocean sea; Bottle bot; Show show; std::vector<Sub> sub; float t=0; int frameNo=0; Bn bn; Quality q; float expo=1;
  std::vector<float> cloudTex; // 128^3 tile
  // irradiance probes in the cabin
  static constexpr int PX=22,PY=11,PZ=24; std::vector<v3> probe; // ambient cube: 6 per cell
  void init(int threads); void setFrame(int f,int threads,int nsub); void setTime(float t,int threads,int nsub);
  void render(Frame&fr,int threads); void probes(int threads);
};
void seaSetup(Scene&s,int threads); // foam history, ship motion (cached on disk)
extern Scene*gS;
void particles(Scene&S,Frame&F,int threads); // rain and spray, after the denoiser
