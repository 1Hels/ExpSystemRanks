/* DCR 2.1 test. Read-only parser; external standalone ooz decoder. */
typedef unsigned char U8; typedef unsigned int U32; typedef unsigned long long U64; typedef long long I64;
static char out[4096]; static U32 pos;
static void s(const char *v){while(*v && pos<sizeof(out)-1)out[pos++]=*v++;out[pos]=0;}
static void num(U64 n){char a[24];int i=0;do{a[i++]=(char)('0'+n%10);n/=10;}while(n);while(i){char q[2]={a[--i],0};s(q);}}
static U32 u32(const U8 *p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static U32 u16(const U8 *p){return (U32)p[0]|((U32)p[1]<<8);}
static int eq(const U8 *b,const char *a,U32 n){for(U32 i=0;i<n;i++)if(b[i]!=(U8)a[i])return 0;return 1;}
static int fail(const char *m){pos=0;s("ERROR ");s(m);s("\n");return 0;}
static U32 crc(const U8*b,U32 n){U32 c=~0u;for(U32 i=0;i<n;i++){c^=b[i];for(int j=0;j<8;j++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}return ~c;}
static void hex(const U8*b,U32 n){const char*h="0123456789ABCDEF";for(U32 i=0;i<n;i++){char v[3]={h[b[i]>>4],h[b[i]&15],0};s(v);}}
static int parse(const U8*b,U32 n){
 U32 slots[3],cnt=0,seen=0;pos=0;
 if(n<11||u32(b)!=190)return fail("unknown_header");
 U32 active=u32(b+5), expected=u16(b+9);if(expected>3)return fail("slot_count");
 for(U32 j=11;j+8<=n;j++)if(eq(b+j,"\x06\x00Slot_",7)&&b[j+7]>='0'&&b[j+7]<='2'){if(cnt==3)return fail("extra_slot");slots[cnt++]=j;}
 if(cnt!=expected)return fail("slot_count_mismatch");
 s("HEADER active_candidate=");num(active);s(" slots=");num(cnt);s(" raw=");num(n);s("\n");
 for(U32 i=0;i<cnt;i++){
  U32 p=slots[i]+2,end=i+1<cnt?slots[i+1]:n,slot=b[p+5]-'0';
  if((seen&(1u<<slot))||p+28>end)return fail("invalid_slot");seen|=1u<<slot;
  U32 a=0,ac=0;for(U32 j=p;j+15<=end;j++)if(eq(b+j,"\x09\x00" "Analytics" "\xbe\x00\x00\x00",15)){a=j+2;ac++;}
  s("SLOT Slot_");num(slot);s(" id=");hex(b+p+12,16);s(" deaths=");
  if(ac!=1){s("UNKNOWN analytics_matches=");num(ac);s("\n");continue;}
  if(a+24>end||u32(b+a+17)!=190||b[a+21]!=0)return fail("analytics_header");
  U32 k=u16(b+a+22),start=a+24,death=0,found=0;if(k>1024||k>(end-start)/8)return fail("stats_length");
  for(U32 j=0;j<k;j++){U32 q=start+j*8,key=u32(b+q),v=u32(b+q+4);for(U32 z=0;z<j;z++)if(u32(b+start+z*8)==key)return fail("duplicate_stat");if(key==2){if(v>0x7fffffff)return fail("negative_deaths");death=v;found=1;}}
  if(!found)s("UNKNOWN");else{num(death);s(" penalty=");num((U64)death*25);}s(" analytics_offset=");num(a);s("\n");
 }
 if(active>2||!(seen&(1u<<active)))s("ACTIVE unavailable\n");
 return 1;
}
#ifdef _WIN32
typedef unsigned short W; typedef void* H;
#define IMP __declspec(dllimport)
IMP U32 GetModuleFileNameW(H,W*,U32);IMP U32 GetEnvironmentVariableW(const W*,W*,U32);IMP H CreateFileW(const W*,U32,U32,H,U32,U32,H);IMP int ReadFile(H,void*,U32,U32*,H);IMP int WriteFile(H,const void*,U32,U32*,H);IMP U32 GetFileSize(H,U32*);IMP int CloseHandle(H);IMP H LoadLibraryExW(const W*,H,U32);IMP void* GetProcAddress(H,const char*);IMP int FreeLibrary(H);IMP void ExitProcess(U32);IMP H GetStdHandle(U32);
#define WSTR(x) ((const W*)L##x)
static W path[4096],base[4096],game[4096],env[4096],lib[4096];
static U8 src[64*1024*1024],dst[64*1024*1024],cached[64*1024*1024];
static U32 cached_size, current_size; static H module; static volatile long request; static long started;
static U32 wl(const W*p){U32 n=0;while(p[n])n++;return n;}
static int cp(W*d,const W*p){U32 n=wl(p);if(n>=4096)return 0;for(U32 i=0;i<=n;i++)d[i]=p[i];return 1;}
static int join(W*d,const W*a,const W*b){U32 x=wl(a),y=wl(b);if(x+y>=4096)return 0;for(U32 i=0;i<x;i++)d[i]=a[i];for(U32 i=0;i<=y;i++)d[x+i]=b[i];return 1;}
static int parent(W*p){U32 n=wl(p);while(n&&p[n-1]!='\\'&&p[n-1]!='/')n--;if(!n)return 0;p[n-1]=0;return 1;}
typedef struct { U32 cb; W *reserved,*desktop,*title; U32 x,y,xsize,ysize,xchars,ychars,fill,flags; unsigned short show,cbReserved; U8 *reserved2; H in,out,err; } STARTUP;
typedef struct { H process,thread; U32 pid,tid; } PROC;
IMP int CreateProcessW(const W*,W*,void*,void*,int,U32,void*,const W*,STARTUP*,PROC*);
IMP U32 WaitForSingleObject(H,U32); IMP int GetExitCodeProcess(H,U32*); IMP int TerminateProcess(H,U32); IMP int DeleteFileW(const W*); IMP U32 GetCurrentProcessId(void); IMP U32 GetFileAttributesW(const W*);
static W input[4096],output[4096],exe[4096],cmd[256];
static STARTUP si;static PROC pi;
static W iname[40],oname[40];
static void tempname(W*d,U32 pid,const W*ext){const W*p=WSTR("dcr21_");U32 j=0;while(*p)d[j++]=*p++;for(int i=7;i>=0;i--)d[j++]=WSTR("0123456789abcdef")[(pid>>(i*4))&15];while(*ext)d[j++]=*ext++;d[j]=0;}
static void append(W*d,const W*p){U32 j=wl(d);while(*p)d[j++]=*p++;d[j]=0;}
/* Restrict lookup to documented desktop store paths. Never guess between saves. */
static const W *const platform_suffix[]={WSTR("\\Stalker2\\Saved\\GOG\\SaveGames\\CampaignsSave.sav"),WSTR("\\Stalker2\\Saved\\STEAM\\SaveGames\\CampaignsSave.sav"),WSTR("\\Stalker2\\Saved\\EOS\\SaveGames\\CampaignsSave.sav")};
static const char *const platform_name[]={"GOG","STEAM","EOS"};
static int locked_platform=-1;
static W config[4096];
static int platform_choice(void){
 if(!join(config,base,WSTR("\\DCR_platform.txt")))return -2;
 U32 attr=GetFileAttributesW(config);if(attr==~0u)return 0; /* absent: auto */
 H f=CreateFileW(config,0x80000000u,7,0,3,0x80,0);if(f==(H)(I64)-1)return -2;
 U8 b[32];U32 n=0;int ok=ReadFile(f,b,sizeof(b),&n,0);CloseHandle(f);if(!ok||n==sizeof(b))return -2;
 U32 a=0;while(a<n&&(b[a]==' '||b[a]=='\r'||b[a]=='\n'||b[a]=='\t'))a++;
 while(n>a&&(b[n-1]==' '||b[n-1]=='\r'||b[n-1]=='\n'||b[n-1]=='\t'))n--;
 for(U32 i=a;i<n;i++)if(b[i]>='a'&&b[i]<='z')b[i]-=32;
 if(n-a==4&&eq(b+a,"AUTO",4))return 0;
 if(n-a==3&&eq(b+a,"GOG",3))return 1;
 if(n-a==5&&eq(b+a,"STEAM",5))return 2;
 if(n-a==3&&eq(b+a,"EOS",3))return 3;
 return -2;
}
static int choose_platform(int choice,unsigned mask){
 if(choice<0||choice>3)return -2;
 if(choice)return (mask&(1u<<(choice-1)))?choice-1:-1;
 if(!mask)return -1;
 if(mask&(mask-1))return -3;
 return mask==1?0:mask==2?1:2;
}
static int select_save(void){
 U32 n=GetEnvironmentVariableW(WSTR("LOCALAPPDATA"),env,4096);if(!n||n>=4096)return fail("save_path");
 int choice=platform_choice();unsigned mask=0;
 for(int i=0;i<3;i++){
  if(!join(path,env,platform_suffix[i]))return fail("save_path");
  U32 attr=GetFileAttributesW(path);if(attr!=~0u&&!(attr&16))mask|=1u<<i;
 }
 int selected=choose_platform(choice,mask);
 if(selected==-2)return fail("invalid_DCR_platform_txt");
 if(selected==-3)return fail("multiple_platforms_set_DCR_platform_txt_and_restart");
 if(selected<0)return fail("no_supported_save_found");
 if(locked_platform>=0&&locked_platform!=selected)return fail("platform_changed_restart_game");
 if(!join(path,env,platform_suffix[selected]))return fail("save_path");
 locked_platform=selected;return 1;
}
static int run(void){
 U32 n=GetModuleFileNameW(module,base,4096);if(!n||n>=4096||!parent(base))return fail("module_path");
 if(!join(exe,base,WSTR("\\ooz.exe"))||GetFileAttributesW(exe)==~0u)return fail("ooz_exe_missing_next_to_native_DLL");
 if(!select_save())return 0;
 H f=CreateFileW(path,0x80000000u,7,0,3,0x80,0);if(f==(H)(I64)-1)return fail("save_open");
 U32 hi=0,sz=GetFileSize(f,&hi),got=0;if(hi||sz<12||sz>sizeof(src)){CloseHandle(f);return fail("save_size");}
 int ok=ReadFile(f,src,sz,&got,0);CloseHandle(f);if(!ok||got!=sz)return fail("save_read");
 current_size=sz;
 if(cached_size==sz){U32 i=0;while(i<sz&&cached[i]==src[i])i++;if(i==sz)return 2;}
 U32 raw=u32(src);if(raw<11||raw>52*1024*1024)return fail("raw_size");
 if(crc(src,sz-4)!=u32(src+sz-4))return fail("crc_mismatch_retry");
 if(src[4]!=0x8c||src[5]!=6)return fail("unsupported_kraken_header");
 U32 pid=GetCurrentProcessId();tempname(iname,pid,WSTR(".packed"));tempname(oname,pid,WSTR(".raw"));
 if(!join(input,base,WSTR("\\"))||wl(input)+wl(iname)>=4096||!join(output,base,WSTR("\\"))||wl(output)+wl(oname)>=4096)return fail("temp_path");
 append(input,iname);append(output,oname);
 f=CreateFileW(input,0x40000000u,0,0,2,0x80,0);if(f==(H)(I64)-1)return fail("temp_create");
 /* ooz accepts an 8-byte little endian raw length; the save uses 4. Strip its CRC. */
 U8 hdr[8]={src[0],src[1],src[2],src[3],0,0,0,0};U32 wrote=0;
 ok=WriteFile(f,hdr,8,&wrote,0)&&wrote==8&&WriteFile(f,src+4,sz-8,&wrote,0)&&wrote==sz-8;CloseHandle(f);
 if(!ok){DeleteFileW(input);return fail("temp_write");}
 DeleteFileW(output);cp(cmd,WSTR("ooz.exe -d -f -q "));append(cmd,iname);append(cmd,WSTR(" "));append(cmd,oname);
 si.cb=sizeof(si);
 if(!CreateProcessW(exe,cmd,0,0,0,0x08000000u,0,base,&si,&pi)){DeleteFileW(input);return fail("ooz_start");}
 U32 wait=WaitForSingleObject(pi.process,10000),code=1;
 if(wait!=0){TerminateProcess(pi.process,1);WaitForSingleObject(pi.process,1000);}else GetExitCodeProcess(pi.process,&code);
 CloseHandle(pi.thread);CloseHandle(pi.process);DeleteFileW(input);
 if(wait!=0||code){DeleteFileW(output);return fail(wait!=0?"ooz_timeout":"ooz_decode_failed");}
 f=CreateFileW(output,0x80000000u,7,0,3,0x80,0);if(f==(H)(I64)-1){DeleteFileW(output);return fail("ooz_output_missing");}
 hi=0;U32 actual=GetFileSize(f,&hi);got=0;ok=!hi&&actual==raw&&ReadFile(f,dst,raw,&got,0)&&got==raw;CloseHandle(f);DeleteFileW(output);
 if(!ok)return fail("ooz_output_size");
 if(!parse(dst,raw))return 0;s("PLATFORM ");s(platform_name[locked_platform]);s("\nDECODER source=ooz_standalone_hidden\nOK\n");return 1;
}

IMP H CreateThread(void*,U64,U32(*)(void*),void*,U32,U32*);
IMP void Sleep(U32); IMP int MoveFileExW(const W*,const W*,U32);
IMP int GetModuleHandleExW(U32,const W*,H*);
static W report[4096],pending[4096];
IMP void GetSystemTimeAsFileTime(U64*);
static int publish(long generation){
 H f=CreateFileW(pending,0x40000000u,0,0,2,0x80,0);
 if(f==(H)(I64)-1)return 0;
 static char original[4096]; U32 original_pos=pos; for(U32 i=0;i<=pos;i++)original[i]=out[i];
 U64 ft=0;GetSystemTimeAsFileTime(&ft);pos=0;s("GEN ");num(generation);s(" AT ");num(ft/10000000ULL-11644473600ULL);s("\n");
 U32 wrote=0;int ok=WriteFile(f,out,pos,&wrote,0)&&wrote==pos&&WriteFile(f,original,original_pos,&wrote,0)&&wrote==original_pos;CloseHandle(f);
 pos=original_pos;for(U32 i=0;i<=pos;i++)out[i]=original[i];
 if(ok)ok=MoveFileExW(pending,report,1|8);
 if(!ok)DeleteFileW(pending);return ok;
}
static U32 worker(void*unused){
 long previous=0;unsigned heartbeat=0;
 for(;;){
  long generation=__atomic_load_n(&request,__ATOMIC_ACQUIRE);
  if(generation&1){
   if(generation!=previous){cached_size=0;heartbeat=0;previous=generation;}
   int result=run();
   if(__atomic_load_n(&request,__ATOMIC_ACQUIRE)==generation){
    if(result!=2||++heartbeat>=3){
     heartbeat=0;
     if(publish(generation)&&result==1){for(U32 i=0;i<current_size;i++)cached[i]=src[i];cached_size=current_size;}
     else if(result!=2)cached_size=0;
    }
   }
  }else{previous=0;cached_size=0;}
  Sleep(1000);
 }
 return 0;
}
int DllMain(H instance,U32 reason,void*reserved){if(reason==1)module=instance;return 1;}
__declspec(dllexport) int luaopen_dcr_native(void*L){
 if(!started){
  U32 n=GetModuleFileNameW(module,base,4096);
  if(!n||n>=4096||!parent(base))return 0;
  if(!join(report,base,WSTR("\\DCR_multi_status.txt"))||!join(pending,base,WSTR("\\DCR_multi_status.tmp")))return 0;
  DeleteFileW(report);DeleteFileW(pending);
  if(GetFileAttributesW(report)!=~0u)return 0;
  H pinned=0;if(!GetModuleHandleExW(5,(const W*)&luaopen_dcr_native,&pinned))return 0;
  H t=CreateThread(0,0,worker,0,0,0);if(!t)return 0;CloseHandle(t);started=1;
 }
 long g=__atomic_load_n(&request,__ATOMIC_ACQUIRE);if(!(g&1))__atomic_store_n(&request,g+1,__ATOMIC_RELEASE);
 return 0;
}
__declspec(dllexport) int luaopen_dcr_stop(void*L){long g=__atomic_load_n(&request,__ATOMIC_ACQUIRE);if(g&1)__atomic_store_n(&request,g+1,__ATOMIC_RELEASE);return 0;}
#else
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){if(argc!=2)return 2;FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);if(n<0||n>64*1024*1024)return 2;U8*b=malloc(n);if(!b||fread(b,1,n,f)!=(unsigned long)n)return 2;fclose(f);int ok=parse(b,n);puts(out);free(b);return ok?0:1;}
#endif
