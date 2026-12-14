int ESR_Start(void){
 if(__atomic_exchange_n(&core_started,1,__ATOMIC_ACQ_REL))return 1;
 D n=GetModuleFileNameW(core_module,path,1024);
 if(!n||n>=1000)goto failed;
 while(n&&path[n-1]!=L'\\')n--;
 if(!n)goto failed;
 const W suffix[]=L"ExpSystemRanks.log";
 for(unsigned i=0;i<sizeof(suffix)/sizeof(W);i++)path[n+i]=suffix[i];
 H pinned=0;
 if(!GetModuleHandleExW(5,(const W*)(U)&ESR_Start,&pinned))goto failed;
 H t=CreateThread(0,0,worker,0,0,0);
 if(!t)goto failed;
 CloseHandle(t);return 1;
 failed:__atomic_store_n(&core_started,0,__ATOMIC_RELEASE);return 0;
}
