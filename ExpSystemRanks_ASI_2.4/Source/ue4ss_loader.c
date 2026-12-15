/* UE4SS Lua C module: no Lua or UE4SS ABI calls are needed.
   Resolve the shared core by an absolute path beside the game EXE. */
typedef void *H;typedef unsigned long D;typedef unsigned short W;
#define IMP __declspec(dllimport)
#include "bootstrap_log.h"
#include "adapter_provenance.h"
IMP H LoadLibraryExW(const W*,H,D);
IMP void *GetProcAddress(H,const char*);
IMP int FreeLibrary(H);
__declspec(dllexport) int luaopen_ESRBootstrap(void *lua){
 (void)lua;
 W path[1024];D n=GetModuleFileNameW(0,path,1024);
 if(!n||n>=1000)goto bad_path;
 while(n&&path[n-1]!=L'\\')n--;
 if(!n)goto bad_path;
 const W tail[]=L"ESRNativeCore.dll";
 for(unsigned i=0;i<sizeof(tail)/sizeof(W);i++)path[n+i]=tail[i];
 H core=LoadLibraryExW(path,0,0x1100);
 if(!core){bootstrap_failure("ESR_BOOTSTRAP_FAILURE UE4SS CORE_LOAD\r\n",(D)sizeof("ESR_BOOTSTRAP_FAILURE UE4SS CORE_LOAD\r\n"));return 0;}
 int (*start)(unsigned)=(int(*)(unsigned))GetProcAddress(core,"ESR_StartWithEdition");
 int (*status)(void)=(int(*)(void))GetProcAddress(core,"ESR_Status");
 if(!start||!status){FreeLibrary(core);bootstrap_failure("ESR_BOOTSTRAP_FAILURE UE4SS CORE_EXPORTS\r\n",(D)sizeof("ESR_BOOTSTRAP_FAILURE UE4SS CORE_EXPORTS\r\n"));return 0;}
 int ok=start(ESR_ADAPTER_UE4SS);
 int state=status();
 FreeLibrary(core);
 if(!ok||state==3)bootstrap_failure("ESR_BOOTSTRAP_FAILURE UE4SS CORE_START\r\n",(D)sizeof("ESR_BOOTSTRAP_FAILURE UE4SS CORE_START\r\n"));
 /* Lua require() only reports that the module function returned. Its result
    cannot establish readiness; do not pretend to return Lua values. */
 return 0;
 bad_path:bootstrap_failure("ESR_BOOTSTRAP_FAILURE UE4SS EXE_PATH\r\n",(D)sizeof("ESR_BOOTSTRAP_FAILURE UE4SS EXE_PATH\r\n"));return 0;
}
int DllMain(H m,D reason,void*r){(void)m;(void)reason;(void)r;return 1;}
