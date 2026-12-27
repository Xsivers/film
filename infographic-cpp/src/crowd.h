// Толпа: 2880 × 3600 × 800 клеток, в каждой человек, собранный из хеша клетки в тот момент, когда в неё попал луч. Ничего не хранится.
#pragma once
#include "scene.h"
struct Person {                                 // всё о человеке из хеша его клетки
    u32 h; int i, j, k, layer; float H, s, hs, cx, cy, cs, sn, girth, phase; bool child, waving, dress, hood; int hair, hat, top; };
void makePerson(int i, int j, int k, Person& p);
bool crowdTrace(const Ray& r, double tmin, double tmax, Hit& h);         // ближайшее попадание: человек, плита, цоколь
bool crowdBlocked(const V3& p, const V3& d, float foot, double time);    // тень
F3 crowdShade(const Ctx& c, const Ray& r, const Hit& h, Smp2 s1, Smp2 s2, F3* sunPart = nullptr);   // sunPart: отдельно прямой свет, без теней цифр и башен
// Издалека, где человек тоньше точки, грань читается из карты: каждая её клетка — средний цвет одного настоящего человека, свет измерен лучами по этой же толпе
bool cubeEntry(const Ray& r, double tmax, double& t, int& face);          // 0 юг, 1 восток, 2 крыша, 3 север, 4 запад
void crowdMapFrame(const Ctx& c); F3 crowdMapShade(const Ctx& c, const Ray& r, double t, int face, Smp2 s1);
void crowdInit(const Ctx& c);                                           // таблица непрямого света (считается трассировкой пути по этой же толпе)
SH9 crowdLight(const V3& p);                                            // непрямой свет в точке
float crowdContact(const V3& p, const F3& n);                          // загораживание соседями героя
F3 crowdEnv(const Ctx& c, const V3& p, const V3& d);                    // что видно в зеркале: толпа, небо, песок
struct Film; void crowdFlashes(const Ctx& c, Film& f, const vector<float>& depth);   // вспышки камер на гранях
extern double gCrowdStat[4];
