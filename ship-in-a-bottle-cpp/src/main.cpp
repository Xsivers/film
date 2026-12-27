// main.cpp - "Ship in a bottle": program entry, thread control, run log
#include "render.h"
#include "post.h"
#include "denoise.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include "prof.h"
#include <sys/stat.h>
#include <chrono>
#include <thread>
#include <ctime>
#include <array>
static double now(){ using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }
static double cpuSec(){ FILETIME a,b,k,u; GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u); auto f=[](FILETIME t){return ((double)t.dwHighDateTime*4294967296.0+t.dwLowDateTime)*1e-7;}; return f(k)+f(u); }
static int threadsNow(){ for(;;){ int n=(int)std::thread::hardware_concurrency(); FILE*f=fopen("THREADS.txt","rb"); if(f){ int v; if(fscanf(f,"%d",&v)==1) n=v; fclose(f);} struct stat st; if(stat("BUSY.txt",&st)==0) n=std::min(n,4); if(n>0) return std::min(n,64); Sleep(5000); } }
static std::string stamp(){ char b[64]; time_t t=time(nullptr); strftime(b,sizeof b,"%Y-%m-%d %H:%M:%S",localtime(&t)); return b; }
static Quality quality(const std::string&q){ Quality r; if(q=="blocks"){r.spp=2;r.mode=1;} else if(q=="look"){r.spp=8;} else if(q=="draft"){r.spp=10;} else if(q=="key"){r.spp=32;r.tol=0.5f;} else if(q=="final"){r.spp=8;} else if(atoi(q.c_str())>0) r.spp=atoi(q.c_str()); return r; }
static bool exists(const std::string&f){ struct stat st; return stat(f.c_str(),&st)==0&&st.st_size>0; }
static void rawSave(const Frame&F,const std::string&fn){ FILE*f=fopen(fn.c_str(),"wb"); int d[2]={F.w,F.h}; fwrite(d,4,2,f); for(auto*v:{&F.col,&F.alb,&F.nrm,&F.colB})fwrite(v->data(),12,v->size(),f); for(auto*v:{&F.dep,&F.var})fwrite(v->data(),4,v->size(),f); fclose(f); }
int main(int ac,char**av){ SetPriorityClass(GetCurrentProcess(),IDLE_PRIORITY_CLASS); setvbuf(stdout,nullptr,_IONBF,0); double t0=now(); if(ac<2){ printf("ship <from> <to> <w> <h> <quality> <out> | still <t> <w> <h> <quality> <file.png> | path\n"); return 1; }
  std::string cmd=av[1]; static Scene S; int th=threadsNow();
  if(cmd=="still"||cmd=="stills"){ // stills <w> <h> <quality> <folder> t1 t2 ...
    int w=atoi(av[2]),h=atoi(av[3]); std::string q=av[4],out=av[5]; CreateDirectoryA(out.c_str(),nullptr); S.q=quality(q); int nst=0; double cpus=cpuSec(); std::string st0=stamp(); (void)cpus; S.init(th); printf("init %.2fs  tris %zu+%zu bvh %.0fMB\n",now()-t0,S.stat.t.size(),S.glass.t.size(),(S.bStat.bytes()+S.bGlass.bytes())/1e6);
    for(int i=6;i<ac;i++){ float t=(float)atof(av[i]); th=threadsNow(); double a=now(),c0=cpuSec(); S.frameNo=(int)std::lround(t*FPS); S.setTime(t,th,S.q.mode==1?1:48); double b=now(); Frame F; F.w=w;F.h=h; Prof pf; S.render(F,th); pf.end(); double c=now(); char fn[512]; snprintf(fn,sizeof fn,"%s/t%05.2f",out.c_str(),t); if(getenv("RAW")) rawSave(F,std::string(fn)+".raw"); if(S.q.mode!=1&&!getenv("NODEN")){ Den D; D.run(F,S.q.spp,th); } particles(S,F,th); std::vector<u8> px; extern float exposure(float); finish(F,px,exposure(t),S.frameNo,th); png::write(std::string(fn)+".png",w,h,px.data()); printf("t=%.2f setup %.2fs render %.2fs post %.2fs cpu %.1fs th %d spp %.1f\n",t,b-a,c-b,now()-c,cpuSec()-c0,th,F.spp); nst++; }
    { FILE*f=fopen("runs.csv","ab"); char b[256]; snprintf(b,sizeof b,"%s,%s,%d,%d,%s,%d,%d,%d,%.1f,cpu,%d",st0.c_str(),"stills",w,h,q.c_str(),(int)std::lround(atof(av[6])*FPS),(int)std::lround(atof(av[ac-1])*FPS),nst,now()-t0,th); fprintf(f,"%-120s\n",b); fclose(f); }
    PROCESS_MEMORY_COUNTERS pm; GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof pm); printf("peak memory %.0f MB\n",pm.PeakWorkingSetSize/1e6); return 0; }
  if(cmd=="cues"){ // one line per frame for the sound: motion of ship, lamp, camera, water under the camera, splashes
    S.init(th); printf("f,t,frame,heave,pitch,roll,lampx,lampz,cx,cy,cz,speed,bow,hull,crest,dist,panship,W,spy\n"); extern float spyglassX(const Show&,float); extern void burstDump(std::vector<std::array<float,8>>&); std::vector<std::array<float,8>> bs; burstDump(bs);
    for(int f=0;f<NFR;f++){ float t=(float)f/FPS; int fr,fr2; Cam c=S.show.cam(t,fr),c2=S.show.cam(t+0.5f/FPS,fr2); float sp=fr==fr2?len(c2.p-c.p)*FPS*2:0; float bow=0,hull=0,crest=0; for(auto&b:bs){ if(std::fabs(Show::wrap(b[0]-t+7.5f)-7.5f)>0.5f/FPS) continue; v3 p(b[1],b[2],b[3]); v3 q=S.show.ship(t).ipt(p)+HC; float e=b[7]*std::sqrt(b[4]*b[4]+b[5]*b[5]+b[6]*b[6]); if(std::fabs(q.z)<8&&std::fabs(q.x)<21) (q.x>8?bow:hull)+=e; else if(fr==1){ float d=len(p-c.p); crest+=e/(1+d*d/200.f); } } v3 l=S.show.flame(t); v3 e=fr==1?(v3(0,3,0)-c.p):v3(0,0,0)-c.p; float pan=dot(e,c.R.a)/std::max(0.01f,len(e)); printf("%d,%.4f,%d,%.3f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f\n",f,t,fr,S.show.samp(S.show.heave,t),S.show.samp(S.show.pitch,t),S.show.samp(S.show.roll,t),l.x,l.z,c.p.x,c.p.y,c.p.z,sp,bow,hull,crest,len(e),pan,S.show.Wcur(t),spyglassX(S.show,t)); } return 0; }
  if(cmd=="path"){ S.init(th); for(int f=0;f<NFR;f+=ac>2?atoi(av[2]):10){ float t=(float)f/FPS; int fr; Cam c=S.show.cam(t,fr); xf N=Show::nest(S.show.Wcur(t)),sh=S.show.ship(t); v3 fw=-c.R.c; printf("%5.2f fr%d p %8.4f %8.4f %8.4f  dir %5.2f %5.2f %5.2f fov %4.1f W %.2f | heave %5.2f pitch %5.1f roll %5.1f lamp %5.2f %5.2f\n",t,fr,c.p.x,c.p.y,c.p.z,fw.x,fw.y,fw.z,2*std::atan(c.th)*180/PI,S.show.Wcur(t),S.show.samp(S.show.heave,t),S.show.samp(S.show.pitch,t)*57.3f,S.show.samp(S.show.roll,t)*57.3f,S.show.flame(t).x,S.show.flame(t).z); (void)N;(void)sh; } return 0; }
  int f0=atoi(av[1]),f1=atoi(av[2]),w=atoi(av[3]),h=atoi(av[4]); std::string q=av[5],out=av[6]; CreateDirectoryA(out.c_str(),nullptr); S.q=quality(q); const char*kind=getenv("KIND"); std::string kd=kind?kind:(q=="final"?"final":(q=="draft"?"draft":(q=="blocks"?"animatic":"test")));
  std::string start=stamp(); int done=0; double ths=0; long off=-1; const char*RC="runs.csv"; { FILE*f=fopen(RC,"ab"); fseek(f,0,SEEK_END); if(ftell(f)==0) fprintf(f,"start,kind,width,height,quality,first,last,frames,seconds,device,threads\n"); fflush(f); off=ftell(f); fprintf(f,"%-120s\n",""); fclose(f); }
  auto logrun=[&](){ char b[256]; snprintf(b,sizeof b,"%s,%s,%d,%d,%s,%d,%d,%d,%.1f,cpu,%d",start.c_str(),kd.c_str(),w,h,q.c_str(),f0,f1,done,now()-t0,done?(int)std::lround(ths/done):th); FILE*f=fopen(RC,"r+b"); fseek(f,off,SEEK_SET); fprintf(f,"%-120s",b); fclose(f); };
  logrun(); bool init=false; int step=getenv("STEP")?atoi(getenv("STEP")):1;
  for(int f=f0;f<=f1;f+=step){ char fn[512]; snprintf(fn,sizeof fn,"%s/f%04d.png",out.c_str(),f); if(exists(fn)) continue; if(!init){ S.init(th); init=true; printf("init %.2fs\n",now()-t0);} th=threadsNow(); double a=now(),c0=cpuSec(); S.setFrame(f,th,S.q.mode==1?1:48); Frame F; F.w=w;F.h=h; S.render(F,th); if(S.q.mode!=1){ Den D; D.run(F,S.q.spp,th); } particles(S,F,th); std::vector<u8> px; extern float exposure(float); finish(F,px,exposure(S.t),f,th); { std::string tmp=std::string(fn)+".part"; png::write(tmp,w,h,px.data()); MoveFileExA(tmp.c_str(),fn,MOVEFILE_REPLACE_EXISTING); } double s=now()-a,c=cpuSec()-c0; { std::string fc=out+"/frames.csv"; bool nw=!exists(fc); FILE*o=fopen(fc.c_str(),"ab"); if(nw)fprintf(o,"frame,seconds\n"); fprintf(o,"%d,%.3f\n",f,s); fclose(o); fc=out+"/cpu.csv"; nw=!exists(fc); o=fopen(fc.c_str(),"ab"); if(nw)fprintf(o,"frame,seconds,cpu_seconds,threads\n"); fprintf(o,"%d,%.3f,%.3f,%d\n",f,s,c,th); fclose(o);} done++;ths+=th; logrun(); printf("frame %d %.2fs cpu %.1fs th %d\n",f,s,c,th); }
  logrun(); return 0; }
// exposure over the film, periodic
float exposure(float t){ float sea=smooth(3.4f,5.2f,t)*(1-smooth(10.2f,12.0f,t)); float nr_=smooth(9.7f,10.7f,t)*(1-smooth(11.3f,12.3f,t)); return mix(3.6f,5.2f,sea)+2.0f*nr_; }
