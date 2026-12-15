#ifndef ESR_BOOTSTRAP_LOG_H
#define ESR_BOOTSTRAP_LOG_H
/* Adapter failures occur before the shared core has a usable log handle.
   Append, never truncate; if the core already owns the log, debug output
   remains available. No Lua API and no save-file access. */
IMP D GetModuleFileNameW(H,W*,D);
IMP H CreateFileW(const W*,D,D,void*,D,D,H);
IMP int WriteFile(H,const void*,D,D*,void*);
IMP int CloseHandle(H);
IMP void OutputDebugStringW(const W*);
static void bootstrap_failure(const char *message,D capacity){
 W debug[160];D len=0;
 const D limit=capacity<159?capacity:159;
 while(len<limit){unsigned char ch=(unsigned char)message[len];if(!ch)break;debug[len]=(W)ch;len++;}
 debug[len]=0;OutputDebugStringW(debug);
 W path[1024];D n=GetModuleFileNameW(0,path,1024);
 if(!n||n>=1000)return;
 while(n&&path[n-1]!=L'\\')n--;
 if(!n)return;
 const W tail[]=L"ExpSystemRanks.log";
 for(unsigned i=0;i<sizeof(tail)/sizeof(W);i++)path[n+i]=tail[i];
 /* FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_ALWAYS. */
 H file=CreateFileW(path,4,3,0,4,0x80,0);
 if(file==(H)-1)return;
 D written=0;
 WriteFile(file,message,len,&written,0);
 CloseHandle(file);
}
#endif
