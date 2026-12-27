// Всё, что стоит в пустыне: песок и дюны, башни, цифры, подписи, пыль.
#pragma once
#include "scene.h"
void worldInit();                                                   // один раз: буквы, район, карты
void worldFrame(const Ctx& c);                                      // на каждый кадр: положение цифр, пыль, карта света
struct GroundInfo { double t = 1e30; V3 p; F3 n; float foot = 0; };
bool groundTrace(const Ray& r, double tmax, GroundInfo& g);
F3 groundShade(const Ctx& c, const Ray& r, const GroundInfo& g, Smp2 s1, Smp2 s2);
bool digitsTrace(const Ray& r, double tmin, double tmax, Hit& h);
F3 digitsShade(const Ctx& c, const Ray& r, const Hit& h, Smp2 s1, Smp2 s2);
bool cityTrace(const Ray& r, double tmin, double tmax, Hit& h);
F3 cityShade(const Ctx& c, const Ray& r, const Hit& h, Smp2 s1, Smp2 s2);
bool cubeShadow(const V3& p, const V3& d);
F3 worldEnv(const Ctx& c, const V3& p, const V3& d);                // небо или освещённый песок в направлении d
struct Film; void labelsPass(const Ctx& c, Film& f, const vector<float>& depth);   // подписи, размерная линия, выноски: раз на пиксель, край по полю расстояний
float dustAt(const Ctx& c, const Ray& r, double tHit, F3& e);       // песок из-под цифр: непрозрачность и свет
F3 sandAlbedo(double x, double y, float foot);
float duneHeight(double x, double y, float foot, float* gx, float* gy);
