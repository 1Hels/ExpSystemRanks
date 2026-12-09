/* ASI adapter: core import, no gameplay logic. */
typedef void *H;typedef unsigned long D;typedef unsigned long long U;
#define IMP __declspec(dllimport)
IMP int ESR_Start(void);
IMP H CreateThread(void*,U,D(*)(void*),void*,D,D*);
IMP int CloseHandle(H);
static D launch(void*p){(void)p;return ESR_Start()?0:1;}
int DllMain(H m,D reason,void*r){(void)m;(void)r;if(reason==1){H t=CreateThread(0,0,launch,0,0,0);if(t)CloseHandle(t);}return 1;}
