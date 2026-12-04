/* NativeDeathReader 1.1 development test. Read-only parser; embedded OOZ. */
typedef unsigned char U8; typedef unsigned int U32; typedef unsigned long long U64; typedef long long I64;
static char out[4096]; static U32 pos;
#include "death_api.h"
static DeathSample selected;
static void clear_selected(void){selected=(DeathSample){0};}
static void s(const char *v){while(*v && pos<sizeof(out)-1)out[pos++]=*v++;out[pos]=0;}
static void num(U64 n){char a[24];int i=0;do{a[i++]=(char)('0'+n%10);n/=10;}while(n);while(i){char q[2]={a[--i],0};s(q);}}
static U32 u32(const U8 *p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static U32 u16(const U8 *p){return (U32)p[0]|((U32)p[1]<<8);}
static int eq(const U8 *b,const char *a,U32 n){for(U32 i=0;i<n;i++)if(b[i]!=(U8)a[i])return 0;return 1;}
static int fail(const char *m){pos=0;s("ERROR ");s(m);s("\n");return 0;}
static U32 crc(const U8*b,U32 n){U32 c=~0u;for(U32 i=0;i<n;i++){c^=b[i];for(int j=0;j<8;j++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}return ~c;}
static void hex(const U8*b,U32 n){const char*h="0123456789ABCDEF";for(U32 i=0;i<n;i++){char v[3]={h[b[i]>>4],h[b[i]&15],0};s(v);}}
static int parse(const U8*b,U32 n){
 U32 slots[3],cnt=0,seen=0;pos=0;clear_selected();
 if(n<11||u32(b)!=190)return fail("unknown_header");
 U32 active=u32(b+5), expected=u16(b+9);if(expected>3)return fail("slot_count");
 for(U32 j=11;j+8<=n;j++)if(eq(b+j,"\x06\x00Slot_",7)&&b[j+7]>='0'&&b[j+7]<='2'){if(cnt==3)return fail("extra_slot");slots[cnt++]=j;}
 if(cnt!=expected)return fail("slot_count_mismatch");
 selected.active=active; selected.count=cnt; s("HEADER active_candidate=");num(active);s(" slots=");num(cnt);s(" raw=");num(n);s("\n");
 for(U32 i=0;i<cnt;i++){
  U32 p=slots[i]+2,end=i+1<cnt?slots[i+1]:n,slot=b[p+5]-'0';
  if((seen&(1u<<slot))||p+28>end)return fail("invalid_slot");seen|=1u<<slot; for(U32 z=0;z<i;z++){U32 k=0;while(k<16&&b[slots[z]+14+k]==b[p+12+k])k++;if(k==16)return fail("duplicate_campaign_id");}
  U32 a=0,ac=0;for(U32 j=p;j+15<=end;j++)if(eq(b+j,"\x09\x00" "Analytics" "\xbe\x00\x00\x00",15)){a=j+2;ac++;}
  if(slot==active)for(U32 j=0;j<16;j++)selected.id[j]=b[p+12+j];
  s("SLOT Slot_");num(slot);s(" id=");hex(b+p+12,16);s(" deaths=");
  if(ac!=1){s("UNKNOWN analytics_matches=");num(ac);s("\n");continue;}
  if(a+24>end||u32(b+a+17)!=190||b[a+21]!=0)return fail("analytics_header");
  U32 k=u16(b+a+22),start=a+24,death=0,found=0;if(k>1024||k>(end-start)/8)return fail("stats_length");
  for(U32 j=0;j<k;j++){U32 q=start+j*8,key=u32(b+q),v=u32(b+q+4);for(U32 z=0;z<j;z++)if(u32(b+start+z*8)==key)return fail("duplicate_stat");if(key==2){if(v>0x7fffffff)return fail("negative_deaths");death=v;found=1;}}
  if(found&&slot==active){selected.deaths=death;selected.known=1;}
  if(!found)s("UNKNOWN");else{num(death);s(" penalty=");num((U64)death*25);}s(" analytics_offset=");num(a);s("\n");
 }
 if(active>2||!(seen&(1u<<active))){selected.known=0;s("ACTIVE unavailable\n");}
 return 1;
}
/* Common container decoder. The worker and portable integration test share it. */
int DCR_DecodeOoz(const U8*, U32, U8*, U32);
static int decode_campaign(const U8 *packed, U32 sz, U8 *decoded) {
 if(sz<12||sz>64u*1024u*1024u)return fail("save_size");
 U32 raw=u32(packed);if(raw<11||raw>52u*1024u*1024u)return fail("raw_size");
 if(crc(packed,sz-4)!=u32(packed+sz-4))return fail("crc_mismatch_retry");
 if(packed[4]!=0x8c||packed[5]!=6)return fail("unsupported_kraken_header");
 /* Original four-byte length and four-byte CRC are not part of the OOZ stream. */
 if(!DCR_DecodeOoz(packed+4,sz-8,decoded,raw))return fail("ooz_decode_failed");
 return parse(decoded,raw);
}

#ifdef _WIN32
int _fltused=0; /* MSVC-target decoder floating-point runtime marker. */
#define IMP __declspec(dllimport)
typedef unsigned short W; typedef void* H;
IMP U32 GetEnvironmentVariableW(const W*,W*,U32); IMP H CreateFileW(const W*,U32,U32,H,U32,U32,H); IMP int ReadFile(H,void*,U32,U32*,H); IMP U32 GetFileSize(H,U32*); IMP int CloseHandle(H); IMP U32 GetFileAttributesW(const W*);
void* malloc(__SIZE_TYPE__); void free(void*);
static W path[4096],base[4096],env[4096],config[4096];
static U8 *cache; static U32 cached_size; static DeathSample cached; static int locked_platform=-1;
static U32 wl(const W*p){U32 n=0;while(p[n])n++;return n;}
static int cp(W*d,const W*p){U32 n=wl(p);if(n>=4096)return 0;for(U32 i=0;i<=n;i++)d[i]=p[i];return 1;}
static int join(W*d,const W*a,const W*b){U32 x=wl(a),y=wl(b);if(x+y>=4096)return 0;for(U32 i=0;i<x;i++)d[i]=a[i];for(U32 i=0;i<=y;i++)d[x+i]=b[i];return 1;}
static int parent(W*p){U32 n=wl(p);while(n&&p[n-1]!='\\'&&p[n-1]!='/')n--;if(!n)return 0;p[n-1]=0;return 1;}

/* Restrict lookup to documented desktop store paths. Never guess between saves. */
static const W *const platform_suffix[]={((const W*)L"\\Stalker2\\Saved\\GOG\\SaveGames\\CampaignsSave.sav"),((const W*)L"\\Stalker2\\Saved\\STEAM\\SaveGames\\CampaignsSave.sav"),((const W*)L"\\Stalker2\\Saved\\EOS\\SaveGames\\CampaignsSave.sav")};



static int platform_choice(void){
 if(!join(config,base,((const W*)L"\\DCR_platform.txt")))return -2;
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
#include "platform_profile.h"
IMP H GetModuleHandleW(const W*);
IMP int ReadProcessMemory(H,const void*,void*,U64,U64*);
static int read_image(const void*address,void*buffer,U64 size){
 U64 got=0;return ReadProcessMemory((H)(I64)-1,address,buffer,size,&got)&&got==size;
}
static int running_profile(void){
 const U8*image=(const U8*)GetModuleHandleW(0);U8 dos[64],pe[92];
 if(!image||!read_image(image,dos,sizeof(dos))||u16(dos)!=0x5a4d)return 0;
 U32 off=u32(dos+60);if(off<64||off>0x100000||!read_image(image+off,pe,sizeof(pe)))return 0;
 if(u32(pe)!=0x4550||u16(pe+4)!=0x8664||u16(pe+20)<68||u16(pe+24)!=0x20b)return 0;
 return dcr_profile(u32(pe+80),u32(pe+8),u32(pe+88));
}
static int select_save(void){
 U32 n=GetEnvironmentVariableW(((const W*)L"LOCALAPPDATA"),env,4096);if(!n||n>=4096)return fail("save_path");
 int choice=running_profile();if(!choice)choice=platform_choice();unsigned mask=0;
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

/* Called only on ASI worker; read-only game-save access, no Lua, no status-file protocol. */
DCR_API int esr_death_read(const W* modulepath,DeathSample* result){
 if(!cp(base,modulepath)||!parent(base)||!select_save())return 0;
 H f=CreateFileW(path,0x80000000u,7,0,3,0x80,0);if(f==(H)(I64)-1)return fail("save_open");
 U32 hi=0,sz=GetFileSize(f,&hi),got=0;if(hi||sz<12||sz>64u*1024u*1024u){CloseHandle(f);return fail("save_size");}
 U8* src=malloc(sz);if(!src){CloseHandle(f);return fail("allocation");}int ok=ReadFile(f,src,sz,&got,0);CloseHandle(f);if(!ok||got!=sz){free(src);return fail("save_read");}
 if(cache&&cached_size==sz){U32 i=0;while(i<sz&&cache[i]==src[i])i++;if(i==sz){free(src);*result=cached;return cached.known!=0;}}
 U32 raw=u32(src);if(raw<11||raw>52u*1024u*1024u){free(src);return fail("raw_size");}U8* dst=malloc(raw);if(!dst){free(src);return fail("allocation");}
 ok=decode_campaign(src,sz,dst);free(dst);if(!ok||!selected.known){free(src);return 0;}free(cache);cache=src;cached_size=sz;cached=selected;*result=cached;return 1;
}
DCR_API const char* esr_death_error(void){return out;}
DCR_API void esr_death_reset(void){free(cache);cache=0;cached_size=0;}
int DllMain(H instance,U32 reason,void* reserved){(void)instance;(void)reason;(void)reserved;return 1;}
#endif
