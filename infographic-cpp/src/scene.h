// Общий контекст кадра и интерфейсы частей сцены.
#pragma once
#include "common.h"
#include "atmo.h"
#include "font.h"
struct Quality { string name; int sppMin, sppMax; float err; };
struct Ctx {                                    // всё, что известно о кадре
    int f, W, H; double T; Quality q; CamRow row; Camera cam; vector<Camera> sub; double shutter = 0.5; F3 warm = F3(1.f); /* отсвет песка в тени толпы */ float aperture = 0, focus = 1;
    V3 sun, sunPos; /* свет и видимое место солнца: в конце свет чуть повёрнут к камере, чтобы серп был шире */ F3 sunE, sunE0;                    // солнце на высоте крыши и у земли
    SH9 env; F3 skyE, groundL; Atmo atmo; float exposure = 1, sunGain = 1, dusk = 0, skyGain = 1, sat = 1.08f; F3 wb = F3(1.f); double dist = 0; bool ground = true, limb = false; Atmo moon; Atmo low; SpaceLut lutS[4], lutM[4]; int nLut = 0; bool lutUp = false; /* таблиц столько, сколько нужно высот за время затвора */ const Atmo* loc = nullptr;   // loc — небо, каким его видят у куба: им освещены толпа, город и море, где бы ни была камера
    float px1;                                  // размер пикселя на расстоянии 1 м
};
struct Ray { V3 o, d; double time; float foot, foot0; };   // time — кадры; ширина луча = foot0 + foot · t
struct Hit { double t = 1e30; int kind = 0; F3 n; F3 col; u32 id[3]; float a = 0, b = 0, c = 0; int part = 0; };
enum { H_NONE, H_CROWD, H_SLAB, H_HERO, H_DIGIT, H_TOWER, H_GROUND, H_LABEL };
// ---- слои
static const u32 LAYER_HEX[6] = {0x46D6C5, 0x78A8FF, 0xBE78FF, 0xFFD65C, 0xFF5C5C, 0xFF963C}; static const int LAYER_FL[6] = {5, 37, 65, 72, 152, 469};
static const char* const LAYER_NAME[6] = {"Океания", "Сев. Америка", "Лат. Америка", "Европа", "Африка", "Азия"};
inline int layerOfFloor(int k) { int d = 799 - k; for (int i = 0, s = 0; i < 6; i++) { s += LAYER_FL[i]; if (d < s) return i; } return 5; }
const V3 RTv(0.8660254, 0.5, 0), NRv(0.5, -0.8660254, 0);
bool sceneShadow(const Ctx& c, const V3& p, const V3& d);        // цифры, башни (без толпы)
constexpr float SKYK = 1.65f;                                 // рассеянный свет неба: однократная схема занижает его против натуры
