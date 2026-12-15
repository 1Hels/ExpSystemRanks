/* ASI adapter: core import, no gameplay logic. */
typedef void *H;typedef unsigned long D;typedef unsigned long long U;typedef unsigned short W;
#define IMP __declspec(dllimport)
#include "bootstrap_log.h"
#include "adapter_provenance.h"
IMP int ESR_StartWithEdition(unsigned);
IMP H CreateThread(void*,U,D(*)(void*),void*,D,D*);
static D launch(void*p){
 (void)p;
 if(ESR_StartWithEdition(ESR_ADAPTER_ASI))return 0;
 bootstrap_failure("ESR_BOOTSTRAP_FAILURE ASI CORE_START\r\n",(D)sizeof("ESR_BOOTSTRAP_FAILURE ASI CORE_START\r\n"));
 return 1;
}
int DllMain(H m,D reason,void*r){
 (void)m;(void)r;
 if(reason==1){
  H t=CreateThread(0,0,launch,0,0,0);
  if(t)CloseHandle(t);
  else OutputDebugStringW(L"ESR_BOOTSTRAP_FAILURE ASI LAUNCH_THREAD");
 }
 return 1;
}
