// prof.h - own sampling profiler: stops the worker threads now and then and notes where they are (env PROF=file)
#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <vector>
#include <cstdio>
struct Prof{ std::vector<unsigned long long> pc; volatile bool stop=false; HANDLE th=nullptr; const char*fn=nullptr; unsigned long long base=0;
  static DWORD WINAPI run(void*p){ Prof&P=*(Prof*)p; DWORD me=GetCurrentThreadId(),pid=GetCurrentProcessId(); SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_HIGHEST); while(!P.stop){ HANDLE sn=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0); THREADENTRY32 e; e.dwSize=sizeof e; std::vector<DWORD> ids; if(Thread32First(sn,&e)) do{ if(e.th32OwnerProcessID==pid&&e.th32ThreadID!=me) ids.push_back(e.th32ThreadID); }while(Thread32Next(sn,&e)); CloseHandle(sn); std::vector<HANDLE> hs; for(DWORD i:ids){ HANDLE h=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,i); if(h)hs.push_back(h);} for(int k=0;k<60&&!P.stop;k++){ for(HANDLE h:hs){ if(SuspendThread(h)==(DWORD)-1) continue; CONTEXT c; c.ContextFlags=CONTEXT_CONTROL; if(GetThreadContext(h,&c)) P.pc.push_back(c.Rip); ResumeThread(h); } Sleep(5); } for(HANDLE h:hs)CloseHandle(h); } return 0; }
  Prof(){ fn=getenv("PROF"); if(fn){ base=(unsigned long long)GetModuleHandleA(nullptr); pc.reserve(1<<20); th=CreateThread(nullptr,0,run,this,0,nullptr);} }
  void end(){ if(!fn) return; stop=true; WaitForSingleObject(th,2000); FILE*f=fopen(fn,"w"); for(auto x:pc) fprintf(f,"0x%llx\n",x-base+0x140000000ull); fclose(f); fn=nullptr; } };
