// room.h - the kitchen around the table: walls, window with small panes, sky, garden, sun through the window
#pragma once
#include "film.h"
namespace room {
constexpr float X0 = -190, X1 = 175, Y0 = -260, Y1 = 115, Z0 = -75, Z1 = 170;
constexpr float WX0 = -180, WX1 = 50, WZ0 = -12.6f, WZ1 = 163.8f; constexpr int PX = 8, PZ = 6;
extern V3 sunDir;                                   // towards the sun
extern V3 sunCol, skyLow, skyTop;
void init();
float glass(float x, float z, float blur);          // 1 = pane, 0 = bar
float leaves(float x, float z);                     // plant on the sill, 1 = free, 0 = leaf
V3 outsideSoft(V3 d);
V3 outside(V3 d, float blur);                       // sky and garden
V3 radiance(const Params& P, V3 o, V3 d, float blur, bool window, V3 camPos);  // what a ray sees that leaves the table
V3 sunThrough(const Params& P, V3 p, V2 u);         // sun irradiance (normal to the sun) after window and plant; returns also direction by ref below
extern float sunRadius;
V3 sunSample(V2 u);                                 // direction on the disc of the sun
struct WinSample { V3 dir; float dist; V3 E; };     // E: radiance * area * cos at window / d2
WinSample windowSample(const Params& P, V3 p, V2 u);
}
