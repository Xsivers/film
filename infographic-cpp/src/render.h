#pragma once
#include "scene.h"
Quality qualityByName(const string& n);
void renderFrame(int f, int W, int H, const Quality& q, vector<u8>& rgb8);
string frameInfo();
extern float gCrop[4];                    // окно для проб: доли кадра x0,y0,x1,y1
