#pragma once
#include "scene.h"
struct Film { int W, H; vector<F3> c; Film(int w, int h) : W(w), H(h), c(size_t(w) * h) {} F3& at(int x, int y) { return c[size_t(y) * W + x]; } };
void bloom(Film& f, float strength, float radiusScale);
void tonemap(const Film& f, const Ctx& c, vector<u8>& out);
void overlayText(Film& ldr, const Ctx& c);        // счётчик, «все мы», кольцо — в экранных координатах, после тональной кривой
