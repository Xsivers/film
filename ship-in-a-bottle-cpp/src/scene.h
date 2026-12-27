// scene.h - materials list and model builders
#pragma once
#include "base.h"
#include "mesh.h"
#include "show.h"
enum Mat:u16{ M_NONE=0,M_OAK,M_PANEL,M_BEAM,M_FLOOR,M_DESK,M_STAND,M_CHART,M_PAPER,M_BRASS,M_DARKBRASS,M_IRON,M_WAX,M_CORK,M_SEAL,M_LEATHER,M_VELVET,M_BOOK,M_ROPE,M_TWINE,M_COPPER,M_GOLD,M_INK,M_BONE,M_CARD,M_FEATHER,M_FRAMEW,
  M_HULL,M_BAND,M_GILD,M_DECK,M_MAST,M_SAIL,M_FLAG,M_TAR,M_BLACK,M_GLOWPANE,M_LANTERN,M_SKIN,M_OILSKIN,M_PAINTED,
  M_STERNRED,M_PANE,M_CHIMNEY,M_LENS,M_FLAME,M_BOLT,M_GLOBE, M_COUNT };
void buildCabin(Mesh&m,Mesh&glass);            // fixed parts of the cabin (ship frame)
void buildLamp(Mesh&m,Mesh&glass);             // lamp in its own frame: hook at the origin, hangs along -y
void buildShip(Mesh&m,Mesh&glass);             // hull, masts, rigging (ship frame)
void buildCloth(Mesh&m,const Show&s,float t);  // sails, flags, loose ropes at time t (ship frame)
void buildSway(Mesh&m,const Show&s,float t);   // small moving things in the cabin
void buildBolt(u32 seed,float top);            // lightning, W-units: lines of light, no surface
void bakeChart();                               // the sea chart picture
struct ChartTex{ int w=0,h=0; std::vector<u8> ink,col; }; extern ChartTex gChart; // ink: darkness, col: 0 brown ink 255 red ink
// stern wall geometry shared by cabin and hull (ship frame)
constexpr float WALLX=-1.30f,WALLY=0.43f,WTILT=0.10f; // plane x = WALLX-(y-WALLY)*WTILT
constexpr float WINY0=-0.07f,WINY1=0.93f,WINW=0.86f,WINP=1.08f; // window sill, head, width, pitch
constexpr float FLOORY=-0.87f,CEILY=1.18f,DESKY=-0.101f;
inline float wallX(float y){return WALLX-(y-WALLY)*WTILT;}
// candle flame base (ship frame)
const v3 CANDLE(0.150f,DESKY+0.062f,-0.128f);
