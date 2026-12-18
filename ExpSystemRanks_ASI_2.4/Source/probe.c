/* ESR 2.5 Alpha 5 shared native core. */
int _fltused=0;
typedef void *H; typedef unsigned long D; typedef unsigned long long U; typedef unsigned short W;
/* Freestanding MSVC-target runtime helpers emitted by Clang for aggregate copies. */
void* memcpy(void* dst,const void* src,__SIZE_TYPE__ n){volatile unsigned char*d=dst;const volatile unsigned char*s=src;for(__SIZE_TYPE__ i=0;i<n;i++)d[i]=s[i];return dst;}
void* memset(void* dst,int c,__SIZE_TYPE__ n){volatile unsigned char*d=dst;for(__SIZE_TYPE__ i=0;i<n;i++)d[i]=(unsigned char)c;return dst;}
#define IMP __declspec(dllimport)
IMP D GetModuleFileNameW(H,W*,D); IMP H GetModuleHandleW(const W*); IMP H GetCurrentProcess(void);
IMP int ReadProcessMemory(H,const void*,void*,U,U*); IMP H CreateFileW(const W*,D,D,void*,D,D,H);
IMP int WriteFile(H,const void*,D,D*,void*); IMP int CloseHandle(H); IMP H CreateThread(void*,U,D(*)(void*),void*,D,D*); IMP void Sleep(D); IMP U GetTickCount64(void); IMP short GetAsyncKeyState(int);
IMP D GetEnvironmentVariableW(const W*,W*,D); IMP int MoveFileExW(const W*,const W*,D);
static H logf, self; static W statepath[1024], temppath[1024]; static U image; static int names_ok=1; static W path[1024]; static unsigned char items[24*512];
#include "game_profiles.h"
#include "adapter_state.inc"
static const GameProfile *profile;
static const GameProfile *layout_profile;
static GameProfile dynamic_profile;
static int layout_known_mode(void){return layout_profile&&layout_profile!=&dynamic_profile;}
static int diagnostic_verbose;
IMP D GetCurrentThreadId(void);
#include "game_log.inc"
static void hex(U v){char s[19]="0x0000000000000000";for(int i=17;i>=2;i--){s[i]="0123456789ABCDEF"[v&15];v>>=4;}str(s);}
static void field(const char*s,U v){str(s);hex(v);str("\r\n");}
static int rd(U a,void*p,U n){U got=0;return a>=0x10000 && a<0x800000000000ULL && ReadProcessMemory(self,(void*)a,p,n,&got)&&got==n;}
static U q(U a){U v=0;rd(a,&v,8);return v;} static D d(U a){D v=0;rd(a,&v,4);return v;}
static U from(const unsigned char*p){U v=0;for(int i=7;i>=0;i--)v=(v<<8)|p[i];return v;}
typedef struct {W* data; int num,cap;} FString;
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int executable(U a){return a>=image+0x1000 && a<image+profile->size;}
static int code_page(U a);
#include "native_entry.inc"
/* UE4SS reports FName::ToString(const FName*, FString&) and FMalloc::Free slot 0x48. */
static int name(U id,char*out){
 if(!names_ok||!profile||!out)return 0;
 FString f={0,0,0};W buf[256];U alloc=0,vt=0,fre=0,again=0;
 /* Reject uncertain allocation identity before invoking the engine. A
    pre-call rejection is retryable; ambiguous ownership after a call is not. */
 if(!rd(image+profile->gmalloc,&alloc,8)||!alloc||!rd(alloc,&vt,8)||!vt||
    !rd(vt+0x48,&fre,8)||!executable(fre)||!code_page(fre)||!native_entry_ready(0)||
    !rd(image+profile->gmalloc,&again,8)||again!=alloc||
    !rd(alloc,&again,8)||again!=vt||!rd(vt+0x48,&again,8)||again!=fre||!code_page(fre))return 0;
 int ok=0;
__try { ((void(*)(const U*,FString*))(image+profile->fname))(&id,&f);
if(f.data && f.num>0 && f.num<=256 && f.cap>=f.num && f.cap<65536 && rd((U)f.data,buf,(U)f.num*2) && buf[f.num-1]==0){int i;for(i=0;i<f.num-1;i++)out[i]=(buf[i]>=32&&buf[i]<127)?(char)buf[i]:'?';out[i]=0;ok=1;}
if(f.data){if(f.cap<=0||f.cap>=65536||f.num<0||f.num>f.cap||q(image+profile->gmalloc)!=alloc||q(alloc)!=vt||q(vt+0x48)!=fre||!code_page(fre)){str("FName ownership uncertain; further name calls disabled\r\n");names_ok=0;return 0;}((void(*)(void*,void*))fre)((void*)alloc,f.data);}
} __except(1) {str("FName exception; further name calls disabled\r\n");names_ok=0;return 0;}return ok;}
/* Validated sparse maps, adapted from ESRLive 2.1 native.c. */
static unsigned char entries[65536], bitmap[512]; static D slots;
static D u32(const unsigned char*p){return (D)p[0]|((D)p[1]<<8)|((D)p[2]<<16)|((D)p[3]<<24);}
static int active(D i){return (bitmap[i/8]>>(i%8))&1;}
static int snapmap(U o,D off,D stride,D*count){
 /* Worker-owned scratch only. Double-read active payload/bitmap and header:
    an unchanged TMap header alone does not establish a stable snapshot.
    This is still not an atomic multi-manager snapshot. */
 static unsigned char verify[65536],verify_bitmap[512];
 static D seen_keys[8192];
 unsigned char h[80],h2[80];
 *count=0;slots=0;
 if((stride!=12&&stride!=16)||off>0x830-80||!rd(o+off,h,80))return 0;
 D n=u32(h+8),cap=u32(h+12),bits=u32(h+40),free=u32(h+52);U ptr=from(h),bp=from(h+32);
 if(n>cap||cap>4096||bits!=n||free>n||n>sizeof(entries)/stride)return 0;
 if(!n){if(!rd(o+off,h2,80))return 0;for(int i=0;i<80;i++)if(h[i]!=h2[i])return 0;return 1;}
 D bytes=(bits+31)/32*4;
 if(!ptr||!rd(ptr,entries,(U)n*stride))return 0;
 if(bp){if(!rd(bp,bitmap,bytes))return 0;}else{if(bytes>16)return 0;for(D i=0;i<bytes;i++)bitmap[i]=h[16+i];}
 if(!rd(o+off,h2,80))return 0;
 for(int i=0;i<80;i++)if(h[i]!=h2[i])return 0;
 if(!rd(ptr,verify,(U)n*stride))return 0;
 if(bp){if(!rd(bp,verify_bitmap,bytes))return 0;}else for(D i=0;i<bytes;i++)verify_bitmap[i]=h2[16+i];
 if(!rd(o+off,h2,80))return 0;
 for(int i=0;i<80;i++)if(h[i]!=h2[i])return 0;
 for(D i=0;i<bytes;i++)if(bitmap[i]!=verify_bitmap[i])return 0;
 D c=0,buckets=u32(h+72);if(!buckets||buckets>8192||(buckets&(buckets-1)))return 0;
 D hashcap=2;while(hashcap<n*2)hashcap*=2;
 for(D i=0;i<hashcap;i++)seen_keys[i]=0;
 for(D i=0;i<n;i++)if(active(i)){
  c++;unsigned char*e=entries+i*stride;
  for(D j=0;j<stride;j++)if(e[j]!=verify[i*stride+j])return 0;
  D key=u32(e),next=u32(e+stride-8),bucket=u32(e+stride-4);
  if(bucket>=buckets||(next!=0xffffffffu&&(next>=n||next==i||!active(next)))||bucket!=(key&(buckets-1)))return 0;
  D pos=(key*2654435761u)&(hashcap-1);
  while(seen_keys[pos]){if(u32(entries+(seen_keys[pos]-1)*stride)==key)return 0;pos=(pos+1)&(hashcap-1);}
  seen_keys[pos]=i+1;
 }
 if(c!=n-free)return 0;
 *count=c;slots=n;return 1;
}
static const D weights[]={5,10,15,20,25,27,30,35,40,50,55,60,65,70,75,80,85,90};
static const char* species[]={"Tushkan","Rat","Blinddog","Flesh","Boar","MoldyBlinddog","Snork","Bloodsucker","Poltergeist","PseudoDog","Bayun","Deer","Burer","Controller","Pseudogiant","Object68","Chimera","JadedChimera"};
static int sid(U base,D id,char*out){unsigned char e[32],txt[256];if(id>=262144)return 0;U p=q(base+profile->sid+(U)(id/1024)*8);if(!p||!rd(p+(U)(id%1024)*32,e,32))return 0;D n=u32(e+8);if(n<2||n>128||!rd(from(e),txt,n*2)||txt[n*2-2]||txt[n*2-1])return 0;for(D i=0;i<n-1;i++){unsigned char c=txt[i*2];if(txt[i*2+1]||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;out[i]=c;}out[n-1]=0;return 1;}
static void dec(U x){char b[24];int i=23;b[i]=0;do{b[--i]='0'+x%10;x/=10;}while(x);str(b+i);}
static void metric(const char*s,U x){str(s);dec(x);str("\r\n");}
#include "perf_runtime.inc"
static D ids[18], keys[4096], vals[4096], oldkeys[4096], oldvals[4096], oldn;static U oldobj;static D oldserial;static U oldtotal;static int have;
/* Production 2.1 default reward values; partial XP never exported as final. */
#include "mcm_policy.inc"
static int prefix(const char*s,const char*p);
#include "locale_table.inc"
#include "death_policy.inc"
static D settings_generation,committed_generation;
static D mutant_reward(D j){static const D ix[]={0,1,2,3,4,99,5,6,7,8,9,10,11,12,13,99,14,99};if(j==5)return 4;if(j==15||j==17)return 100;return rates[ix[j]];}
static D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
static int prefix(const char*s,const char*p){while(*p)if(*s++!=*p++)return 0;return 1;}
static int suffix(const char*s,const char*p){D n=0,m=0;while(s[n])n++;while(p[m])m++;return n>=m&&eq(s+n-m,p);}
#include "named_catalog.inc"
static D npc_reward(const char*s){if(prefix(s,"PhantomNPC_")||eq(s,"JadedChimeraPhantom")||eq(s,"PseudoDogCombatSummon")||eq(s,"PseudoDogRetreatSummon")||eq(s,"Bayun_Collar_Clone"))return 0;if(prefix(s,"GeneralZombie_")||prefix(s,"AB_Zombie_")||prefix(s,"Zombie"))return rates[23];if(eq(s,"Pseudogigant_Collar")||eq(s,"PseudoGiant_Collar"))return 50;if(suffix(s,"_BandFallback"))return rates[15];if(suffix(s,"_BandSoft"))return rates[16];if(suffix(s,"_BandStandard"))return rates[17];if(suffix(s,"_BandReinforced"))return rates[18];if(suffix(s,"_BandHeavy"))return rates[19];if(suffix(s,"_BandExtreme"))return rates[20];return named_sid(s)?rates[21]:rates[22];}
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding managers[3];
static const char* manager_names[]={"SaveLoadManager","TimeManager","WorldMapManager"};
static const D manager_sizes[]={0x260,0x138,0x2a8};
static int object_registry_header(const unsigned char *h,D idx){
 D max=u32(h+16),num=u32(h+20),mc=u32(h+24),nc=u32(h+28);
 return from(h)&&num&&num<=max&&max<=16000000&&nc&&nc<=mc&&mc<=1024&&
        (U)nc*65536>=num&&idx<num&&idx/65536<nc;
}
static int valid_binding(Binding b){
 /* A cached item can remain readable after registry storage is replaced.
    Re-resolve the current chunk and reject failed reads (including zero
    serial/index fields). Do not require nonzero serial without ABI evidence. */
 if(!profile||!b.obj||!b.cls||!b.item||!b.size)return 0;
 U arr=image+profile->gobj+0x10,ch=0,obj=0,cls=0,ch2=0;
 D serial=0,index=0,size=0,flags=0;unsigned char hdr[32],hdr2[32];
 if(!rd(arr,hdr,32)||!object_registry_header(hdr,b.index))return 0;
 U chunks=from(hdr),loc=chunks+8ULL*(b.index/65536);
 if(!rd(loc,&ch,8)||!ch||ch+24ULL*(b.index%65536)!=b.item)return 0;
 if(!rd(b.item,&obj,8)||obj!=b.obj||!rd(b.item+0x10,&serial,4)||serial!=b.serial||
    !rd(b.obj+0xc,&index,4)||index!=b.index||!rd(b.obj+0x10,&cls,8)||cls!=b.cls||
    !rd(b.cls+0x58,&size,4)||size!=b.size||!rd(b.obj+8,&flags,4)||(flags&0x30))return 0;
 return rd(arr,hdr2,32)&&object_registry_header(hdr2,b.index)&&from(hdr2)==chunks&&
        rd(loc,&ch2,8)&&ch2==ch&&rd(b.item,&obj,8)&&obj==b.obj&&
        rd(b.item+0x10,&serial,4)&&serial==b.serial&&
        rd(b.obj+0xc,&index,4)&&index==b.index&&rd(b.obj+0x10,&cls,8)&&cls==b.cls&&
        rd(b.cls+0x58,&size,4)&&size==b.size&&rd(b.obj+8,&flags,4)&&!(flags&0x30);
}
static U bound,boundcls,bounditem;static D boundserial,boundindex;static int auto_mode;static U lastxp,lastkills;static int xp_have,hold;static U pending_xp,pending_kills;static D pending_count,reject_count;static int exported; static U lastframe[9], pendingframe[9];
#include "settings_status.h"
static SettingsStatus settings_status;
static void settings_status_publish(int verified){
 if(settings_note(&settings_status,verified,GetTickCount64())){
  exported=0;str("SETTINGS_SOURCE ");str(settings_source_name(&settings_status));str("\r\n");
 }
}
static void settings_status_tick(U now){
 if(settings_expire(&settings_status,now)){exported=0;str("SETTINGS_SOURCE ");str(settings_source_name(&settings_status));str("\r\n");}
}
static int dispatch_degraded;
static U last_death_base,last_death_total;static unsigned char last_death_id[16];static int last_death_enabled,last_actual_rank=-1;static D last_export_lang;
/* Export is worker-owned. Never redirect the shared diagnostics handle to
   the temporary state file: a future independent worker must be able to
   export while a game-thread callback emits diagnostic messages. */
typedef struct {H file;int failed;} StateWriter;
static void state_str(StateWriter*w,const char*s){D n=0,written=0;while(s[n])n++;if(w->failed)return;if(!WriteFile(w->file,s,n,&written,0)||written!=n)w->failed=1;}
static void state_dec(StateWriter*w,U x){char b[24];int i=23;b[i]=0;do{b[--i]='0'+x%10;x/=10;}while(x);state_str(w,b+i);}
static void state_metric(StateWriter*w,const char*s,U x){state_str(w,s);state_dec(w,x);state_str(w,"\r\n");}
static void state_utf8(StateWriter*w,const W*s){char out[256];unsigned n=0;for(unsigned i=0;s[i]&&n+4<sizeof(out);i++){unsigned c=s[i];if(c>=0xd800&&c<=0xdbff&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff)c=0x10000+((c-0xd800)<<10)+(s[++i]-0xdc00);if(c<128)out[n++]=(char)c;else if(c<2048){out[n++]=(char)(0xc0|(c>>6));out[n++]=(char)(0x80|(c&63));}else if(c<65536){out[n++]=(char)(0xe0|(c>>12));out[n++]=(char)(0x80|((c>>6)&63));out[n++]=(char)(0x80|(c&63));}else{out[n++]=(char)(0xf0|(c>>18));out[n++]=(char)(0x80|((c>>12)&63));out[n++]=(char)(0x80|((c>>6)&63));out[n++]=(char)(0x80|(c&63));}}out[n]=0;state_str(w,out);}
static void export_state(const U*f,int ready){
 /* Invalidate the publication status before any write attempt. On failure
    the next unchanged complete frame must retry; last computed XP is separate. */
 exported=0;if(!statepath[0])return;H fh=CreateFileW(temppath,0x40000000,0,0,2,0x80,0);if(fh==(H)-1){str("STATE_EXPORT_REJECT open\r\n");return;}StateWriter writer={fh,0};
 state_str(&writer,"format_version=1\r\n");state_str(&writer,ready?"status=ready\r\n":"status=pending\r\n");state_str(&writer,dispatch_degraded?"game_callback_overrun=1\r\n":"game_callback_overrun=0\r\n");state_str(&writer,"settings_source=");state_str(&writer,settings_source_name(&settings_status));state_str(&writer,"\r\n");state_metric(&writer,"settings_generation=",settings_generation);state_str(&writer,"edition=");state_str(&writer,adapter_name());state_str(&writer,"\r\nversion=" ESR_RUNTIME_VERSION "\r\nbuild_stage=" ESR_BUILD_STAGE "\r\nlanguage=");state_str(&writer,locales[locale_index].code);state_str(&writer,"\r\n");state_metric(&writer,"death_penalty_per_death=",rates[39]);state_str(&writer,rates[39]?"death_penalty_enabled=true\r\n":"death_penalty_enabled=false\r\n");
 if(ready){D tier=1;while(tier<8&&f[0]>=thresholds[tier])tier++;state_metric(&writer,"experience=",f[0]);state_metric(&writer,"experience_before_death_penalty=",last_death_base);state_metric(&writer,"death_penalty_total=",last_death_total);state_str(&writer,"death_campaign_id=");if(last_death_enabled){char h[33];for(int i=0;i<16;i++){h[i*2]="0123456789ABCDEF"[last_death_id[i]>>4];h[i*2+1]="0123456789ABCDEF"[last_death_id[i]&15];}h[32]=0;state_str(&writer,h);}else state_str(&writer,"NONE");state_str(&writer,"\r\n");if(tier<8)state_metric(&writer,"next_rank_experience=",thresholds[tier]);else state_str(&writer,"next_rank_experience=MAX\r\n");state_metric(&writer,"experience_to_next_rank=",tier<8?thresholds[tier]-f[0]:0);state_str(&writer,"experience_display=");state_dec(&writer,f[0]);state_str(&writer," / ");if(tier<8)state_dec(&writer,thresholds[tier]);else state_str(&writer,"MAX");state_str(&writer,"\r\n");state_metric(&writer,"gamma_tier=",tier);state_str(&writer,"gamma_title_ru=");state_utf8(&writer,locales[1].tier[tier-1]);state_str(&writer,"\r\ngamma_title_en=");state_utf8(&writer,locales[0].tier[tier-1]);state_str(&writer,"\r\ngamma_title_localized=");state_utf8(&writer,locales[locale_index].tier[tier-1]);state_str(&writer,"\r\n");if(last_actual_rank<0)state_str(&writer,"game_rank=-1\r\n");else state_metric(&writer,"game_rank=",last_actual_rank);state_metric(&writer,"game_rank_target=",rank_for_xp(f[0]));state_metric(&writer,"kills_total=",f[1]);state_metric(&writer,"core_xp=",f[2]);state_metric(&writer,"main_quests=",f[3]);state_metric(&writer,"side_quests=",f[4]);state_metric(&writer,"hours=",f[5]);state_metric(&writer,"locations=",f[6]);state_metric(&writer,"hubs=",f[7]);state_metric(&writer,"regions=",f[8]);}
 int ok=!writer.failed;if(!CloseHandle(fh))ok=0;if(!ok||!MoveFileExW(temppath,statepath,9))str("STATE_EXPORT_REJECT\r\n");else{exported=ready?2:1;last_export_lang=locale_generation;}
}
static const char* xp_wait_reason;
static unsigned xp_source_failure;
static int source_failure_note(unsigned mask){
 if(xp_source_failure==mask)return 0;
 xp_source_failure=mask;metric("XP_SOURCE_FAILURE_MASK=",mask);return 1;
}
static void hold_xp(const char*why){if(!hold){str("XP_HOLD ");str(why);str("\r\n");metric("XP_HOLD_AT_MS=",GetTickCount64());}if(xp_wait_reason!=why){xp_wait_reason=why;str("XP_WAIT_REASON ");str(why);str("\r\n");metric("XP_WAIT_AT_MS=",GetTickCount64());}hold=1;pending_count=0;if(exported!=1)export_state(0,0);}
/* Pending publication must retry even when no player is present and
   the XP sampler is intentionally idle. Do not retry every worker poll. */
static void pending_export_retry(U *next,U now){
 if((xp_have&&!hold&&settings_generation==committed_generation)||exported==1||!statepath[0]){*next=0;return;}
 if(now<*next)return;
 *next=now+2000;export_state(0,0);
}
static int new_player_context(void);static int commit_player_context(void);static int load_player_ready(void);
#include "xp_gate.inc"
static int samebytes(const unsigned char*a,const unsigned char*b,D n){for(D i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
#include "time_layout_policy.h"
static int read_float(Binding b,D off,float*out){union{D u;float f;} x;if(!valid_binding(b)||!time_field_bounds(b.size,off)||!rd(b.obj+off,&x.u,4)||!time_float_valid(x.f)||!valid_binding(b))return 0;*out=x.f;return 1;}
static const D time_refs[2]={0x190,0xa8};
static TimeLayout time_live[2];
static Binding time_owner[2];
static unsigned time_attempts[2];
static int time_same(Binding a,Binding b){return a.obj&&a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.size==b.size&&valid_binding(a);}
static void time_reset(unsigned k){time_live[k]=(TimeLayout){0};time_owner[k]=(Binding){0};time_attempts[k]=0;}
/* Read-only metadata inspection. On native classes with no reflected field,
   retain the known reference, never infer an offset from float magnitude. */
static __attribute__((unused)) void time_layout_probe(void){
 if(!layout_profile||reject_count)return;
 if(layout_known_mode()&&(!xp_have||hold))return;
 for(unsigned k=0;k<2;k++){
  Binding b=managers[k];
  if(!valid_binding(b)){time_reset(k);continue;}
  if(!time_same(time_owner[k],b)){time_reset(k);time_owner[k]=b;}
  if(time_live[k].active||time_attempts[k]>=2)continue;
  float ref,val; if(!read_float(b,time_refs[k],&ref))continue;
  unsigned count=0,off=0,fields=0;int complete=1;
  U cls=b.cls;
  for(unsigned depth=0;cls&&depth<32;depth++){
   U prop=q(cls+0x50);unsigned i=0;
   for(;prop&&i<512;i++){
    U id;char nm[256];
    if(!rd(prop+0x20,&id,8)||!name(id,nm)){complete=0;break;}
    D o=d(prop+0x44),sz=d(prop+0x34),dim=d(prop+0x30);
    if(sz==4&&dim==1&&time_field_bounds(b.size,o)){
     fields++;
     if(o==time_refs[k]&&(k==0||eq(nm,"Realtime"))){
      str("TIME_FIELD_REFERENCE ");str(manager_names[k]);str(" ");str(nm);str("\r\n");
      count++;off=o;
     }
    }
    U next=q(prop+0x18);if(next==prop){complete=0;break;}prop=next;
   }
   if(prop&&i>=512)complete=0;
   U next=q(cls+0x40);if(next==cls){complete=0;break;}cls=next;
  }
  if(cls)complete=0;
  if(!time_same(b,managers[k])){time_reset(k);continue;}
  time_attempts[k]++;
  str("TIME_LAYOUT_MANAGER ");str(manager_names[k]);str("\r\n");
  metric("TIME_METADATA_FIELDS=",fields);metric("TIME_REFERENCE_FIELDS=",count);
  field("TIME_REFERENCE_OFFSET=",time_refs[k]);metric("TIME_REFERENCE_SECONDS=",(U)ref);
  int equal=complete&&count==1&&read_float(b,off,&val)&&time_float_valid(val);
  if(!layout_known_mode()&&k==0&&fields==0&&time_float_valid(ref)){
   /* Native manager class has no reflected field at the reference slot; in
      dynamic mode require two stable valid reads instead of trusting it once. */
   if(time_observe(&time_live[k],time_refs[k],1,time_refs[k],1))str("TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED\r\n");
   else{str("TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_PENDING\r\n");time_attempts[k]=0;}
  }else if(time_observe(&time_live[k],time_refs[k],count,off,equal)){
   str("TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED\r\n");
  }else if(!time_live[k].confirmations){
   str(layout_known_mode()?"TIME_LAYOUT_REFERENCE_FALLBACK\r\n":"TIME_LAYOUT_DYNAMIC_UNVERIFIED\r\n");time_attempts[k]=2;
  }
 }
}
static int read_total_hours(U*out){
 Binding a=managers[0],b=managers[1];float x,y,z;
 if(!time_same(time_owner[0],a)&&time_owner[0].obj)time_reset(0);
 if(!time_same(time_owner[1],b)&&time_owner[1].obj)time_reset(1);
 D ao=time_offset_ex(&time_live[0],time_refs[0],layout_known_mode(),time_same(time_owner[0],a),!layout_known_mode());
 D bo=time_offset_ex(&time_live[1],time_refs[1],layout_known_mode(),time_same(time_owner[1],b),!layout_known_mode());
 if(!ao||!bo||!read_float(a,ao,&x)||!read_float(b,bo,&y)||!read_float(a,ao,&z)||x!=z||!time_same(a,managers[0])||!time_same(b,managers[1])){
  time_reset(0);time_reset(1);return 0;
 }
 *out=(U)(((double)x+(double)y)/3600.0);return 1;
}
static unsigned char quest_records[128*1024],quest_bits[128];
/* Main quest whitelist from production 2.1; all other completed quests use side reward, as in 2.1. */
static const char* mainquests[]={"DLC01_MQ00_Journal","DLC01_MQ02_C01_Journal","DLC01_MQ02_Journal","DLC01_MQ03_C01_Journal","DLC01_MQ03_Journal","DLC01_MQ04_Journal","DLC01_MQ05_Journal","DLC01_MQ06_Journal","DLC01_MQ07_Journal","DLC01_MQ08_Journal","DLC01_MQ09_Journal","DLC01_MQ10_B01_Journal","DLC01_MQ10_B02_Journal","DLC01_MQ11_B01_Journal","DLC01_MQ11_B02_Journal","DLC01_MQ11_B03_Journal","DLC01_MQ12_Journal","TQC_01","TQC_02","TQC_03","TQC_04","TQC_05","DKTQ_2","E01_MQ01","E02_MQ01","E02_MQ02","E02_MQ03_C01","E02_MQ03","E03_MQ01","E03_MQ02","E03_MQ03","E03_MQ04","E03_MQ05","E03_MQ06","E04_MQ01","E04_MQ02","E05_MQ01","E05_MQ02","E05_MQ03","E05_MQ04","E05_MQ05","E06_MQ01_C01","E06_MQ01_C02","E06_MQ01","E06_MQ02_C02","E06_MQ02_C03","E06_MQ02","E06_MQ03","E06_MQ04","E07_MQ01_C02","E07_MQ01","E07_MQ02","E07_MQ03","E07_MQ04","E07_MQ05","E07_MQ06","E08_MQ01","E08_MQ03","E08_MQ04","E08_MQ05","E09_MQ01","E10_MQ01","E10_MQ02","E11_MQ01","E11_MQ02","E11_MQ03","E11_MQ04","E11_MQ05","E12_MQ01","E14_MQ01","E14_MQ02_C02","E14_MQ02","E15_MQ01","E15_MQ02","E15_MQ03","E16_MQ01","E16_MQ02","E16_MQ03","EmissionQuest","TQQ_01","TQQ_02","TQQ_03","TQQ_04","TQQ_05","FastQuest_01","TQF_01","TQF_02","TQF_03","TQF_04","TQF_05","GTEQ","GTQ","MQ01","OCTE","dfsfdsf","QuestToolCombatTest","QuestToolCombatTest_2","QuestToolCombatTest_3","SQ18_AppleMen","SQ18_1","Test","Test_MQ01","Test_MQ02","YMTSQ","TST","UI_QTC_Test_1","VSTQ"};
static int mainquest(const char*s){for(D i=0;i<sizeof(mainquests)/sizeof(mainquests[0]);i++)if(eq(s,mainquests[i]))return 1;return 0;}
static int quests_at(U*out,D off,int candidate){static unsigned char verify_records[128*1024],verify_bits[128];unsigned char h[80],h2[80],b[7];U slot=image+profile->quest;const U ins[]={profile->quest_ins,profile->quest_ins+0x5c,profile->quest_ins+0xb8,profile->quest_ins+0x114};for(D i=0;i<4;i++){U at=image+ins[i];if(!rd(at,b,7)||b[0]!=0x48||b[1]!=0x8b||b[2]!=0x0d||at+7+(int)u32(b+3)!=slot)return 0;}U root=q(slot);if(!root||d(q(root+16)+0x58)!=0x680||off>0x680-80||!rd(root+off,h,80))return 0;D n=u32(h+16),cap=u32(h+20),bits=u32(h+48),free=u32(h+60);U ptr=from(h),bp=from(h+40);if(n>1024||n>cap||cap>4096||bits!=n||free>n||(candidate&&(!n||free==n)))return 0;if(n){D bytes=(bits+31)/32*4;if(!rd(ptr,quest_records,n*128))return 0;if(bp){if(!rd(bp,quest_bits,bytes))return 0;}else{if(bytes>16)return 0;for(D i=0;i<bytes;i++)quest_bits[i]=h[24+i];}}if(!rd(root+off,h2,80)||q(slot)!=root||!samebytes(h,h2,80))return 0;D active_count=0;out[0]=out[1]=0;for(D i=0;i<n;i++)if(quest_bits[i/8]&(1u<<(i%8))){active_count++;unsigned char*e=quest_records+i*128;if(e[16]==2){char nm[128];if(!sid(image,u32(e),nm))return 0;out[mainquest(nm)?0:1]++;}}/* Compare precisely the fields contributing to XP, not transient quest data. */
 if(n){
  D bytes=(bits+31)/32*4;
  if(!rd(ptr,verify_records,(U)n*128))return 0;
  if(bp){if(!rd(bp,verify_bits,bytes))return 0;}else for(D i=0;i<bytes;i++)verify_bits[i]=h2[24+i];
  if(!samebytes(quest_bits,verify_bits,bytes))return 0;
  for(D i=0;i<n;i++)if(quest_bits[i/8]&(1u<<(i%8))){
   unsigned char *a=quest_records+i*128,*v=verify_records+i*128;
   if(u32(a)!=u32(v)||a[16]!=v[16])return 0;
  }
 }
 if(!rd(root+off,h2,80)||q(slot)!=root||d(q(root+16)+0x58)!=0x680||!samebytes(h,h2,80))return 0;
 return active_count==n-free&&(!candidate||(out[0]+out[1]>0));}
/* Map candidate counters: production type/state layout; approximate name filter, diagnostic only. */
static unsigned char maprows[4096*64];static D mapkeys[4096];static unsigned char mapstates[4096];
static const char* region_names[]={"CNPP","cement_factory","chemical_plant","cooling_towers","cordon","duga","garbage","generators","iron_forest","jupiter","lesser_zone","malachite","orbita","prypiat","red_forest","rostok","sircaa","swamp","wild_island","yanov","yantar","zaton"};
static int region_name(const char*s){for(D i=0;i<sizeof(region_names)/sizeof(region_names[0]);i++)if(eq(s,region_names[i]))return 1;return 0;}
static int map_probe_at(U*out,D off){typedef struct {U vt;D id;unsigned char state,type;} MapEvidence;static MapEvidence observed[4096];static unsigned char verify_rows[4096*64];Binding m=managers[2];unsigned char h[16],h2[16],data[152];if(!valid_binding(m)||m.size<16||off>m.size-16||!rd(m.obj+off,h,16))return 0;D n=u32(h+8),cap=u32(h+12);if(!n||n>4096||cap<n||cap>8192||!rd(from(h),maprows,(U)n*64)||!rd(m.obj+off,h2,16)||!samebytes(h,h2,16))return 0;U vt=from(maprows);if(!executable(vt))return 0;D matched=0,used=0;out[0]=out[1]=out[2]=0;for(D i=0;i<n;i++){unsigned char*r=maprows+i*64;if(from(r)!=vt)continue;matched++;U ptr=from(r+8);if(!ptr)continue;if(!rd(ptr,data,152))return 0;observed[i]=(MapEvidence){from(data+0x68),u32(data+0x90),data[0x80],data[0x81]};if(from(data+0x68)!=vt||data[0x80]>8)continue;D id=u32(data+0x90),type=data[0x81];if(id>=262144||!id)continue;char nm[128];if(!sid(image,id,nm))continue;int kind=0;if(type==26&&region_name(nm))kind=3;else if((type==13||type==25)&& (prefix(nm,"sid_locations_loc_")||prefix(nm,"sid_locations_DLC01_loc_")||prefix(nm,"sid_locations_hub_")||prefix(nm,"sid_locations_DLC01_hub_")||eq(nm,"hub_enerhetyk")||eq(nm,"hub_zalesie")||eq(nm,"LocationMarker")))kind=type==13?2:1;if(!kind)continue;D key=(id<<8)|type,j=0;for(;j<used;j++)if(mapkeys[j]==key)break;if(j<used){if(mapstates[j]!=data[0x80])return 0;continue;}mapkeys[used]=key;mapstates[used++]=data[0x80];if(data[0x80]==3)out[kind-1]++;}/* A stable TArray header does not prove stable pointed-to map markers. */
 for(D i=0;i<n;i++){
  unsigned char*r=maprows+i*64;if(from(r)!=vt)continue;U ptr=from(r+8);if(!ptr)continue;
  unsigned char verify[44];
  if(!rd(ptr+0x68,verify,sizeof(verify)))return 0;
  MapEvidence e=observed[i];
  if(from(verify)!=e.vt||u32(verify+0x28)!=e.id||verify[0x18]!=e.state||verify[0x19]!=e.type)return 0;
 }
 if(!rd(from(h),verify_rows,(U)n*64)||!rd(m.obj+off,h2,16)||!samebytes(h,h2,16)||!valid_binding(m))return 0;
 for(D i=0;i<n;i++)if(!samebytes(maprows+i*64,verify_rows+i*64,16))return 0;
 return matched*10>=n*9&&used>=100&&out[2]<=23;}
#include "external_layout_policy.h"
static ExternalLayout external_live;
static U external_quest_owner,external_map_owner;static D external_map_serial;
static int external_done;static unsigned external_retry;
static void external_reset_binding(void){
 external_reset(&external_live);external_done=0;external_retry=0;
 external_quest_owner=external_map_owner=0;external_map_serial=0;
}
static int external_same_owner(U root,Binding m){
 return root&&root==external_quest_owner&&m.obj==external_map_owner&&m.serial==external_map_serial&&valid_binding(m);
}
static int extras(U*e){
 U root=q(image+profile->quest);Binding m=managers[2];
 int same=external_same_owner(root,m);
 if(!same&&external_quest_owner)external_reset_binding();
 D qo=external_offset_ex(&external_live,0,same,layout_known_mode(),!layout_known_mode()),mo=external_offset_ex(&external_live,1,same,layout_known_mode(),!layout_known_mode());
 int qok=qo&&quests_at(e,qo,0),tok=read_total_hours(e+2);
 int mok=mo&&map_probe_at(e+3,mo);
 if(q(image+profile->quest)!=root)qok=0;
 if(!valid_binding(m)||m.obj!=managers[2].obj||m.serial!=managers[2].serial)mok=0;
 if((!qok||!mok)&&external_live.active){external_reset_binding();str("EXTERNAL_LAYOUT_INVALIDATED\r\n");}
 return qok|(tok<<1)|(mok<<2);
}

static __attribute__((unused)) void external_layout_probe(void){
 U root=q(image+profile->quest);Binding m=managers[2];
 if(!layout_profile||!root||!valid_binding(m)||reject_count)return;
 int known=layout_known_mode();
 if(known&&(!xp_have||hold))return;
 if(root!=external_quest_owner||m.obj!=external_map_owner||m.serial!=external_map_serial){
  external_quest_owner=root;external_map_owner=m.obj;external_map_serial=m.serial;external_done=0;external_retry=0;external_reset(&external_live);
 }
 if(external_done)return;
 if(external_retry){external_retry--;return;}external_retry=9;
 U qr[2]={0},mr[3]={0};
 int ref_ready=0;
 if(known){
  if(!quests_at(qr,0x398,1)||!map_probe_at(mr,0x180))return;
  ref_ready=1;
 }
 unsigned qc=0,mc=0;D qo=0,mo=0;U qv[2]={0},mv[3]={0};
 for(D off=0x28;off+80<=0x680;off+=8){
  unsigned char h[80];if(!rd(root+off,h,80))continue;
  D n=u32(h+16),cap=u32(h+20),free=u32(h+60);
  if(!n||n>1024||n>cap||cap>4096||u32(h+48)!=n||free>=n||!from(h))continue;
  U v[2];if(!quests_at(v,off,1))continue;
  qc++;qo=off;qv[0]=v[0];qv[1]=v[1];field("EXTERNAL_QUEST_CANDIDATE=",off);
  metric("EXTERNAL_QUEST_MAIN=",v[0]);metric("EXTERNAL_QUEST_SIDE=",v[1]);
 }
 for(D off=0x28;off+16<=m.size;off+=8){
  unsigned char h[16];if(!rd(m.obj+off,h,16))continue;
  D n=u32(h+8),cap=u32(h+12);
  if(n<100||n>4096||cap<n||cap>8192||!from(h))continue;
  U first=q(from(h));if(!executable(first))continue;
  U v[3];if(!map_probe_at(v,off))continue;
  mc++;mo=off;mv[0]=v[0];mv[1]=v[1];mv[2]=v[2];field("EXTERNAL_MAP_CANDIDATE=",off);
  metric("EXTERNAL_MAP_LOCATIONS=",v[0]);metric("EXTERNAL_MAP_HUBS=",v[1]);metric("EXTERNAL_MAP_REGIONS=",v[2]);
 }
 if(q(image+profile->quest)!=root||!valid_binding(m))return;
 int empty_quest_ref=0;
 /* A fresh campaign can have active but zero completed quests, so the quest
    map is valid yet no completed-quest candidate exists. Accept the exact
    reference offset only when its map is structurally valid with zero
    completed counts, the address vector is known, and the map side is a
    unique candidate; otherwise remain fail-closed. */
 if(!known&&qc==0&&mc==1&&ed_known_layout(&dynamic_profile)!=0){
  U qv0[2]={0};
  if(quests_at(qv0,0x398,0)&&qv0[0]==0&&qv0[1]==0){
   qc=1;qo=0x398;qv[0]=qv[1]=0;empty_quest_ref=1;
  }
 }
 metric("EXTERNAL_QUEST_CANDIDATES=",qc);metric("EXTERNAL_MAP_CANDIDATES=",mc);
 if(empty_quest_ref)str("EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED\r\n");
 int equal=ref_ready&&qv[0]==qr[0]&&qv[1]==qr[1]&&mv[0]==mr[0]&&mv[1]==mr[1]&&mv[2]==mr[2];
 if(external_observe_ex(&external_live,qc,qo,mc,mo,equal,known)){
  external_done=1;str("EXTERNAL_LAYOUT_DYNAMIC_ACTIVE\r\n");
  field("EXTERNAL_QUEST_OFFSET=",external_live.quest);field("EXTERNAL_MAP_OFFSET=",external_live.map);
 }else if(known&&external_live.confirmations){str("EXTERNAL_LAYOUT_REFERENCE_MATCH\r\n");external_retry=0;}
 else str("EXTERNAL_LAYOUT_UNVERIFIED\r\n");
}

static int sid_anchors(D f,D b,D s){char a[128];return sid(image,f,a)&&eq(a,"Flesh")&&sid(image,b,a)&&eq(a,"Boar")&&sid(image,s,a)&&eq(a,"Bloodsucker");}
static int validate_sid_anchors(void){
 /* Full species/weight relation corroborated by archived live 0.9.11 map
    at 0x280. Resolve current IDs, never authorize a wrong map using an
    unrelated fixed numeric GOG anchor triple. */
 static int last_bad=-2;
 for(D i=0;i<18;i++){
  char actual[128]={0};
  int read_ok=sid(image,ids[i],actual);
  if(!read_ok||!eq(actual,species[i])){
   if(last_bad!=(int)i){
    str("SID_ANCHORS_REJECT\r\n");metric("SID_REJECT_INDEX=",i);metric("SID_REJECT_ID=",ids[i]);
    str("SID_EXPECTED ");str(species[i]);str("\r\n");
    str("SID_ACTUAL ");str(read_ok?actual:"UNREADABLE");str("\r\n");
   }
   last_bad=(int)i;return 0;
  }
 }
 if(last_bad!=-1){str("SID_ANCHORS_DYNAMIC_OK\r\n");str("SID_ALL_18_VERIFIED\r\n");last_bad=-1;}
 return 1;
}
#include "blueprint_policy.h"
#include "table_activation.h"
#include "partial_layout_policy.h"
static ESRTableLayout table_live;
static unsigned table_mode;
static U table_owner;static D table_serial;
static void table_reset(void){table_mode=0;table_owner=0;table_serial=0;}
static void table_select(U o,D serial);
static U bp_owner;
static D bp_serial,bp_live=0x5d8,bp_pending,bp_catalog;
static unsigned bp_confirm,bp_retry;
static int bp_active;
static void bp_reset(U o,D serial){
 bp_owner=o;bp_serial=serial;bp_live=0x5d8;bp_pending=bp_catalog=0;
 bp_confirm=bp_retry=0;bp_active=0;
}
static unsigned bp_a[4096],bp_b[4096];
static int bp_read_map(U o,D off,unsigned *out,D *n,int allow_empty){
 char nm[128];D count;
 if(!snapmap(o,off,12,&count)||count>4096)return 0;
 if(!count){*n=0;return allow_empty;}
 D k=0;
 for(D i=0;i<slots;i++)if(active(i)){
  D id=u32(entries+i*12);
  if(!sid(image,id,nm)||!prefix(nm,"Blueprint_"))return 0;
  out[k++]=id;
 }
 *n=k;return k==count;
}
static int bp_read(U o,D off,unsigned *out,D *n){return bp_read_map(o,off,out,n,0);}
/* A fresh/early save can legitimately have an empty acquired set; validate the
   reference catalog and empty/subset relation before confirming the reference pair. */
static int bp_reference_pair(U o){
 D na=0,nb=0;
 if(!bp_read_map(o,0x5d8,bp_a,&na,1))return 0;
 if(!bp_read_map(o,0x140,bp_b,&nb,0)||!nb)return 0;
 return na==0||bp_subset(bp_a,na,bp_b,nb);
}
/* A new/rebased frame must survive a second read of every XP source.
   This detects observable cross-source changes; not an engine-wide atomic
   transaction. Unchanged committed XP needs no extra frame-wide pass. */
static int frame_recheck(U o,const U*g,D n,D artifacts,D anomalies,D blueprints,const U*external){
 D count,seen=0,j=0;
 if(!snapmap(o,table_live.weight,16,&count)||count!=18)return 0;
 for(D i=0;i<slots;i++)if(active(i)){
  unsigned char*e=entries+i*16;D k=0;while(k<18&&weights[k]!=u32(e+4))k++;
  if(k==18||(seen&(1u<<k))||ids[k]!=u32(e))return 0;seen|=1u<<k;
 }
 if(seen!=0x3ffff||!validate_sid_anchors())return 0;
 if(!snapmap(o,table_live.species,12,&count)||count!=18)return 0;
 seen=0;for(D i=0;i<slots;i++)if(active(i)){
  D id=u32(entries+i*12),k=0;while(k<18&&ids[k]!=id)k++;
  if(k==18||(seen&(1u<<k)))return 0;seen|=1u<<k;
 }
 if(seen!=0x3ffff||!snapmap(o,table_live.general,16,&count))return 0;
 seen=0;for(D i=0;i<slots;i++)if(active(i)){
  D id=u32(entries+i*16),v=u32(entries+i*16+4);
  if(id>=14||(seen&(1u<<id))||g[id]!=v)return 0;seen|=1u<<id;
 }
 for(D i=0;i<14;i++)if(!(seen&(1u<<i))&&g[i])return 0;
 if(!snapmap(o,table_live.kills,16,&count)||count!=n)return 0;
 for(D i=0;i<slots;i++)if(active(i)){
  if(j>=n||keys[j]!=u32(entries+i*16)||vals[j]!=u32(entries+i*16+4))return 0;j++;
 }
 if(j!=n||!snapmap(o,table_live.artifacts,12,&count)||count!=artifacts||
    !snapmap(o,table_live.anomalies,12,&count)||count!=anomalies||
    !snapmap(o,table_live.blueprints,12,&count)||count!=blueprints)return 0;
 U e[6]={0};if(extras(e)!=7)return 0;
 for(D i=0;i<6;i++)if(e[i]!=external[i])return 0;
 return load_player_ready()&&o==bound&&valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})&&
        valid_binding(managers[0])&&valid_binding(managers[1])&&valid_binding(managers[2]);
}
static void progression(U o,U*g,U*counts,D n){char a[128];if(!validate_sid_anchors()){if(source_failure_note(0x80))str("XP_PENDING SID anchors\r\n");hold_xp("SID anchors");return;}U kxp=0,unresolved=0;for(D j=0;j<18;j++)kxp+=counts[j]*mutant_reward(j);for(D i=0;i<n;i++){D j=0;while(j<18&&ids[j]!=keys[i])j++;if(j<18)continue;if(!sid(image,keys[i],a)){unresolved+=vals[i];continue;}kxp+=(U)npc_reward(a)*vals[i];}D artifacts=0,anomalies=0,blueprints=0;unsigned failed=unresolved?1u:0u;
 if(!snapmap(o,table_live.artifacts,12,&artifacts))failed|=2u;
 if(!snapmap(o,table_live.anomalies,12,&anomalies))failed|=4u;
 if(!snapmap(o,table_live.blueprints,12,&blueprints))failed|=8u;
 if(failed){
  if(source_failure_note(failed)){
   str("XP_PENDING invalid source\r\n");metric("XP_UNRESOLVED_KILL_COUNT=",unresolved);
   field("XP_ARTIFACT_SOURCE_OFFSET=",table_live.artifacts);field("XP_ANOMALY_SOURCE_OFFSET=",table_live.anomalies);field("XP_BLUEPRINT_SOURCE_OFFSET=",table_live.blueprints);
   if(unresolved){unsigned logged=0;for(D i=0;i<n&&logged<8;i++){D j=0;while(j<18&&ids[j]!=keys[i])j++;if(j==18&&!sid(image,keys[i],a)){metric("XP_UNRESOLVED_KILL_ID=",keys[i]);logged++;}}}
  }
  hold_xp("invalid source");return;
 }U xp=kxp+g[10]*rates[24]+g[8]*rates[25]+g[9]*rates[26]+g[12]*rates[36]+g[11]*rates[27]+(g[3]/2500)*rates[37]+(U)artifacts*rates[30]+(U)anomalies*rates[31]+(U)blueprints*rates[35];U f[9]={0};f[1]=g[1];f[2]=xp;int mask=extras(f+3);if(mask!=7){static int last_mask=-1;if(last_mask!=mask){metric("XP_SOURCE_MASK=",mask);last_mask=mask;}source_failure_note((unsigned)(7^mask)<<4);hold_xp("missing source");return;}f[0]=xp+f[3]*rates[28]+f[4]*rates[29]+f[5]*rates[38]+f[6]*rates[33]+f[7]*rates[34]+f[8]*rates[32];
if(!load_player_ready()||o!=bound||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){hold_xp("waiting for live player context");return;}
death_base=f[0];if(!death_adjust(f[0],rates[39],&f[0])){hold_xp("death reader pending");return;}
if(!load_player_ready()||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})||!valid_binding(managers[0])||!valid_binding(managers[1])||!valid_binding(managers[2])){hold_xp("source context changed");return;}
if(xp_have&&f[1]==0&&lastframe[1]>0&&!new_player_context()){hold_xp("empty analytics");return;}int decrease=0,same=1,changed=!xp_have||settings_generation!=committed_generation||last_death_total!=death_total||last_death_base!=death_base||last_death_enabled!=(rates[39]!=0)||(rates[39]&&!samebytes(last_death_id,death_binding.sample.id,16));for(int i=0;i<9;i++){if(xp_have&&f[i]<lastframe[i])decrease=1;if(f[i]!=pendingframe[i])same=0;if(f[i]!=lastframe[i])changed=1;}if((changed||hold||!xp_have)&&!frame_recheck(o,g,n,artifacts,anomalies,blueprints,f+3)){source_failure_note(0x400);hold_xp("frame changed between sources");return;}source_failure_note(0);
 /* A changed selected campaign is a discontinuity even when its XP
    increases or remains equal. It is not proof of a new live pawn. */
 if(xp_have&&!hold&&last_death_enabled&&rates[39]&&!samebytes(last_death_id,death_binding.sample.id,16))
  hold_xp("selected death campaign changed");
 if(decrease&&!hold)hold_xp("source rollback");/* Equal XP totals do not establish equal confirmation provenance:
   a settings update, selected campaign change or clamped penalty can
   leave all nine exported numeric fields unchanged. */
static D pending_generation;
static U pending_death_base,pending_death_total;
static int pending_death_enabled;
static unsigned char pending_death_id[16];
if(pending_count&&(!same||pending_generation!=settings_generation||
   pending_death_enabled!=(rates[39]!=0)||pending_death_base!=death_base||
   pending_death_total!=death_total||(rates[39]&&!samebytes(pending_death_id,death_binding.sample.id,16))))pending_count=0;
pending_generation=settings_generation;pending_death_enabled=rates[39]!=0;
pending_death_base=death_base;pending_death_total=death_total;
for(int i=0;i<16;i++)pending_death_id[i]=death_binding.sample.id[i];
for(int i=0;i<9;i++)pendingframe[i]=f[i];int was_pending=!xp_have||hold;if(!confirm_xp(f[0],g[1])){if(pending_count){metric("XP_STABLE_SAMPLE=",pending_count);metric("XP_SAMPLE_AT_MS=",GetTickCount64());}return;}if(!commit_player_context()){hold_xp("player context lost before XP commit");return;}if(was_pending){str("XP_STABLE_COMMIT\r\n");metric("XP_COMMIT_AT_MS=",GetTickCount64());xp_wait_reason=0;}
last_death_base=death_base;last_death_total=death_total;last_death_enabled=rates[39]!=0;for(int j=0;j<16;j++)last_death_id[j]=death_binding.sample.id[j];for(int i=1;i<8;i++)thresholds[i]=rates[39+i];
D tier=1;while(tier<8&&f[0]>=thresholds[tier])tier++;if(changed||exported!=2){str("XP_COMBINED\r\n");metric("death_penalty_total=",death_total);metric("kill_xp=",kxp);metric("core_xp=",xp);metric("total_xp_candidate=",f[0]);metric("preview_tier=",tier);if(tier<8)metric("next_threshold=",thresholds[tier]);metric("main_quests=",f[3]);metric("side_quests=",f[4]);metric("hours=",f[5]);metric("locations=",f[6]);metric("hubs=",f[7]);metric("regions=",f[8]);if(xp_have&&f[0]<lastxp)str("XP_REBASE_CONFIRMED\r\n");export_state(f,1);}for(int i=0;i<9;i++)lastframe[i]=f[i];lastxp=f[0];lastkills=g[1];xp_have=1;committed_generation=settings_generation;}
#include "analytics_layout_policy.h"
#include "analytics_probe_schedule.h"
/* Discover four core maps independently of the fixed reader. Require two
   matching discoveries before activation; known builds can use fallback. */
static U analytics_layout_obj;
static D analytics_layout_serial;
static int analytics_layout_done;
static U analytics_extra_obj;
static D analytics_extra_serial;
static unsigned analytics_extra_retry;
static int analytics_extra_done;
static AnalyticsOffsets analytics_live,analytics_pending;
static unsigned analytics_confirmations,analytics_misses;
static U analytics_retry;
static int analytics_layout_mode; /* 0 pending, 1 dynamic, 2 reference */
static void analytics_layout_probe(U o,D serial){
 if(analytics_layout_obj!=o||analytics_layout_serial!=serial){analytics_layout_done=0;analytics_confirmations=0;analytics_retry=0;analytics_misses=0;analytics_layout_mode=0;analytics_layout_obj=o;analytics_layout_serial=serial;}
 if(analytics_layout_done)return;
 /* Known reference ABI: coincidentally equal totals cannot authorize relocation. */
 if(layout_known_mode()){analytics_live=analytics_reference();analytics_layout_mode=2;analytics_layout_done=1;str("ANALYTICS_KNOWN_REFERENCE_PINNED\r\n");return;}
 U now=GetTickCount64();if(now<analytics_retry)return;
 analytics_retry=now+2000;
 /* During initial load, avoid repeatedly scanning all fields when the
    known reference kill table is still empty. Unknown layouts never use it. */
 D ready_count=0;int populated=0;
 if(layout_known_mode()&&analytics_layout_mode==2)populated=snapmap(o,analytics_live.kills,16,&ready_count)&&ready_count>0;
 if(!analytics_probe_ready(layout_known_mode(),analytics_layout_mode,populated))return;
 D localids[18]={0},wc=0,wo=0,sc=0,so=0;
 D go[264],ko[264],gc[264],kc[264];U gt[264],kt[264];unsigned gn=0,kn=0;
 char a[128];
 str("ANALYTICS_LAYOUT_BEGIN\r\n");
 for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,16,&count)||count!=18)continue;
  D tmp[18]={0};unsigned seen=0;int ok=1;
  for(D i=0;i<slots;i++)if(active(i)){
   unsigned char*e=entries+i*16;int j=analytics_weight_index(u32(e+4));D id=u32(e);
   if(j<0||!analytics_unique(&seen,(unsigned)j,18)||!sid(image,id,a)){ok=0;break;}tmp[j]=id;
  }
  for(unsigned i=0;i<18;i++)for(unsigned j=0;j<i;j++)if(tmp[i]==tmp[j])ok=0;
  if(ok&&seen==0x3ffff){wc++;wo=off;for(unsigned i=0;i<18;i++)localids[i]=tmp[i];field("ANALYTICS_WEIGHT_CANDIDATE=",off);}
 }
 if(wc==1)for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,12,&count)||count!=18)continue;
  unsigned seen=0;int ok=1;
  for(D i=0;i<slots;i++)if(active(i)){
   D id=u32(entries+i*12);unsigned j=0;while(j<18&&localids[j]!=id)j++;
   if(!analytics_unique(&seen,j,18)){ok=0;break;}
  }
  if(ok&&seen==0x3ffff){sc++;so=off;field("ANALYTICS_SPECIES_CANDIDATE=",off);}
 }
 for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,16,&count))continue;
  unsigned seen=0;int general=count<=14,kill=1;U sum=0,total=0;
  for(D i=0;i<slots;i++)if(active(i)){
   unsigned char*e=entries+i*16;D id=u32(e),v=u32(e+4);
   if(v>0x7fffffff){general=kill=0;break;}
   if(general&&!analytics_unique(&seen,id,14))general=0;
   if(id==1)total=v;
   if(kill&&(!v||!sid(image,id,a)))kill=0;
   sum+=v;
  }
  if(general&&(seen&2)&&gn<264){go[gn]=off;gt[gn]=total;gc[gn++]=count;}
  if(kill&&off!=wo&&kn<264){ko[kn]=off;kt[kn]=sum;kc[kn++]=count;}
 }
 unsigned pairs=0,reference_pairs=0;D gp=0,kp=0;
 for(unsigned i=0;i<gn;i++)for(unsigned j=0;j<kn;j++)if(go[i]!=ko[j]&&analytics_pair(gt[i],kt[j],gc[i],kc[j])){
  AnalyticsOffsets pair={wo,so,go[i],ko[j]};
  if(wc!=1||sc!=1||!analytics_offsets_ok(pair,0x830))continue;
  int reference=analytics_offsets_equal(pair,analytics_reference());
  if(reference)reference_pairs++;
  pairs++;gp=go[i];kp=ko[j];
  /* Zero-kill empty-map candidates can be numerous; log only populated or
     validated reference pairs to avoid flooding the game log. */
  if(kc[j]||reference){str("ANALYTICS_KILL_PAIR general=");hex(gp);str(" kills=");hex(kp);str(" total=");dec(gt[i]);str("\r\n");}
 }
 metric("ANALYTICS_WEIGHT_COUNT=",wc);metric("ANALYTICS_SPECIES_COUNT=",sc);metric("ANALYTICS_KILL_PAIR_COUNT=",pairs);
 AnalyticsOffsets candidate={wo,so,gp,kp},chosen=candidate;
 int anchors=wc==1&&sc==1&&sid_anchors(localids[3],localids[4],localids[7]);
 int choice=analytics_choose_pair(pairs,reference_pairs,anchors,candidate,analytics_reference(),&chosen);
 int empty_reference=0;
 /* A brand-new save can also have an empty general map. Accept the exact
    reference pair only when both reference maps are valid zero-count shapes
    and weight/species candidates already match reference; everything else
    stays fail-closed. */
 if(!choice&&wc==1&&sc==1&&anchors&&wo==0x280&&so==0x190){
  D gcount=0,kcount=0;
  if(snapmap(o,0x2f0,16,&gcount)&&!gcount&&snapmap(o,0x340,16,&kcount)&&!kcount){
   empty_reference=1;choice=2;chosen=analytics_reference();
  }
 }
 int unique=choice!=0;
 if(choice==2){candidate=chosen;str(empty_reference?"ANALYTICS_LAYOUT_EMPTY_REFERENCE_VALIDATED\r\n":"ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED\r\n");}
 analytics_retry=now+analytics_retry_ms(&analytics_misses,unique);
 if(unique){
  str(analytics_offsets_equal(candidate,analytics_reference())?"ANALYTICS_LAYOUT_REFERENCE_MATCH\r\n":"ANALYTICS_LAYOUT_REFERENCE_DIFFERENT\r\n");
  if(analytics_confirmations&&analytics_offsets_equal(candidate,analytics_pending))analytics_confirmations++;
  else{analytics_pending=candidate;analytics_confirmations=1;}
  if(analytics_confirmations>=2){
   /* Stage a validated candidate; production selects all tables atomically. */
   if(analytics_offsets_ok(candidate,0x830)){
    analytics_live=candidate;analytics_layout_mode=1;analytics_layout_done=1;
    str("ANALYTICS_DYNAMIC_ACTIVE\r\n");
   }else{analytics_layout_mode=0;str("ANALYTICS_LAYOUT_MOVED_UNVERIFIED\r\n");}
  }
 }else{
  analytics_confirmations=0;str("ANALYTICS_LAYOUT_AMBIGUOUS\r\n");
  if(layout_known_mode()&&anchors&&reference_pairs==1)str("ANALYTICS_REFERENCE_CORROBORATED_AMBIGUITY\r\n");
  metric("ANALYTICS_RETRY_DELAY_MS=",analytics_retry-now);
 }
 if(!analytics_layout_mode&&layout_known_mode()){
  analytics_live=analytics_reference();analytics_layout_mode=2;
  str("ANALYTICS_REFERENCE_FALLBACK\r\n");
 }
 str("ANALYTICS_LAYOUT_END\r\n");
}


/* Read-only diagnostics after committed XP, not during startup. Known
   production sets must all be readable; zero counts are allowed. A sample
   of keys and SID resolution is evidence, not semantic identification. */
static __attribute__((unused)) void analytics_extra_probe(U o,D serial){
 if(analytics_extra_obj!=o||analytics_extra_serial!=serial){
  analytics_extra_obj=o;analytics_extra_serial=serial;analytics_extra_done=0;analytics_extra_retry=0;
 }
 if(analytics_extra_done||!analytics_extra_ready(analytics_layout_mode,xp_have,hold,reject_count))return;
 if(analytics_extra_retry){analytics_extra_retry--;return;}
 analytics_extra_retry=4;
 const D ref[]={0x4e0,0x530,0x588,0x5d8};D counts[4];
 for(unsigned j=0;j<4;j++)if(!snapmap(o,ref[j],12,&counts[j]))return;
 str("ANALYTICS_EXTRA_BEGIN\r\n");
 for(unsigned j=0;j<4;j++){
  str("ANALYTICS_EXTRA_REFERENCE offset=");hex(ref[j]);str(" count=");dec(counts[j]);str("\r\n");
 }
 str("ANALYTICS_EXTRA_END\r\n");analytics_extra_done=1;
}


/* Run on worker after XP calculation; shared map scratch is no longer live.
   At most 264 aligned offsets; cache two candidate sets only. */
static __attribute__((unused)) void blueprint_probe(U o,D serial){
 if(bp_owner!=o||bp_serial!=serial)bp_reset(o,serial);
 if(bp_active||analytics_layout_mode!=1||reject_count)return;
 if(bp_retry){bp_retry--;return;}bp_retry=4;
 D offsets[264],sizes[264];unsigned nc=0;
 for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(bp_read(o,off,bp_a,&count)&&nc<264){offsets[nc]=off;sizes[nc++]=count;}
 }
 D acquired=0,catalog=0;unsigned pairs=0;int ref_pair=0;
 for(unsigned i=0;i<nc;i++)for(unsigned j=0;j<nc;j++){
  if(sizes[i]>=sizes[j])continue;
  D n,m;if(!bp_read(o,offsets[i],bp_a,&n)||!bp_read(o,offsets[j],bp_b,&m))continue;
  if(n!=sizes[i]||m!=sizes[j]||!bp_subset(bp_a,n,bp_b,m))continue;
  if(offsets[i]==0x5d8&&offsets[j]==0x140)ref_pair=1;
  acquired=offsets[i];catalog=offsets[j];pairs++;
  str("BLUEPRINT_PAIR acquired=");hex(acquired);str(" catalog=");hex(catalog);str(" found=");dec(n);str(" total=");dec(m);str("\r\n");
 }
 metric("BLUEPRINT_PAIR_COUNT=",pairs);
 if(pairs==0){
  if(bp_reference_pair(o)){acquired=0x5d8;catalog=0x140;str("BLUEPRINT_LAYOUT_REFERENCE_VALIDATED\r\n");}
  else{bp_confirm=0;return;}
 }else if(pairs!=1){
  if(pairs>1&&ref_pair){acquired=0x5d8;catalog=0x140;str("BLUEPRINT_LAYOUT_REFERENCE_DISAMBIGUATED\r\n");}
  else{bp_confirm=0;return;}
 }
 if(!bp_offset_valid(acquired,0x830)){bp_confirm=0;return;}
 if(bp_pending==acquired&&bp_catalog==catalog)bp_confirm++;
 else{bp_pending=acquired;bp_catalog=catalog;bp_confirm=1;}
 if(bp_confirm>=2){
  /* Candidate only until the entire table layout is confirmed. */
  if(!bp_offset_valid(catalog,0x830)){str("BLUEPRINT_CATALOG_REJECT\r\n");return;}
  bp_live=acquired;bp_active=1;str("BLUEPRINT_DYNAMIC_ACTIVE\r\n");
 }
}
/* Distinguish the two opaque sets only as candidates, not by their size.
   Log their intersection and stable raw keys to support offline comparison. */
#include "opaque_chain_policy.h"
static OpaqueRef opaque_refs[128];static unsigned opaque_ref_count,opaque_ref_overflow,opaque_scan_complete;
static U opaque_owner;static D opaque_serial;static unsigned opaque_done,opaque_confirm,opaque_retry,opaque_pending_a,opaque_pending_b;
static int opaque_keys_map(U o,D off,unsigned*out,D*n,int allow_empty){
 if(!snapmap(o,off,12,n)||*n>4096)return 0;
 if(!*n)return allow_empty;
 char nm[128];unsigned k=0;
 for(D i=0;i<slots;i++)if(active(i)){
  D id=u32(entries+i*12);if(!id||sid(image,id,nm))return 0;
  out[k++]=id;
 }
 return k==*n;
}
static int opaque_keys(U o,D off,unsigned*out,D*n){return opaque_keys_map(o,off,out,n,0);}
static int opaque_rare_map(U o,D off,int allow_empty){
 D n;if(!snapmap(o,off,12,&n)||n>4096)return 0;
 if(!n)return allow_empty;
 char nm[128];
 for(D i=0;i<slots;i++)if(active(i)){
  if(!sid(image,u32(entries+i*12),nm)||!prefix(nm,"AArtifact"))return 0;
 }
 return 1;
}
static int opaque_rare(U o,D off){return opaque_rare_map(o,off,0);}
/* Early saves may have empty artifact/anomaly/rare maps; reference offsets are
   accepted only with one static reference each and valid empty-or-shaped live maps. */
static int opaque_reference_pair(U o,D*out_na,D*out_nb){
 if(bp_live!=0x5d8)return 0;
 unsigned ra=0,rb=0;
 for(unsigned i=0;i<opaque_ref_count;i++){if(opaque_refs[i].off==0x4e0)ra++;if(opaque_refs[i].off==0x588)rb++;}
 if(ra!=1||rb!=1)return 0;
 D na=0,nb=0;
 if(!opaque_keys_map(o,0x4e0,bp_a,&na,1))return 0;
 if(!opaque_rare_map(o,0x530,1))return 0;
 if(!opaque_keys_map(o,0x588,bp_b,&nb,1))return 0;
 if(na&&nb)for(D k=0;k<na;k++)for(D l=0;l<nb;l++)if(bp_a[k]==bp_b[l])return 0;
 *out_na=na;*out_nb=nb;return 1;
}
static __attribute__((unused)) void opaque_set_probe(U o,D serial){
 if(opaque_owner!=o||opaque_serial!=serial){opaque_owner=o;opaque_serial=serial;opaque_done=opaque_confirm=opaque_retry=0;}
 if(opaque_done||!bp_active||!opaque_scan_complete||opaque_ref_overflow||analytics_layout_mode!=1||reject_count)return;
 if(opaque_retry){opaque_retry--;return;}opaque_retry=4;
 unsigned pairs=0,a=0,b=0;D na=0,nb=0,ref_na=0,ref_nb=0;int ref_pair=0;
 for(unsigned i=0;i<opaque_ref_count;i++)for(unsigned j=0;j<opaque_ref_count;j++){
  unsigned x=opaque_refs[i].off,y=opaque_refs[j].off;
  if(x>0x830-80||!opaque_chain(opaque_refs,opaque_ref_count,x,x+80,y,bp_live))continue;
  if(!opaque_rare(o,x+80))continue;
  D n,m;if(!opaque_keys(o,x,bp_a,&n)||!opaque_keys(o,y,bp_b,&m))continue;
  unsigned overlap=0;
  for(D k=0;k<n;k++)for(D l=0;l<m;l++)if(bp_a[k]==bp_b[l])overlap++;
  if(overlap)continue;
  pairs++;a=x;b=y;na=n;nb=m;
  if(x==0x4e0&&y==0x588){ref_pair=1;ref_na=n;ref_nb=m;}
 }
 metric("OPAQUE_CHAIN_PAIRS=",pairs);
 if(pairs!=1){
  if(pairs>1&&ref_pair){a=0x4e0;b=0x588;na=ref_na;nb=ref_nb;str("OPAQUE_CHAIN_REFERENCE_DISAMBIGUATED\r\n");}
  else if(pairs==0&&opaque_reference_pair(o,&na,&nb)){a=0x4e0;b=0x588;str("OPAQUE_CHAIN_LAYOUT_REFERENCE_VALIDATED\r\n");}
  else{opaque_confirm=0;return;}
 }
 str("OPAQUE_CHAIN_CANDIDATE artifact=");hex(a);str(" anomaly=");hex(b);str(" blueprint=");hex(bp_live);str("\r\n");
 metric("OPAQUE_ARTIFACT_COUNT=",na);metric("OPAQUE_ANOMALY_COUNT=",nb);
 if(opaque_pending_a==a&&opaque_pending_b==b)opaque_confirm++;
 else{opaque_pending_a=a;opaque_pending_b=b;opaque_confirm=1;}
 if(opaque_confirm>=2){
  if(layout_known_mode()){
   if(a!=0x4e0||b!=0x588){str("OPAQUE_CHAIN_MOVED_UNVERIFIED\r\n");opaque_confirm=0;return;}
   str("OPAQUE_CHAIN_REFERENCE_CONFIRMED\r\n");
  }else str("OPAQUE_CHAIN_DYNAMIC_ACTIVE\r\n");
  opaque_done=1;
 }
}

static void table_select(U o,D serial){
 if(table_owner!=o||table_serial!=serial){table_reset();table_owner=o;table_serial=serial;}
 ESRTableLayout candidate={analytics_live.weight,analytics_live.species,analytics_live.general,analytics_live.kills,opaque_pending_a,opaque_pending_a+80,opaque_pending_b,bp_live,bp_catalog};
 int confirmed=analytics_layout_mode==1&&analytics_layout_obj==o&&analytics_layout_serial==serial&&bp_active&&opaque_done&&opaque_owner==o&&opaque_serial==serial&&bp_owner==o&&bp_serial==serial;
 unsigned mode=esr_tables_mode_ex(layout_known_mode(),!layout_known_mode(),confirmed,candidate,0x830);
 mode=esr_partial_mode(mode,confirmed,analytics_layout_mode==1&&!analytics_offsets_equal(analytics_live,analytics_reference()),(bp_active&&(bp_live!=0x5d8||bp_catalog!=0x140))||(opaque_confirm&&(opaque_pending_a!=0x4e0||opaque_pending_b!=0x588)),esr_tables_valid(candidate,0x830));
 if(mode==2)candidate=(ESRTableLayout){0x280,0x190,0x2f0,0x340,0x4e0,0x530,0x588,0x5d8,0x140};
 if(mode!=table_mode){
  str(mode==1?"TABLE_LAYOUT_DYNAMIC_ACTIVE\r\n":mode==2?"TABLE_LAYOUT_REFERENCE_FALLBACK\r\n":"TABLE_LAYOUT_PENDING other manager ABI unverified\r\n");
  if(mode==1){field("TABLE_ARTIFACT_OFFSET=",candidate.artifacts);field("TABLE_ANOMALY_OFFSET=",candidate.anomalies);field("TABLE_BLUEPRINT_OFFSET=",candidate.blueprints);}
 }
 table_mode=mode;table_live=candidate;
}
static void stats(U o,D serial){D count,n,seen=0;if(bp_owner!=o||bp_serial!=serial)bp_reset(o,serial);if(!layout_profile&&(reject_count==3||(reject_count>=3&&analytics_layout_mode==1))){analytics_layout_done=0;analytics_layout_mode=0;analytics_confirmations=0;analytics_retry=0;analytics_misses=0;}analytics_layout_probe(o,serial);table_select(o,serial);if(!table_mode){source_failure_note(0x200);hold_xp("table layout or external ABI pending");return;}U g[14]={0},counts[18]={0},sum=0,mut=0;if(!auto_mode)str("STATS_BEGIN\r\n");if(!snapmap(o,table_live.weight,16,&count)||count!=18)goto reject;for(D i=0;i<slots;i++)if(active(i)){unsigned char*e=entries+i*16;D w=u32(e+4),j=0;while(j<18&&weights[j]!=w)j++;if(j==18||(seen&(1u<<j)))goto reject;seen|=1u<<j;ids[j]=u32(e);}if(seen!=0x3ffff)goto reject;for(D i=0;i<18;i++)for(D j=0;j<i;j++)if(ids[i]==ids[j])goto reject;
if(!snapmap(o,table_live.species,12,&count)||count!=18)goto reject;seen=0;for(D i=0;i<slots;i++)if(active(i)){D id=u32(entries+i*12);for(D j=0;j<18;j++)if(ids[j]==id)seen|=1u<<j;}if(seen!=0x3ffff)goto reject;
if(!snapmap(o,table_live.general,16,&count))goto reject;seen=0;for(D i=0;i<slots;i++)if(active(i)){D id=u32(entries+i*16),v=u32(entries+i*16+4);if(id>=14||v>0x7fffffff||(seen&(1u<<id)))goto reject;seen|=1u<<id;g[id]=v;}
if(!snapmap(o,table_live.kills,16,&count))goto reject;n=0;for(D i=0;i<slots;i++)if(active(i)){D id=u32(entries+i*16),v=u32(entries+i*16+4);if(v>0x7fffffff)goto reject;for(D j=0;j<n;j++)if(keys[j]==id)goto reject;keys[n]=id;vals[n++]=v;sum+=v;for(D j=0;j<18;j++)if(id==ids[j]){counts[j]+=v;mut+=v;break;}}if(sum!=g[1])goto reject;
reject_count=0;progression(o,g,counts,n);if(auto_mode)return;metric("kills_total=",sum);metric("kills_known_mutants=",mut);metric("kills_other_unclassified=",sum-mut);for(D j=0;j<18;j++){str(species[j]);str("=");dec(counts[j]);str("\r\n");}for(D j=0;j<14;j++){str("general[");dec(j);str("]=");dec(g[j]);str("\r\n");}
for(D i=0;i<n;i++){str("KILL_ID id=");dec(keys[i]);str(" count=");dec(vals[i]);char s[128];if(sid(image,keys[i],s)){str(" sid_candidate=");str(s);}str("\r\n");}
if(have&&oldobj==o&&oldserial==serial&&sum>=oldtotal){int ok=1;U inc=0;for(D j=0;j<oldn;j++){D i=0;while(i<n&&keys[i]!=oldkeys[j])i++;if(i==n||vals[i]<oldvals[j]){ok=0;break;}}if(ok){for(D i=0;i<n;i++){D j=0;while(j<oldn&&oldkeys[j]!=keys[i])j++;inc+=vals[i]-(j<oldn?oldvals[j]:0);}if(inc==sum-oldtotal){metric("kill_delta=",inc);for(D i=0;i<n;i++){D j=0;while(j<oldn&&oldkeys[j]!=keys[i])j++;D old=j<oldn?oldvals[j]:0;if(vals[i]>old){str("KILL_DELTA id=");dec(keys[i]);str(" delta=");dec(vals[i]-old);char s[128];if(sid(image,keys[i],s)){str(" sid_candidate=");str(s);}str("\r\n");}}}else str("DELTA_REJECT inconsistent\r\n");}else str("DELTA_REBASE rollback/rekey\r\n");}else str("DELTA_BASELINE\r\n");oldobj=o;oldserial=serial;oldtotal=sum;oldn=n;for(D i=0;i<n;i++){oldkeys[i]=keys[i];oldvals[i]=vals[i];}have=1;
{const D offs[]={0x4e0,0x530,0x588,0x5d8};const char* labels[]={"artifact_found_set=","artifact_arch_set=","set_588=","set_5d8="};for(int i=0;i<4;i++){if(snapmap(o,offs[i],12,&count))metric(labels[i],count);else {str(labels[i]);str("INVALID\r\n");}}}str("STATS_OK\r\n");return;
reject: source_failure_note(0x100);if(!reject_count++)str("STATS_REJECT map validation or total mismatch\r\n");if(reject_count==3){bp_reset(o,serial);opaque_done=opaque_confirm=opaque_retry=0;table_reset();}have=0;hold_xp("invalid snapshot");}

static unsigned char prev[0x830], current[0x830]; static U prev_obj,prev_class; static D prev_serial;
static void snapshot(U o,U cls,D serial){if(!rd(o,current,sizeof(current))){str("snapshot failed\r\n");return;}if(prev_obj==o&&prev_class==cls&&prev_serial==serial){D changes=0;for(D i=0x28;i<0x830;i+=4){D a=0,b=0;for(int j=3;j>=0;j--){a=(a<<8)|prev[i+j];b=(b<<8)|current[i+j];}if(a!=b){changes++;if(diagnostic_verbose&&changes<=150){str("changed offset=");hex(i);str(" before=");hex(a);str(" after=");hex(b);str("\r\n");}}}field("changed_words=",changes);}else str("ANALYTICS_SNAPSHOT_BASELINE\r\n");for(D i=0;i<0x830;i++)prev[i]=current[i];prev_obj=o;prev_class=cls;prev_serial=serial;}
static int scan_incomplete;
/* Manager discovery publishes only a completed pass. Budget both item count
   and elapsed wall time; one already-started engine name call cannot be
   preempted. Retain valid previous bindings on incomplete observation. */
typedef struct {
 int active;
 U chunks,started,seen_chunks[1024];
 D cursor,limit,valid,candidates,identified,matches[3];
 Binding found[3],analytics;
} ManagerScan;
static ManagerScan manager_scan;
#define MANAGER_SCAN_ITEMS 4096u
#define MANAGER_SCAN_US 15000u
/* Class metadata is static per class object. Cache it so a registry scan pays
   one class validation/name call instead of one per object. */
#define MANAGER_CLASS_SETS 4096u
#define MANAGER_CLASS_WAYS 4u
typedef struct {U cls,cdo,size;U name_id; signed char kind; unsigned char matched;} ManagerClass;
static ManagerClass manager_classes[MANAGER_CLASS_SETS][MANAGER_CLASS_WAYS];
static unsigned manager_class_clock;
static const char *manager_class_error;
static __attribute__((unused)) void manager_class_cache_clear(void){
 for(unsigned s=0;s<MANAGER_CLASS_SETS;s++)for(unsigned w=0;w<MANAGER_CLASS_WAYS;w++)manager_classes[s][w]=(ManagerClass){0};
 manager_class_clock=0;manager_class_error=0;
}
static ManagerClass *manager_class_get(U cls){
 unsigned set=(unsigned)(((cls>>4)^(cls>>17))&(MANAGER_CLASS_SETS-1));
 ManagerClass *base=manager_classes[set];
 for(unsigned w=0;w<MANAGER_CLASS_WAYS;w++)if(base[w].cls==cls)return &base[w];
 U first=0,cdo=0,size=0,id=0;
 if(!rd(cls,&first,8)||!first||!rd(cls+0x58,&size,4)||!rd(cls+0x110,&cdo,8)){manager_class_error="object metadata changed";return 0;}
 int kind=-1;for(int k=0;k<3;k++)if(size==manager_sizes[k])kind=k;
 if(size==0x830)kind=3;
 unsigned char matched=0;
 if(kind>=0){
  char cn[256];
  if(!rd(cls+0x18,&id,8)||!name(id,cn)){manager_class_error="candidate name unresolved";return 0;}
  matched=(unsigned char)eq(cn,kind==3?"AnalyticsManager":manager_names[kind]);
 }
 ManagerClass *slot=0;
 for(unsigned w=0;w<MANAGER_CLASS_WAYS;w++)if(!base[w].cls){slot=&base[w];break;}
 if(!slot)slot=&base[(manager_class_clock++)&(MANAGER_CLASS_WAYS-1)];
 *slot=(ManagerClass){cls,cdo,size,id,(signed char)kind,matched};
 return slot;
}
static int manager_scan_reject(const char *why){
 manager_scan.active=0;scan_incomplete=1;str("MANAGER_SCAN_INCOMPLETE ");str(why);str("\r\n");return 0;
}
static int manager_header_valid(const unsigned char *h){
 D max=u32(h+16),num=u32(h+20),mc=u32(h+24),nc=u32(h+28);
 return from(h)&&num&&num<=max&&max<=16000000&&nc&&nc<=mc&&mc<=1024&&(U)nc*65536>=num;
}
static int scan(U base){
 U arr=base+profile->gobj+0x10;unsigned char hdr[32];
 if(!rd(arr,hdr,32))return manager_scan_reject("array read");
 U chunks=from(hdr);D max=u32(hdr+16),num=u32(hdr+20),mc=u32(hdr+24),nc=u32(hdr+28);
 if(!manager_header_valid(hdr)){
  hold_xp("invalid object array");return manager_scan_reject("array layout");
 }
 ManagerScan *s=&manager_scan;
 U now=GetTickCount64();
 if(!s->active){
  *s=(ManagerScan){0};s->active=1;s->chunks=chunks;s->limit=num;s->started=now;
  field("chunks=",chunks);field("num=",num);field("max=",max);field("numChunks=",nc);field("maxChunks=",mc);
 }
 if(s->chunks!=chunks||num<s->limit||now-s->started>60000||!names_ok)return manager_scan_reject("registry changed or pass expired");
 s->limit=num;
 U started=perf_clock();D budget=MANAGER_SCAN_ITEMS;
 while(s->cursor<s->limit&&budget){
  D ci=s->cursor/65536,off=s->cursor%65536,n=s->limit-s->cursor;
  if(n>64)n=64;if(n>budget)n=budget;if(n>65536-off)n=65536-off;
  U chunk=q(chunks+8ULL*ci);
  if(!chunk||(s->seen_chunks[ci]&&s->seen_chunks[ci]!=chunk)||!rd(chunk+24ULL*off,items,24ULL*n))return manager_scan_reject("chunk read or replacement");
  s->seen_chunks[ci]=chunk;
  for(D j=0;j<n;j++){
   U o=from(items+24*j);if(!o)continue;
   unsigned char ob[16];U cls=0;D flags=0,idx=0;
   /* flags+index+class in one guarded read; per-class fields are cached. */
   if(!rd(o+8,ob,16))return manager_scan_reject("object metadata changed");
   flags=u32(ob);idx=u32(ob+4);cls=from(ob+8);
   if(idx!=s->cursor+j||!cls)return manager_scan_reject("object metadata changed");
   s->valid++;
   manager_class_error=0;
   ManagerClass *mc=manager_class_get(cls);
   if(!mc)return manager_scan_reject(manager_class_error?manager_class_error:"object metadata changed");
   if((flags&0x30)||mc->cdo==o||mc->kind<0)continue;
   if(mc->kind==3)s->candidates++;
   if(!mc->matched)continue;
   U item=chunk+24ULL*(off+j);D serial=0;
   if(!rd(item+0x10,&serial,4))return manager_scan_reject("candidate serial unavailable");
   Binding b={o,cls,item,serial,idx,mc->size};
   if(!valid_binding(b))return manager_scan_reject("candidate binding changed");
   if(mc->kind==3){s->analytics=b;s->identified++;}else{s->found[mc->kind]=b;s->matches[mc->kind]++;}
  }
  s->cursor+=n;budget-=n;
  if(started&&perf_elapsed(started,perf_clock())>=MANAGER_SCAN_US)break;
 }
 if(!rd(arr,hdr,32)||!manager_header_valid(hdr)||from(hdr)!=chunks||u32(hdr+20)<s->limit)return manager_scan_reject("registry changed during slice");
 if(s->cursor<s->limit||u32(hdr+20)>s->limit)return 0;
 D last=(s->limit-1)/65536;
 for(D ci=0;ci<=last;ci++)if(!s->seen_chunks[ci]||q(chunks+8ULL*ci)!=s->seen_chunks[ci])return manager_scan_reject("registry chunk replaced before commit");
 if(!rd(arr,hdr,32)||!manager_header_valid(hdr)||from(hdr)!=chunks||u32(hdr+20)!=s->limit)return manager_scan_reject("registry changed before commit");
 for(int k=0;k<3;k++)if(s->matches[k]==1&&!valid_binding(s->found[k]))return manager_scan_reject("manager invalid before commit");
 if(s->identified==1&&!valid_binding(s->analytics))return manager_scan_reject("analytics invalid before commit");
 field("validObjects=",s->valid);field("size830Candidates=",s->candidates);field("identified_live=",s->identified);for(int k=0;k<3;k++){str("MANAGER ");str(manager_names[k]);metric(" matches=",s->matches[k]);}
 s->active=0;scan_incomplete=0;int changed=0;
 for(int k=0;k<3;k++){
  Binding b=s->matches[k]==1?s->found[k]:(Binding){0};
  if(managers[k].obj!=b.obj||managers[k].item!=b.item||managers[k].serial!=b.serial)changed=1;
  managers[k]=b;
 }
 Binding a=s->analytics;
 if(s->identified==1){
  if(bound!=a.obj||bounditem!=a.item||boundserial!=a.serial)changed=1;
  bound=a.obj;boundcls=a.cls;bounditem=a.item;boundserial=a.serial;boundindex=a.index;
  if(changed){hold_xp("new binding");reject_count=0;snapshot(a.obj,a.cls,a.serial);}
 }else {bound=0;hold_xp("no unique manager");str("No unique live AnalyticsManager; no snapshot\r\n");}
 str("DONE\r\n");return changed;
}
#include "reflection.inc"
#include "engine_discovery.inc"
#include "recalc_schedule.h"
#include "rebind_schedule.h"
#include "load_schedule.h"
#include "recovery_schedule.h"
/* Startup status describes the worker lifecycle, not whether XP is ready.
   STARTING = accepted but still validating; READY = initial discovery complete.
   FAILED is terminal for this process: never re-enter a partially initialized
   core or retry an unsupported engine ABI on Lua hot reload. */
/* Invalidate the prior session's exported snapshot before discovery may
   reject an otherwise valid executable. Preserve the existing pending format. */
static void state_path_init(void){D pn=GetEnvironmentVariableW(L"LOCALAPPDATA",statepath,900);if(pn&&pn<900){const W tail[]=L"\\Stalker2\\Saved\\ExpSystemRanks_State.txt";for(D i=0;i<sizeof(tail)/sizeof(W);i++)statepath[pn+i]=tail[i];D j=0;while(statepath[j]){temppath[j]=statepath[j];j++;}const W tmp[]=L".tmp";for(D i=0;i<sizeof(tmp)/sizeof(W);i++)temppath[j+i]=tmp[i];export_state(0,0);}else statepath[0]=0;}
static int worker_initialize(U *base_out,D *pe_out){worker_log_thread=GetCurrentThreadId();self=GetCurrentProcess();logf=CreateFileW(path,0x40000000,1,0,2,0x80,0);str("ESR Native Core " ESR_RUNTIME_VERSION " " ESR_BUILD_STAGE "\r\n");str("ESR_ADAPTER=");str(adapter_name());str("\r\n");str("ESR_LOG_FILE=ExpSystemRanks.log\r\n");perf_init();U base=(U)GetModuleHandleW(0);image=base;field("base=",base);D pe=d(base+0x3c);if(pe<0x40||pe>0x100000||d(base+pe)!=0x4550){str("REJECT executable image\r\n");goto failed;}state_path_init();const GameProfile *fingerprint=select_profile(d(base+pe+0x50),d(base+pe+8),d(base+pe+88));if(!ed_resolve(base,pe,&dynamic_profile)){str("DISCOVERY_REJECT unresolved addresses\r\n");goto failed;}const GameProfile *known_layout=ed_known_layout(&dynamic_profile);int force_dynamic=ed_force_dynamic();int known_platform=profile_platform(known_layout);layout_profile=force_dynamic?0:known_layout;if(!force_dynamic&&fingerprint!=layout_profile)str("PE_FINGERPRINT_DIAGNOSTIC_MISMATCH\r\n");profile=&dynamic_profile;int layout_ok=0;for(unsigned attempt=0;attempt<1200;attempt++){layout_ok=ed_array_layout();if(layout_ok!=0)break;if(attempt==0)str("LAYOUT_WAIT object array initialization\r\n");Sleep(100);}if(layout_ok!=1){str("LAYOUT_REJECT object array\r\n");goto failed;}str("LAYOUT_OBJECT_ARRAY_OK\r\n");int abi_ok=ed_abi_preflight();str(abi_ok?"LAYOUT_ABI_PREFLIGHT_OK\r\n":"LAYOUT_ABI_PREFLIGHT_UNVERIFIED\r\n");int dynamic_layout=0;if(!layout_activation(layout_profile!=0)){if(layout_dynamic_activation(ed_dynamic_allowed(),abi_ok)){layout_profile=&dynamic_profile;dynamic_layout=1;}else{str("DISCOVERY_OK; UNKNOWN_LAYOUT read-only; active ESR disabled\r\n");goto failed;}}if(dynamic_layout)str(force_dynamic?"DISCOVERY_OK; DYNAMIC_LAYOUT forced experiment; reference ABI validated at runtime\r\n":"DISCOVERY_OK; UNKNOWN_LAYOUT experimental activation; reference ABI validated at runtime\r\n");else str("DISCOVERY_OK all addresses resolved; reference verified\r\n");int platform=profile_platform(layout_profile);if(dynamic_layout){if(!platform)platform=known_platform;str("PROFILE DYNAMIC layout (experimental)\r\n");}else{if(!platform){str("PROFILE_REJECT unknown layout\r\n");goto failed;}str(profile_log_label(layout_profile));}esr_death_set_platform(platform);field("FName_ToString candidate=",base+profile->fname);field("ProcessEvent candidate=",base+profile->process);str("Ready; automatic discovery; F7 reflection, rank sync and PDA\r\n");*base_out=base;*pe_out=pe;return 1;
 failed:if(logf!=(H)-1)CloseHandle(logf);return 0;
}
enum {CORE_COLD=0,CORE_STARTING=1,CORE_READY=2,CORE_FAILED=3};
static volatile long core_started;
__declspec(dllexport) int ESR_Status(void){return (int)__atomic_load_n(&core_started,__ATOMIC_ACQUIRE);}
static void core_mark_ready(void){__atomic_store_n(&core_started,CORE_READY,__ATOMIC_RELEASE);}
/* A failed context observation cannot be ignored merely because a
   preceding selection succeeded or the next observation recovers. */
static void worker_context_unavailable(void){
 if(last_actual_rank!=-1){last_actual_rank=-1;exported=0;}
 settings_status_publish(0);
 death_binding=(DeathBinding){0};
 if((xp_have&&!hold)||pending_count)hold_xp("worker observed unavailable context");
}
/* Only raw, validated sources under frozen bindings/rates. No discovery,
   FName, engine calls, MCM reads, rank writes or PDA mutations here.
   A completed callback is still owned by the dispatcher until reaped. */
static void worker_overrun_sample(LoadSchedule *load,U *pending_export_next,U now){
 if(hook_installed!=DISPATCH_IN_FLIGHT||
    ticket_state(__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE))!=TICKET_RUNNING||
    now<dispatch_deadline)return;
 if(!dispatch_degraded){
  dispatch_degraded=1;last_actual_rank=-1;exported=0;load->next=0;settings_status_publish(0);
  str("XP_CALLBACK_OVERRUN_READ_ONLY\r\n");
 }
 /* Same worker-owned publication retry as the idle path. A running
    callback cannot suppress pending publication until it returns. */
 pending_export_retry(pending_export_next,now);
 int context=load_player_ready();
 unsigned interval=load_interval(load,now,!xp_have||hold,context&&bound!=0,pending_count!=0,0);
 if(!load_due(load,now,interval)){
  /* Context continuity is independent of the raw sampling cadence. An
     observed interruption must invalidate even an unfinished confirmation. */
  if(!context&&(!hold||pending_count)){
   death_binding=(DeathBinding){0};hold_xp("callback overrun: context lost");
  }
  return;
 }
 if(!context||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
  death_binding=(DeathBinding){0};
  hold_xp("callback overrun: source or context unavailable");return;
 }
 U started=perf_clock();death_poll_worker();perf_finish(PERF_DEATH,started);
 if(!load_player_ready()){death_binding=(DeathBinding){0};hold_xp("callback overrun: context lost");return;}
 /* The death reader can outlive the analytics binding. Match the idle
    worker: validate the binding again before entering raw stats reads. */
 if(!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
  death_binding=(DeathBinding){0};hold_xp("callback overrun: source lost during death read");return;
 }
 auto_mode=1;started=perf_clock();stats(bound,boundserial);perf_finish(PERF_STATS,started);auto_mode=0;
}
static D worker_body(void*p){(void)p;U base=0;D pe=0;if(!worker_initialize(&base,&pe))return 0;core_mark_ready();D ui_ticks=0;RecoverySchedule manager_recovery={0},metadata_recovery={0},rank_recovery={0};
 LoadSchedule load={0};RecalcSchedule recalc={0};U metadata_auto_next=0,pending_export_next=0;
 int previous_fast=-1,manual_pending=0,f7_down=0,manual_audit=0,previous_context=0;unsigned metadata_reject_streak=0;
 if(layout_profile&&!layout_known_mode())opaque_code_probe(base,pe);
 for(;;){
  int down=(GetAsyncKeyState(0x76)&0x8000)!=0;
  if(down&&!f7_down)manual_pending=1;
  f7_down=down;
  game_log_drain();
  if(hook_installed==DISPATCH_IN_FLIGHT)dispatch_poll();
  if(!dispatch_worker_idle(hook_installed)){worker_overrun_sample(&load,&pending_export_next,GetTickCount64());Sleep(100);continue;}
  U now=GetTickCount64();settings_status_tick(now);
  if(sync_cooldown)sync_cooldown--;
  if(ui_attempted>0)ui_attempted--;
  if(layout_cooldown)layout_cooldown--;
  load_context_poll();
  int context=load_player_ready();if(!context)worker_context_unavailable();
  pending_export_retry(&pending_export_next,now);
  int force_dispatch=0;
  int game_jobs=dispatch_can_install(hook_installed);
  unsigned metadata_cause=(!context?1u:0u);
  if(game_jobs){
   if(engine_matches!=1||!valid_binding(rank_engine))metadata_cause|=2u;
   if(!ui_creation_ready()||ui_manager_matches!=1||!valid_binding(ui_manager))metadata_cause|=4u;
   if(metadata_page_requested&&!ui_active_view_conflict)metadata_cause|=64u;
   if(context&&(mcm_matches!=1||!valid_binding(mcm_manager)))metadata_cause|=8u;
   if(context&&mcm_matches==1&&valid_binding(mcm_manager)&&(mcm_sub_matches!=1||mcm_actor_matches!=1||!valid_binding(mcm_subsystem)||!valid_binding(mcm_actor)))metadata_cause|=16u;
  }
  int rank_due=0;
  if(game_jobs&&context&&xp_have&&!hold&&names_ok){
   int rank_ok=pc_matches==1&&fn_matches==1&&engine_matches==1&&valid_binding(rank_pc)&&valid_binding(rank_pawn)&&q(rank_pc.obj+rank_pawn_offset)==rank_pawn.obj&&rank_function_ok()&&command_ok()&&valid_binding(rank_engine);
   if(!rank_ok&&rebind_pawn_ready())rank_recovery.next=0;
   if(!metadata_scan.active&&now>=metadata_auto_next)rank_due=recovery_due(&rank_recovery,now,rank_ok?0u:1u,context);
  }else if(!context)recovery_due(&rank_recovery,now,0,0);
  /* F7 requests one normal staged discovery; diagnostics cannot bypass the
     production publication gate or discard working bindings. */
  if(manual_pending&&context&&names_ok){
   manual_pending=0;manual_audit=1;str("F7_REQUEST staged metadata\r\n");perf_report(1);
   ui_attempted=0;icon_attempts=0;layout_cooldown=0;
  }
  if(!context&&names_ok&&!metadata_scan.active&&metadata_cause&&metadata_registry_changed()&&
     recovery_expedite(&metadata_recovery,now,metadata_cause,context))str("METADATA_RETRY_EXPEDITED registry\r\n");
  if(names_ok&&(metadata_scan.active||manual_audit||(now>=metadata_auto_next&&(rank_due||recovery_due(&metadata_recovery,now,metadata_cause,context))))){
   if(!metadata_scan.active)metric("METADATA_RECOVERY_CAUSE=",metadata_cause|(rank_due?32u:0u)|(manual_audit?128u:0u));
   U started=perf_clock();int done=metadata_scan_step(now);perf_finish(PERF_UI_SEARCH,started);
   if(done){U finished=GetTickCount64();metadata_auto_next=finished+3000;
    if(done<0&&metadata_reject_streak<3){metadata_reject_streak++;metadata_recovery.next=finished+3000;str("METADATA_RETRY_FAST\r\n");}
    else{metadata_recovery.next=finished+metadata_recovery.delay;}
    if(done>0)metadata_reject_streak=0;
    rank_recovery.next=finished+rank_recovery.delay;}
   if(manual_audit&&done){
    manual_audit=0;str(done>0?"F7_METADATA_COMPLETE\r\n":"F7_METADATA_REJECTED\r\n");
    if(done>0)force_dispatch=1;
   }
   load_context_poll();context=load_player_ready();
   if(!context)worker_context_unavailable();
  }else if(!names_ok){
   metadata_scan.active=0;
   if(manual_audit){manual_audit=0;str("F7_METADATA_NAME_UNAVAILABLE\r\n");}
  }
  if(context&&!previous_context){load.next=0;sync_cooldown=0;}
  previous_context=context;
  /* Rebind before calculation and before submitting any game-thread task. */
  if(context&&names_ok){
   int missing=!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})||!valid_binding(managers[0])||!valid_binding(managers[1])||!valid_binding(managers[2]);
   unsigned cause=manager_recovery_cause(missing,reject_count,xp_source_failure)|(scan_incomplete?8u:0u);
   if(manager_scan.active||recovery_due(&manager_recovery,now,cause,context)){
    if(!manager_scan.active){metric("XP_MANAGER_SCAN_AT_MS=",GetTickCount64());metric("XP_MANAGER_RECOVERY_CAUSE=",cause);metric("XP_MANAGER_RETRY_DELAY_MS=",manager_recovery.delay);}
    auto_mode=1;U started=perf_clock();int changed=scan(base);perf_finish(PERF_SCAN,started);auto_mode=0;
    if(!manager_scan.active)manager_recovery.next=GetTickCount64()+manager_recovery.delay;
    if(changed)load.next=0;
   }
  }else {manager_scan.active=0;if(!context)recovery_due(&manager_recovery,now,0,0);}
  /* Re-observe context after recovery before using the earlier decision. */
  if(context&&!load_player_ready()){context=0;worker_context_unavailable();}
  if(context){load_metadata_poll();if(!load_player_ready()){context=0;worker_context_unavailable();}}
  if(context&&game_jobs){mcm_poll_scheduled(GetTickCount64());if(!load_player_ready()){context=0;worker_context_unavailable();}}
  unsigned mcm_interval=recalc_interval(&recalc,settings_generation,committed_generation);
  now=GetTickCount64();
  unsigned interval=load_interval(&load,now,!xp_have||hold,context&&bound!=0,pending_count!=0,mcm_interval);
  int fast=interval==500;
  if(previous_fast!=fast){previous_fast=fast;str(fast?"XP_LOAD_FAST_MODE\r\n":"XP_NORMAL_MODE\r\n");metric("XP_POLL_INTERVAL_MS=",interval);}
  if(context&&load_due(&load,now,interval)){
   D before_generation=committed_generation;
   if(mcm_interval==3){if(!recalc.attempts)metric("MCM_RECALC_BEGIN=",settings_generation);recalc_attempt(&recalc,settings_generation,committed_generation);}
   U started=perf_clock();death_poll_worker();perf_finish(PERF_DEATH,started);
   if(!load_player_ready()){context=0;worker_context_unavailable();}
   if(context&&bound){
    if(!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
     bound=0;bp_reset(0,0);opaque_done=opaque_confirm=opaque_retry=0;opaque_owner=0;table_reset();
     analytics_layout_done=0;analytics_layout_obj=0;analytics_layout_mode=0;analytics_extra_obj=0;analytics_extra_done=0;
     hold_xp("binding lost");str("BIND_LOST; auto retry\r\n");
    }else{
     auto_mode=1;started=perf_clock();stats(bound,boundserial);perf_finish(PERF_STATS,started);auto_mode=0;
     if(!layout_known_mode()){
      blueprint_probe(bound,boundserial);
      opaque_set_probe(bound,boundserial);
      external_layout_probe();
      time_layout_probe();
     }
    }
   }
   if(before_generation!=committed_generation){metric("MCM_RECALC_COMMITTED=",committed_generation);sync_cooldown=0;ui_attempted=0;}
  }
  if(context&&!load_player_ready()){context=0;worker_context_unavailable();}
  if(hold)rank_schedule.initialized=0;
  if(++ui_ticks>=2){
   ui_ticks=0;
   if(game_jobs&&context&&ui_owner_controller()&&engine_matches==1&&valid_binding(rank_engine)&&ui_creation_ready()){
    U started=perf_clock();ui_check_active_view();int ready=ui_bound();if(!ready)ready=ui_auto_discover();if(ready)ui_report_page();perf_finish(PERF_UI_SEARCH,started);
   }
  }
  perf_report(0);
  /* The sole normal dispatch point, after all worker-side recovery. */
  if(context&&!load_player_ready()){context=0;worker_context_unavailable();}
  if(game_jobs&&context&&engine_matches==1&&valid_binding(rank_engine)){diagnostic_verbose=force_dispatch;dispatch_queue_limit=load.next;dispatch_start();diagnostic_verbose=0;}
  Sleep((manager_scan.active||metadata_scan.active)?1u:100u);
 }
 return 0;
}

/* Every exit, including permanent discovery/layout rejection, publishes
   terminal failure before another loader can report an accepted start. */
static D worker(void*p){
 D result=worker_body(p);
 __atomic_store_n(&core_started,CORE_FAILED,__ATOMIC_RELEASE);
 return result;
}
static H core_module;
/* Both loaders call this entry. Once started, core remains resident until
   process exit. Hot-reload of the Lua wrapper cannot create another worker. */
__declspec(dllexport) int ESR_StartWithEdition(unsigned edition){
 if(!adapter_claim(edition))return 0;
 long expected=CORE_COLD;
 if(!__atomic_compare_exchange_n(&core_started,&expected,CORE_STARTING,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))
  return expected==CORE_STARTING||expected==CORE_READY;
 D n=GetModuleFileNameW(core_module,path,1024);
 if(!n||n>=1000)goto failed;
 while(n&&path[n-1]!=L'\\')n--;
 if(!n)goto failed;
 const W suffix[]=L"ExpSystemRanks.log";
 for(unsigned i=0;i<sizeof(suffix)/sizeof(W);i++)path[n+i]=suffix[i];
 H pinned=0;
 if(!GetModuleHandleExW(5,(const W*)(U)&ESR_StartWithEdition,&pinned))goto failed;
 H t=CreateThread(0,0,worker,0,0,0);
 if(!t)goto failed;
 CloseHandle(t);return ESR_Status()!=CORE_FAILED;
 failed:__atomic_store_n(&core_started,CORE_FAILED,__ATOMIC_RELEASE);return 0;
}
/* Legacy adapter compatibility, with honest unknown provenance. */
__declspec(dllexport) int ESR_Start(void){return ESR_StartWithEdition(ESR_ADAPTER_UNKNOWN);}
int DllMain(H m,D reason,void*r){(void)r;if(reason==1)core_module=m;return 1;}
