/* ESR portable, read-only data discovery. No engine function calls. */
#ifndef ESR_RESOLVER_H
#define ESR_RESOLVER_H
typedef unsigned long long R64;
typedef unsigned int R32;
typedef unsigned char R8;
#ifndef ESR_READ
#error Define ESR_READ(address,buffer,length) before including resolver.h
#endif
#ifndef ESR_NOTE
#define ESR_NOTE(msg) ((void)0)
#endif
#ifndef ESR_ADDR_NOTE
#define ESR_ADDR_NOTE(msg,addr) ((void)0)
#endif
static R32 r32(const R8*p){return (R32)p[0]|(R32)p[1]<<8|(R32)p[2]<<16|(R32)p[3]<<24;}
static R64 r64(const R8*p){return (R64)r32(p)|((R64)r32(p+4)<<32);}
static R32 r_le16(const R8*p){return (R32)p[0]|(R32)p[1]<<8;}
static R64 rptr(R64 a){R8 b[8];return ESR_READ(a,b,8)?r64(b):0;}
static int rptr_ok(R64 p){return p>=0x10000ULL&&p<0x800000000000ULL;}
static int r_eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
typedef struct {R32 begin,end,flags;} RSection;
typedef struct {R64 image;R32 size,stamp,checksum,count;RSection sections[96];} RImage;
static int r_image_init(RImage*m,R64 base){R8 h[64],p[144],s[40];m->image=0;m->count=0;if(!rptr_ok(base)||!ESR_READ(base,h,64)||r_le16(h)!=0x5a4d)return 0;R32 pe=r32(h+60);if(pe<64||pe>0x100000||!ESR_READ(base+pe,p,sizeof(p))||r32(p)!=0x4550||r_le16(p+4)!=0x8664||r_le16(p+24)!=0x20b)return 0;R32 n=r_le16(p+6),opt=r_le16(p+20),size=r32(p+80);if(!n||n>96||opt<112||opt>4096||size<0x1000||size>0x40000000||pe+24+opt+n*40>size)return 0;m->size=size;m->stamp=r32(p+8);m->checksum=r32(p+88);for(R32 i=0;i<n;i++){if(!ESR_READ(base+pe+24+opt+(R64)i*40,s,40))return 0;R32 v=r32(s+12),z=r32(s+8),raw=r32(s+16);if(!z)z=raw;if(!z)continue;if(v>=size||z>size-v)return 0;m->sections[m->count++]=(RSection){v,v+z,r32(s+36)};}m->image=base;return m->count!=0;}
static int r_range(const RImage*m,R64 p,R64 n,R32 flags,R32 forbid){if(!m->image||p<m->image||p-m->image>=m->size||n>m->size-(p-m->image))return 0;R64 v=p-m->image;for(R32 i=0;i<m->count;i++){RSection s=m->sections[i];if(v>=s.begin&&v<s.end&&n<=s.end-v&&(s.flags&flags)==flags&&!(s.flags&forbid))return 1;}return 0;}
#ifndef ESR_SCAN_CHECKS
#define ESR_SCAN_CHECKS 512u
#endif
#ifndef ESR_SCAN_DATA_BYTES
#define ESR_SCAN_DATA_BYTES 262144u
#endif
#ifndef ESR_SCAN_CODE_BYTES
#define ESR_SCAN_CODE_BYTES 2097152u
#endif
static RImage r_img;static R64 r_sid_base,r_quest_global,r_sid_hit,r_quest_hit;static R32 r_ids[3],r_sid_hits,r_quest_hits,r_sidx,r_qidx,r_spos,r_qpos,r_failed_pages;static int r_sdone,r_qdone,r_fast_tried,r_status_logged;static R32 r_wait;
static R8 r_data[65536],r_code[65536+0x11b];
static const char* const r_names[]={"Flesh","Boar","Bloodsucker"};
static void r_reset(void){r_sid_base=r_quest_global=r_sid_hit=r_quest_hit=0;r_sid_hits=r_quest_hits=r_sidx=r_qidx=r_spos=r_qpos=r_failed_pages=0;r_sdone=r_qdone=r_fast_tried=r_status_logged=0;r_wait=0;for(int i=0;i<3;i++)r_ids[i]=0;}
static int r_sid_at(R64 table,R32 id,char*out){R8 e[32],txt[256];if(id>=262144||!table)return 0;R64 slot=table+(R64)(id/1024)*8;if(!r_range(&r_img,slot,8,0x40000000u,0x20000000u))return 0;R64 p=rptr(slot);if(!rptr_ok(p)||!ESR_READ(p+(R64)(id%1024)*32,e,32))return 0;R32 n=r32(e+8);if(n<2||n>128||!rptr_ok(r64(e))||!ESR_READ(r64(e),txt,n*2)||txt[n*2-2]||txt[n*2-1])return 0;for(R32 i=0;i<n-1;i++){R8 c=txt[i*2];if(txt[i*2+1]||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;out[i]=(char)c;}out[n-1]=0;return 1;}
static int r_anchors(R64 table){char name[128];if(!r_range(&r_img,table,8,0x40000000u,0x20000000u))return 0;for(int i=0;i<3;i++)if(!r_sid_at(table,r_ids[i],name)||!r_eq(name,r_names[i]))return 0;return 1;}
static int r_quest_layout(R64 slot){R8 h[80],h2[80],b[4];if(!r_range(&r_img,slot,8,0xc0000000u,0x20000000u))return 0;R64 root=rptr(slot);if(!rptr_ok(root)||!rptr_ok(rptr(root+16))||!ESR_READ(rptr(root+16)+0x58,b,4)||r32(b)!=0x680||!ESR_READ(root+0x398,h,80))return 0;R32 n=r32(h+16),cap=r32(h+20),bits=r32(h+48),free=r32(h+60);if(n>1024||n>cap||cap>4096||bits!=n||free>n||(n&&!rptr_ok(r64(h)))||!ESR_READ(root+0x398,h2,80)||rptr(slot)!=root)return 0;for(int i=0;i<80;i++)if(h[i]!=h2[i])return 0;return 1;}
/* Four compiler-generated references 0x5c apart, all to the same global.
   Do not relax this to a generic pointer guess; different compiler layouts fail closed. */
static R64 r_quest_pattern(R64 pc,const R8*b){R64 slot=0;for(int i=0;i<4;i++){R32 off=(R32)i*0x5c;const R8*p=b+off;if(p[0]!=0x48||p[1]!=0x8b||p[2]!=0x0d)return 0;R64 a=pc+off+7+(int)r32(p+3);if(!i)slot=a;else if(a!=slot)return 0;}return r_range(&r_img,slot,8,0xc0000000u,0x20000000u)?slot:0;}
static int r_init(R64 base){if(r_img.image==base&&r_img.size)return 1;r_reset();return r_image_init(&r_img,base);}
static void r_scan_sid(void){R32 checks=0,bytes=0;while(!r_sdone&&checks<ESR_SCAN_CHECKS&&bytes<ESR_SCAN_DATA_BYTES){if(r_sidx>=r_img.count){r_sdone=1;break;}RSection s=r_img.sections[r_sidx];if((s.flags&0xc0000000u)!=0xc0000000u||(s.flags&0x20000000u)){r_sidx++;r_spos=0;continue;}if(!r_spos)r_spos=(s.begin+7)&~7u;if(r_spos>=s.end||s.end-r_spos<8){r_sidx++;r_spos=0;continue;}R32 n=s.end-r_spos;if(n>sizeof(r_data))n=sizeof(r_data);n&=~7u;R64 pc=r_img.image+r_spos;if(!ESR_READ(pc,r_data,n)){R32 skip=4096-(r_spos&4095);if(skip>n)skip=n;r_spos+=skip;bytes+=skip;r_failed_pages++;continue;}R32 i=0;for(;i<n&&checks<ESR_SCAN_CHECKS;i+=8){R64 p=r64(r_data+i);if(!rptr_ok(p)||(p&7)||(p>=r_img.image&&p-r_img.image<r_img.size))continue;checks++;R64 delta=(R64)(r_ids[0]/1024)*8;if(pc+i<delta)continue;R64 table=pc+i-delta;if(r_anchors(table)&&table!=r_sid_hit){r_sid_hit=table;r_sid_hits++;}}r_spos+=i;bytes+=i;}if(r_sdone){if(r_sid_hits==1){r_sid_base=r_sid_hit;ESR_ADDR_NOTE("RESOLVER SID RVA=",r_sid_base-r_img.image);}else ESR_NOTE("RESOLVER SID absent or ambiguous\n");}}
static void r_scan_quest(void){R32 bytes=0;while(!r_qdone&&bytes<ESR_SCAN_CODE_BYTES){if(r_qidx>=r_img.count){r_qdone=1;break;}RSection s=r_img.sections[r_qidx];if(!(s.flags&0x20000000u)||!(s.flags&0x40000000u)){r_qidx++;r_qpos=0;continue;}if(!r_qpos)r_qpos=s.begin;if(r_qpos>=s.end||s.end-r_qpos<0x11b){r_qidx++;r_qpos=0;continue;}R32 available=s.end-r_qpos,advance=available-0x11b+1;if(advance>65536)advance=65536;R32 n=advance+0x11a;R64 pc=r_img.image+r_qpos;if(!ESR_READ(pc,r_code,n)){R32 skip=4096-(r_qpos&4095);if(skip>advance)skip=advance;r_qpos+=skip;bytes+=skip;r_failed_pages++;continue;}for(R32 i=0;i<advance;i++){if(r_code[i]!=0x48||r_code[i+1]!=0x8b||r_code[i+2]!=0x0d)continue;R64 slot=r_quest_pattern(pc+i,r_code+i);if(slot&&r_quest_layout(slot)&&slot!=r_quest_hit){r_quest_hit=slot;r_quest_hits++;}}r_qpos+=advance;bytes+=advance;}if(r_qdone){if(r_quest_hits==1){r_quest_global=r_quest_hit;ESR_ADDR_NOTE("RESOLVER QUEST RVA=",r_quest_global-r_img.image);}else ESR_NOTE("RESOLVER QUEST absent or ambiguous\n");}}
static int r_resolve(R64 base,R32 flesh,R32 boar,R32 blood){if(!r_init(base)||!flesh||!boar||!blood||flesh>=262144||boar>=262144||blood>=262144||flesh==boar||flesh==blood||boar==blood)return 0;if(r_ids[0]!=flesh||r_ids[1]!=boar||r_ids[2]!=blood){r_reset();r_ids[0]=flesh;r_ids[1]=boar;r_ids[2]=blood;}
 if(!r_fast_tried){r_fast_tried=1;ESR_ADDR_NOTE("RESOLVER image size=",r_img.size);ESR_ADDR_NOTE("RESOLVER PE timestamp=",r_img.stamp);ESR_ADDR_NOTE("RESOLVER PE checksum=",r_img.checksum);/* Verified old layout is a fast path only, not a platform gate. */if(r_img.size==0xb972000u){R64 old=base+0xb129778ULL;R8 b[0x11b];if(r_anchors(old)){r_sid_base=old;r_sdone=1;ESR_ADDR_NOTE("RESOLVER SID RVA=",old-base);}if(r_range(&r_img,base+0x6afa428,0x11b,0x20000000u,0)&&ESR_READ(base+0x6afa428,b,sizeof(b))){R64 slot=r_quest_pattern(base+0x6afa428,b);if(slot==base+0xa2e2590ULL){r_quest_global=slot;r_qdone=1;ESR_ADDR_NOTE("RESOLVER QUEST RVA=",slot-base);}}}}
 if(!r_sdone)r_scan_sid();if(!r_sid_base){if(r_sdone&&++r_wait>=120)r_reset();return 0;}if(!r_anchors(r_sid_base)){ESR_NOTE("RESOLVER SID validation lost\n");r_reset();return 0;}if(!r_qdone)r_scan_quest();if(!r_quest_global||!r_quest_layout(r_quest_global)){if(r_qdone&&!r_quest_global&&++r_wait>=120)r_reset();return 0;}r_wait=0;if(!r_status_logged){r_status_logged=1;ESR_NOTE("RESOLVER DATA READY\n");}return 1;}
#endif
