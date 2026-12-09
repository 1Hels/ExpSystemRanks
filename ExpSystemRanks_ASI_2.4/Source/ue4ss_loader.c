/* UE4SS Lua C module: no Lua or UE4SS ABI calls are needed.
   Resolve the shared core by an absolute path beside the game EXE. */
typedef void *H;typedef unsigned long D;typedef unsigned short W;
#define IMP __declspec(dllimport)
IMP D GetModuleFileNameW(H,W*,D);
IMP H LoadLibraryExW(const W*,H,D);
IMP void *GetProcAddress(H,const char*);
IMP int FreeLibrary(H);
IMP void OutputDebugStringW(const W*);
__declspec(dllexport) int luaopen_ESRBootstrap(void *lua){
 (void)lua;
 W path[1024];D n=GetModuleFileNameW(0,path,1024);
 if(!n||n>=1000)goto fail;
 while(n&&path[n-1]!=L'\\')n--;
 if(!n)goto fail;
 const W tail[]=L"ESRNativeCore.dll";
 for(unsigned i=0;i<sizeof(tail)/sizeof(W);i++)path[n+i]=tail[i];
 H core=LoadLibraryExW(path,0,0x1100);
 if(!core)goto fail;
 int (*start)(void)=(int(*)(void))GetProcAddress(core,"ESR_Start");
 int ok=start&&start();FreeLibrary(core);
 if(ok)return 0;
 fail:OutputDebugStringW(L"ESRBootstrap: core startup failed");return 0;
}
int DllMain(H m,D reason,void*r){(void)m;(void)reason;(void)r;return 1;}
