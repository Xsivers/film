// Земля целиком: берег из маски с дробным уточнением, море, горы, пустыни, облака, ночь, огни городов, звёзды, солнце.
#pragma once
#include "scene.h"
void planetInit();
void planetFrame(const Ctx& c);
struct Surface { F3 alb; F3 n; float water = 0, shallow = 0, m = 0; };
void planetSurface(const V3& p, float foot, Surface& s, bool relief);                     // p — точка на поверхности (мир), foot — ширина луча, м
float cloudShell(const V3& p, float foot, F3* nrm);                          // непрозрачность облаков над точкой
F3 planetShade(const Ctx& c, const V3& p, const V3& d, float foot, Smp2 s1);  // поверхность с облаками, без дымки
void cloudBuffer(const Ctx& c);                                              // объёмные облака кадра в уменьшенном размере
bool cloudAt(const Ctx& c, double px, double py, F3& L, float& T);
float cloudShadow(const V3& p, const V3& sun);                              // тень объёмных облаков на земле
F3 stars(const Ctx& c, const V3& d);                                         // млечный путь (сами звёзды рисуются точками)
void limbGlow(const Ctx& c, const V3& o, const V3& d, double im, F3& col);
F3 airglow(const Ctx& c, const V3& o, const V3& d, double im);                          // собственное свечение края ночной атмосферы; im — высота луча над Землёй
F3 sunDisc(const Ctx& c, const V3& d);
struct Film; void sunFlare(const Ctx& c, Film& f);                           // солнце из-за края: ореол, лучи, отблески объектива
void splatLights(const Ctx& c, Film& f, const vector<float>& vis, const vector<float>& space);   // города, звёзды, точка, солнце
F3 skyIrr(float mus); F3 sunIrr(const Ctx& c, float mus);
extern V3 gMoon; extern F3 gMoonE;
void gauss(struct Film& f, double x, double y, float s, const F3& e, const vector<float>* mask);   // точка света с дробным центром
void ringOverlay(const Ctx& c, Film& ldr);
