#pragma once
#include "scene.h"
bool heroTrace(const F3& o, const F3& d, float tmin, float tmax, double time, bool shadow, Hit& h, float& tHit);   // координаты: центр клетки героя, z от пола
F3 heroShade(const Ctx& c, const Ray& r, const Hit& h, Smp2 s1, Smp2 s2);
void heroFrame(const Ctx& c);
