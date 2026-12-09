/* ESR 2.5 alpha: EngineDiscovery 0.4 signature resolver, read-only.
   Address resolution is independent of the executable fingerprint.
   Unknown address vectors require ABI preflight and explicit experimental opt-in. */
typedef struct {const char *name,*pattern; unsigned anchor;} EDPattern;
static const EDPattern ed_patterns[]={
 {"TICK","?? ?? ?? ?? ?? 55 41 54 56 57 55 53 48 81 EC E8 00 00 00 0F 29 BC 24 D0 00 00 00 0F 29 B4 24 C0 00 00 00 44 89 C3 0F 28 F1 48 89 CF 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 84 24 B8 00 00 00",5},
 {"FNAME","?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 00 48 89 D6 48 89 CF 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 84 24 28 08 00 00 83 79 04 00 0F 85 ?? ?? ?? ?? 8B 3F 80 3D ?? ?? ?? ?? 00 0F 84 ?? ?? ?? ?? 89 F8 C1 E8 10 48 8D 0D ?? ?? ?? ?? 48 8B",16},
 {"PROCESS_EVENT","?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 02 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 80 01 00 00 4D 89 C5 48 89 D3 49 89 CF 48 8B 05 ?? ?? ?? ?? 48 31 E8 48 89 85 78 01 00 00 8B 41 0C 39 05 ?? ?? ?? ?? 0F 8E ?? ?? ?? ?? 0F B7 C8 48 8B",16},
 {"GMALLOC","48 8B 0D ?? ?? ?? ?? 48 85 C9 74 44 48 8B 11 4C 8B 4A 60 48 8D 15 ?? ?? ?? ?? 49 39 D1 0F 85 ?? ?? ?? ?? 48 8D 50 0F 48 3D F0 7F 00 00",0},
 {"SID_TABLE","48 8D 05 ?? ?? ?? ?? 89 F9 81 E1 FF 03 00 00 C1 EF 0A 48 8B 04 F8 C1 E1 05 FF 44 08 10",0},
 {"QUEST_MANAGER","48 8B 0D ?? ?? ?? ?? 48 8D 7C 24 20 48 89 FA E8 ?? ?? ?? ?? 48 89 F9 48 89 F2 E8 ?? ?? ?? ?? 48 8B 0F 48 85 C9 74 05 E8 ?? ?? ?? ?? 48 8B 4C 24 30 48 31 E1 E8 ?? ?? ?? ?? 48 89 F0 48 83 C4 38 5F 5E C3",0}
};
typedef struct {unsigned char b[96],m[96];unsigned n,anchor;} EDCompiled;
static unsigned char ed_buf[65536+320];
static GameProfile dynamic_profile;
static unsigned ed_hex(char c){return c>='0'&&c<='9'?(unsigned)(c-'0'):(unsigned)(c-'A'+10);}
static int ed_compile(EDCompiled *out,const EDPattern *p){
 const char*s=p->pattern;out->n=0;out->anchor=p->anchor;
 while(*s){if(out->n>=96||!s[1])return 0;unsigned i=out->n++;out->m[i]=(unsigned char)(s[0]!='?');out->b[i]=out->m[i]?(unsigned char)((ed_hex(s[0])<<4)|ed_hex(s[1])):0;s+=2;if(*s==' ')s++;else if(*s)return 0;}
 return out->anchor<out->n&&out->m[out->anchor];
}
static int ed_match(const unsigned char*b,const EDCompiled*p){if(b[p->anchor]!=p->b[p->anchor])return 0;for(unsigned i=p->anchor;i<p->n;i++)if(p->m[i]&&b[i]!=p->b[i])return 0;return 1;}
static U ed_rip(unsigned at,const unsigned char*b,unsigned n){return (U)((long long)at+n+(int)u32(b+n-4));}
static unsigned ed_u16(const unsigned char*b){return b[0]|((unsigned)b[1]<<8);}
static int ed_mov(const unsigned char*b){return b[0]==0x48&&b[1]==0x8b&&b[2]==0x0d;}
static int ed_quest_chain(unsigned at,const unsigned char*b,U target){
 const unsigned offs[]={0x5c,0xb8,0x114};for(unsigned k=0;k<3;k++)if(!ed_mov(b+offs[k])||ed_rip(at+offs[k],b+offs[k],7)!=target)return 0;return 1;
}
static int ed_resolve(U base,D pe,GameProfile*out){
 unsigned char h[264],sec[40],b[96];EDCompiled ps[6];unsigned hits[6]={0},vals[6]={0},amb[6]={0},qi=0,skips=0;
 if(!rd(base+pe,h,sizeof(h))||u32(h)!=0x4550||ed_u16(h+4)!=0x8664||ed_u16(h+24)!=0x20b)return 0;
 unsigned count=ed_u16(h+6),opt=ed_u16(h+20),size=u32(h+80);
 if(!count||count>96||opt<112||size<4096||size>0x80000000u)return 0;
 for(unsigned k=0;k<6;k++)if(!ed_compile(&ps[k],&ed_patterns[k]))return 0;
 for(unsigned s=0;s<count;s++){
  if(!rd(base+pe+24+opt+s*40,sec,40))return 0;
  unsigned va=u32(sec+12),n=u32(sec+8);if(!(u32(sec+36)&0x20000000)||va>=size)continue;if(n>size-va)n=size-va;
  for(unsigned pos=0;pos<n;){
   unsigned step=n-pos<65536?n-pos:65536,read=n-pos<step+319?n-pos:step+319;
   if(!rd(base+va+pos,ed_buf,read)){skips++;pos+=step;continue;}
   for(unsigned i=0;i<step;i++)for(unsigned k=0;k<6;k++){
    const unsigned char*p=ed_buf+i;unsigned at=va+pos+i;
    if(i+ps[k].n>read||!ed_match(p,&ps[k]))continue;
    U target=at;
    if(k>=3){target=ed_rip(at,p,7);if(target<0x1000||target>=size||(target&7))continue;}
    if(k==5&&(i+0x114+7>read||!ed_quest_chain(at,p,target)))continue;
    if(hits[k]&&vals[k]!=target)amb[k]=1;
    vals[k]=(unsigned)target;hits[k]++;if(k==5)qi=at;
   }
   pos+=step;
  }
 }
 field("DISCOVERY_UNREADABLE_BLOCKS=",skips);
 int good=!skips;
 for(unsigned k=0;k<6;k++){str(ed_patterns[k].name);field("_MATCH_COUNT=",hits[k]);str(ed_patterns[k].name);field("_RESOLVED_RVA=",amb[k]?0:vals[k]);if(!hits[k]||amb[k]||(k<3&&hits[k]!=1)||(k==5&&hits[k]!=1))good=0;}
 if(!good||!rd(base+vals[2],b,96)||b[63]!=0x39||b[64]!=0x05||b[78]!=0x48||b[79]!=0x8b||b[80]!=0x15)return 0;
 U a=ed_rip(vals[2]+63,b+63,6),c=ed_rip(vals[2]+78,b+78,7);
 if(a<0x24||c<0x10||a>=size||a-0x24!=c-0x10)return 0;
 *out=(GameProfile){size,u32(h+8),u32(h+88),(unsigned)(a-0x24),vals[3],vals[1],vals[2],vals[0],vals[4],vals[5],qi};
 field("GUOBJECTARRAY_RESOLVED_RVA=",out->gobj);
 field("QUEST_INSTRUCTION_RESOLVED_RVA=",out->quest_ins);
 return 1;
}
/* Read-only check of the existing UObject layout, before calling engine functions.
   0 = initialization pending, -1 = incompatible, 1 = validated sample. */
static int ed_array_layout(void){
 U arr=image+profile->gobj+0x10;
 unsigned char h[32],h2[32],sample[24*128];
 if(!rd(arr,h,sizeof(h)))return 0;
 U chunks=from(h);D max=u32(h+16),num=u32(h+20),mc=u32(h+24),nc=u32(h+28);
 if(!chunks||!num||!nc)return 0;
 if(num>max||max>16000000||nc>mc||mc>1024||(U)nc*65536<num)return -1;
 U ch=q(chunks);if(!ch)return 0;
 D n=num<128?num:128;
 if(!rd(ch,sample,n*24ULL))return 0;
 unsigned good=0,bad=0;
 for(D i=0;i<n;i++){
  U o=from(sample+i*24);if(!o)continue;
  unsigned char ob[24];if(!rd(o,ob,sizeof(ob))){bad++;continue;}
  U cls=from(ob+16);
  if(u32(ob+12)!=i||!cls||!q(cls)){bad++;continue;}
  good++;
 }
 if(!rd(arr,h2,sizeof(h2))||!samebytes(h,h2,sizeof(h)))return 0;
 if(bad>good)return -1;
 return good>=8?1:0;
}

#include "layout_activation.h"
/* Unknown-layout preflight performs no engine calls and writes no game memory.
   It verifies native entry heads, executable pages, allocator Free and class
   backlinks against a stable object-array sample. Existing runtime checks
   still gate statistics, reflection, dispatch, rank and UI individually. */
static int ed_abi_preflight(void){
 unsigned char f[16],p[16],h[32],h2[32],sample[24*128];
 if(!rd(image+profile->fname,f,16)||!rd(image+profile->process,p,16)||!layout_heads(f,p))return 0;
 if(!code_page(image+profile->fname)||!code_page(image+profile->process)||!code_page(image+profile->tick))return 0;
 U alloc=q(image+profile->gmalloc),vt=q(alloc),fre=q(vt+0x48);
 if(!alloc||!vt||!executable(fre)||!code_page(fre))return 0;
 U arr=image+profile->gobj+0x10;
 if(!rd(arr,h,32))return 0;
 U chunks=from(h);D num=u32(h+20),nc=u32(h+28);
 if(!chunks||!num||!nc||nc>1024||(U)nc*65536<num)return 0;
 U first=q(chunks);D n=num<128?num:128;
 if(!first||!rd(first,sample,n*24ULL))return 0;
 unsigned good=0,bad=0;
 for(D i=0;i<n;i++){
  U o=from(sample+i*24);if(!o)continue;
  U cls=q(o+0x10);
  if(d(o+0xc)!=i||!object_valid(cls)){bad++;continue;}
  U meta=q(cls+0x10);
  if(!object_valid(meta)||!code_page(q(q(cls)))){bad++;continue;}
  good++;
 }
 if(!rd(arr,h2,32)||!samebytes(h,h2,32))return 0;
 metric("LAYOUT_ABI_CLASS_BACKLINKS=",good);
 metric("LAYOUT_ABI_CLASS_REJECTS=",bad);
 return good>=8&&bad<=good/4;
}
static int ed_unknown_allowed(void){
 W value[8]={0};
 D n=GetEnvironmentVariableW(L"ESR_ALLOW_UNKNOWN_LAYOUT",value,8);
 return n==1&&value[0]==L'1';
}


#include "opaque_semantic_policy.h"
/* Search executable sections in chunks, not every unwind function.
   Dump only in-image static targets; no calls or writes. */
#include "descriptor_policy.h"
static unsigned opaque_calls[32],opaque_call_count;
static void opaque_dump_hex(const char*label,U at,unsigned n){
 unsigned char buf[128];const char digits[]="0123456789ABCDEF";char out[257];
 while(n){unsigned take=n>128?128:n;if(!rd(at,buf,take)){str("OPAQUE_DUMP_UNREADABLE\r\n");return;}
  for(unsigned i=0;i<take;i++){out[i*2]=digits[buf[i]>>4];out[i*2+1]=digits[buf[i]&15];}
  out[take*2]=0;str(label);hex(at-image);str(" ");str(out);str("\r\n");at+=take;n-=take;
 }
}
static void opaque_static_dump(U base,unsigned target,unsigned size){
 unsigned char b[20];unsigned id;
 if(size-target<20||!rd(base+target,b,20)||!descriptor20(b,20,&id)){str("OPAQUE_DESCRIPTOR_UNVERIFIED\r\n");return;}
 str("OPAQUE_DESCRIPTOR_TOKEN=");hex(id);str("\r\n");
 /* SID lookup is read-only and validates every pointer and string.
    Do not call FName_ToString on an unverified identifier. */
 char label[256];
 if(sid(base,id,label)){str("OPAQUE_DESCRIPTOR_SID=");str(label);str("\r\n");}
 else str("OPAQUE_DESCRIPTOR_SID_UNRESOLVED\r\n");
}
static void opaque_call_dump(U base,unsigned call,unsigned size){
 for(unsigned i=0;i<opaque_call_count;i++)if(opaque_calls[i]==call)return;
 if(opaque_call_count>=32)return;
 opaque_calls[opaque_call_count++]=call;
 unsigned n=size-call<512?size-call:512;
 opaque_dump_hex("OPAQUE_CALLEE_BYTES rva=",base+call,n);
 /* Inspect RIP-relative LEA/MOV operands in the callee, not execute them. */
 unsigned char buf[512];if(!rd(base+call,buf,n))return;
 unsigned logged=0;
 for(unsigned i=0;i+7<=n&&logged<24;i++){
  unsigned char*p=buf+i;
  if((p[0]&0xf8)!=0x48||(p[1]!=0x8d&&p[1]!=0x8b)||(p[2]&0xc7)!=5)continue;
  unsigned target;
  if(!opaque_semantic_target(call+i,7,opaque_semantic_u32(p+3),size,&target))continue;
  str("OPAQUE_CALLEE_RIP rva=");hex(call+i);str(" target=");hex(target);str("\r\n");
  opaque_dump_hex("OPAQUE_CALLEE_DATA rva=",base+target,size-target<64?size-target:64);logged++;
 }
}
static void opaque_code_probe(U base,D pe){
 unsigned char h[264],sec[40];
 if(!rd(base+pe,h,sizeof(h))||ed_u16(h+24)!=0x20b)return;
 unsigned count=ed_u16(h+6),opt=ed_u16(h+20),size=profile->size;
 if(!count||count>96||opt<112)return;
 unsigned hits=0,unreadable=0,artifact=0,anomaly=0;
 str("OPAQUE_SEMANTIC_BEGIN\r\n");
 for(unsigned s=0;s<count;s++){
  if(!rd(base+pe+24+opt+s*40,sec,40)){unreadable++;continue;}
  unsigned va=u32(sec+12),n=u32(sec+8);
  if(!(u32(sec+36)&0x20000000)||va>=size)continue;
  if(n>size-va)n=size-va;
  for(unsigned pos=0;pos<n;){
   unsigned step=n-pos<65536?n-pos:65536,read=n-pos<step+22?n-pos:step+22;
   if(!rd(base+va+pos,ed_buf,read)){unreadable++;pos+=step;continue;}
   for(unsigned i=0;i<step&&i+23<=read;i++){
    unsigned char*b=ed_buf+i;
    if(!opaque_semantic_match(b,read-i))continue;
    unsigned off=opaque_semantic_u32(b+3),at=va+pos+i,target,call;
    if(off<0x28||off>0x10000||(off&7))continue;
    if(!opaque_semantic_target(at,18,opaque_semantic_u32(b+14),size,&target)||
       !opaque_semantic_target(at,23,opaque_semantic_u32(b+19),size,&call))continue;
    if(!code_page(base+call))continue;
    hits++;if(off==0x4e0)artifact++;if(off==0x588)anomaly++;
    if(hits>128&&off!=0x4e0&&off!=0x588)continue;
    str("OPAQUE_SEMANTIC_REF rva=");hex(at);str(" field=");hex(off);str(" static=");hex(target);str(" call=");hex(call);str("\r\n");
    opaque_static_dump(base,target,size);
    opaque_call_dump(base,call,size);
   }
   pos+=step;
  }
 }
 metric("OPAQUE_SEMANTIC_MATCHES=",hits);metric("OPAQUE_SEMANTIC_ARTIFACT_REFS=",artifact);metric("OPAQUE_SEMANTIC_ANOMALY_REFS=",anomaly);metric("OPAQUE_SEMANTIC_UNREADABLE=",unreadable);
 str("OPAQUE_SEMANTIC_END\r\n");
}
