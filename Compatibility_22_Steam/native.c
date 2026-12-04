int _fltused=0;
typedef unsigned long long U64; typedef unsigned int U32; typedef unsigned short W; typedef void* H; typedef unsigned char B;
#define IMP __declspec(dllimport)
IMP H GetCurrentProcess(void); IMP H GetModuleHandleW(const W*); IMP int ReadProcessMemory(H,const void*,void*,U64,U64*); IMP U64 VirtualQuery(const void*,void*,U64); IMP U32 GetEnvironmentVariableW(const W*,W*,U32); IMP H CreateFileW(const W*,U32,U32,H,U32,U32,H); IMP int ReadFile(H,void*,U32,U32*,H); IMP int WriteFile(H,const void*,U32,U32*,H); IMP int CloseHandle(H);
static W path[4096]; static char req[4096],out[4194304]; static U32 pos; static U64 base,limit;
static void str(const char*s){while(*s&&pos<sizeof(out)-1)out[pos++]=*s++;}
static void hx(U64 v,int n){const char*h="0123456789ABCDEF";for(int i=n-1;i>=0;i--){char s[2]={h[(v>>(i*4))&15],0};str(s);}}
static U64 readhex(const char **p){U64 v=0;int n=0;while(**p){char c=**p;int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(d<0)break;if(n++>=16)return 0;v=v*16+d;(*p)++;}return v;}
static int rd(U64 a,void*b,U64 n){U64 got=0;return a&&ReadProcessMemory(GetCurrentProcess(),(void*)a,b,n,&got)&&got==n;}
static U32 u32(B*p){return (U32)p[0]|(U32)p[1]<<8|(U32)p[2]<<16|(U32)p[3]<<24;}
static U64 u64(B*p){return (U64)u32(p)|((U64)u32(p+4)<<32);}
static int exe(U64 a){B m[48];if(a<base||a>=limit||VirtualQuery((void*)a,m,48)!=48)return 0;U32 p=u32(m+36);return u64(m+8)==base&&u32(m+32)==0x1000&&!(p&0x100)&&(p&0xf0)!=0;}
static int paths(const W*tail){U32 n=GetEnvironmentVariableW((const W*)L"LOCALAPPDATA",path,4096);if(!n||n>3900)return 0;while(*tail)path[n++]=*tail++;path[n]=0;return 1;}
static void dump(U64 a){B b[16];for(U32 j=0;j<512;j+=16){if(!exe(a+j)||!rd(a+j,b,16))break;str("CODE ");hx(a+j-base,8);str(" ");for(int k=0;k<16;k++)hx(b[k],2);str("\n");}}
static void inspect(const char*label,U64 a){B b[8];U64 seen[64];U32 count=0;str("OBJECT ");str(label);str(" address=");hx(a,16);str("\n");for(U32 i=0;i<0x100;i+=8){if(!rd(a+i,b,8)){str("READ_STOP offset=");hx(i,4);str("\n");break;}U64 v=u64(b);if(!exe(v))continue;str("CANDIDATE offset=");hx(i,4);str(" RVA=");hx(v-base,8);str("\n");int duplicate=0;for(U32 j=0;j<count;j++)if(seen[j]==v)duplicate=1;if(!duplicate&&count<64){seen[count++]=v;dump(v);}}str("END_OBJECT\n");}
/* Bounded diagnostic reads; no writes to game memory. Object size is unknown,
   so these windows are raw observations, not validated class fields. */
static void memdump(const char* label,U64 a,U32 length){
 B b[16];str("MEMORY ");str(label);str(" address=");hx(a,16);str("\n");
 for(U32 i=0;i<length;i+=16){if(!rd(a+i,b,16)){str("READ_STOP ");hx(i,4);str("\n");break;}
 str("MEM ");hx(i,4);str(" ");for(int k=0;k<16;k++)hx(b[k],2);str("\n");}
 str("END_MEMORY\n");}
IMP int QueryPerformanceCounter(U64*); IMP int QueryPerformanceFrequency(U64*);
static B entries[65536];
static void map(U64 a,U32 off,U32 stride){
 B h[80],check[80],m[48]; U64 t0=0,t1=0,freq=0; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&t0);
 str("MAP offset=");hx(off,4);str(" stride=");hx(stride,2);str("\n");
 if(!rd(a+off,h,80)){str("ERROR header\n");return;}
 U64 ptr=u64(h); U32 num=u32(h+8),cap=u32(h+12),free=u32(h+52); U32 bits=u32(h+40); 
 str("HEADER ptr=");hx(ptr,16);str(" slots=");hx(num,8);str(" capacity=");hx(cap,8);str(" free=");hx(free,8);str(" bits=");hx(bits,8);str("\n");
 if(!ptr||!num||num>cap||cap>4096||num>sizeof(entries)/stride||free>num||bits<num||bits>4096||VirtualQuery((void*)ptr,m,48)!=48||u32(m+32)!=0x1000||u32(m+40)!=0x20000){str("ERROR invalid header\n");return;}
 if(!rd(ptr,entries,(U64)num*stride)||!rd(a+off,check,80)){str("ERROR read\n");return;}
 for(int j=0;j<80;j++)if(h[j]!=check[j]){str("ERROR header changed\n");return;}
 QueryPerformanceCounter(&t1);str("READ_TICKS ");hx(t1-t0,16);str(" FREQUENCY ");hx(freq,16);str("\n");
 /* Sparse allocation bitmap: inline storage at +0x10 or heap pointer at +0x20. */
 B bitmap[512]; U32 bytes=((bits+31)/32)*4; U64 bp=u64(h+32); if(bp){if(!rd(bp,bitmap,bytes)){str("ERROR bitmap\n");return;}}else{if(bytes>16){str("ERROR inline bitmap size\n");return;}for(U32 j=0;j<bytes;j++)bitmap[j]=h[16+j];}
 U32 active=0;for(U32 i=0;i<num;i++)if(bitmap[i/8]&(1u<<(i%8)))active++;
 str("ACTIVE ");hx(active,8);str("\n");if(active!=num-free){str("ERROR bitmap count mismatch\n");return;}
 for(U32 i=0;i<num;i++){if(!(bitmap[i/8]&(1u<<(i%8))))continue;str("ENTRY slot=");hx(i,4);str(" raw=");for(U32 j=0;j<stride;j++)hx(entries[i*stride+j],2);str("\n");}str("END_MAP\n");
}
static void target_code(U64 rva){
 str("TARGET_CODE RVA=");hx(rva,8);str("\n");
 if(rva<limit-base && exe(base+rva))dump(base+rva);
 str("END_TARGET_CODE\n");
}
static int private_readable(U64 a){B m[48];return a&&VirtualQuery((void*)a,m,48)==48&&u32(m+32)==0x1000&&u32(m+40)==0x20000&&!(u32(m+36)&0x101);}
static void layouts(U64 a,U32 bound,U32 off,int sample);
static void quest_root(void){
 const U64 ins[]={0x6AFA428,0x6AFA484,0x6AFA4E0,0x6AFA53C};
 U64 slot=base+0xA2E2590; B b[16];
 for(U32 i=0;i<4;i++){U64 a=base+ins[i];if(!exe(a)||!rd(a,b,7)||b[0]!=0x48||b[1]!=0x8b||b[2]!=0x0d||a+7+(int)u32(b+3)!=slot){str("QUEST_ROOT_REJECT instruction mismatch\n");return;}}
 if(slot>=limit||!rd(slot,b,8)){str("QUEST_ROOT_REJECT slot\n");return;} U64 root=u64(b);
 str("QUEST_GLOBAL slot=");hx(slot,16);str(" pointer=");hx(root,16);str("\n");
 if(!private_readable(root)){str("QUEST_ROOT_REJECT pointer\n");return;}
 B cls[8]; U32 sz=0;
 if(rd(root+16,cls,8)&&rd(u64(cls)+0x58,cls,8))sz=u32(cls);
 str("QUEST_ROOT_SIZE_CANDIDATE ");hx(sz,8);str("\n");
 if(sz>=0x3e8&&sz<=0x2000){memdump("QuestRoot_extended",root,sz&~15u);str("QUEST_STATUS_MAP_CANDIDATE\n");layouts(root,sz,0x3A0,0);}else str("QUEST_EXTENDED_REJECT size\n");
 memdump("QuestRoot_candidate",root,0x200);
 U32 followed=0;for(U32 off=0;off<0x200&&followed<16;off+=8){if(!rd(root+off,b,8))break;U64 v=u64(b);if(v==root||!private_readable(v)||(v&7))continue;str("QUEST_CHILD offset=");hx(off,4);str("\n");memdump("QuestChild_candidate",v,0x100);followed++;}
 const U64 calls[]={0x6AFA437,0x6AFA493,0x6AFA4EF,0x6AFA54B};
 for(U32 i=0;i<4;i++){U64 a=base+calls[i];if(exe(a)&&rd(a,b,5)&&b[0]==0xe8){U64 dst=a+5+(int)u32(b+1);if(exe(dst))target_code(dst-base);}}
}
static void deep_targets(void){
 str("DEEP_TARGETS code only; no invocation\n");
 const U64 targets[]={0x6AF96A8,0x6AF97A6,0x6AFA4C8,0x6AFA524,0x6AFA410,0x6AFA46C,0x6AFA580};
 for(U32 i=0;i<sizeof(targets)/sizeof(targets[0]);i++)target_code(targets[i]);
}
static void vtable_refs(const char* label,U64 a){B b[8]; if(!rd(a,b,8))return;U64 vt=u64(b);str("VTABLE_REFS ");str(label);str("\n");
 if(vt<base||vt>=limit)return;
 for(U32 i=0;i<48;i++){if(!rd(vt+8*i,b,8))break;U64 v=u64(b);if(exe(v)){str("VTABLE_SLOT ");hx(i,4);str(" RVA=");hx(v-base,8);str("\n");}}
 str("END_VTABLE_REFS\n");}
static void sid_candidate(U32 id){
 B ptr[8],e[32],txt[256];str("SID_CANDIDATE id=");hx(id,8);
 if(id>=262144u){str(" REJECT range\n");return;}
 U64 slot=base+0x0B129778ULL+(U64)(id/1024)*8;
 if(slot+8>limit||!rd(slot,ptr,8)||!private_readable(u64(ptr))||!rd(u64(ptr)+(U64)(id%1024)*32,e,32)){str(" REJECT entry\n");return;}
 U32 n=u32(e+8);if(!n||n>128||!rd(u64(e),txt,n*2)){str(" REJECT text\n");return;}
 str(" utf16=");for(U32 i=0;i<n*2;i++)hx(txt[i],2);str("\n");
}
static void case_sids(U64 a){B h[80],bm[512];if(!rd(a+0x340,h,80))return;U32 n=u32(h+8),bits=u32(h+40);if(n>4096||bits!=n||n>sizeof(entries)/16||!rd(u64(h),entries,n*16))return;U32 bytes=(bits+31)/32*4;if(u64(h+32)){if(!rd(u64(h+32),bm,bytes))return;}else{if(bytes>16)return;for(U32 i=0;i<bytes;i++)bm[i]=h[16+i];}for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8)))sid_candidate(u32(entries+i*16));const U32 anchors[]={337,340,341,349,316,334,319,203};for(U32 i=0;i<8;i++)sid_candidate(anchors[i]);}
static void manager(U64 a,int neighbors){
 map(a,0x2F0,16);map(a,0x340,16);
 if(neighbors){
 str("CANDIDATE_MAPS hypothesis only\n");
 map(a,0x80,16);map(a,0x140,12);map(a,0x190,12);map(a,0x1E0,12);map(a,0x230,16);map(a,0x280,16);map(a,0x398,24);map(a,0x3E8,24);
 memdump("manager_raw_unverified",a,0x400);
 }
}
static U64 sizeclasses[3]; static U32 sizes[3];
static int sourceidx(const char*label){const char*p=label+((label[0]=='S')?4:3);return p[0]=='C'?0:p[0]=='T'?1:p[0]=='A'?2:-1;}
static void sizescan(const char*label,U64 a){B b[16];str("CLASS_SIZE_CANDIDATE ");str(label);str(" address=");hx(a,16);str("\n");memdump(label,a,0x80);int idx=sourceidx(label);if(rd(a+0x58,b,8)){U32 n=u32(b),align=u32(b+4);str("SIZE_AT_58 ");hx(n,8);str(" ALIGN ");hx(align,8);str("\n");if(idx>=0&&n>=0x28&&n<=0x2000&&(align==4||align==8||align==16)){sizeclasses[idx]=a;sizes[idx]=n;}}}

/* Candidate sparse containers: validate allocation bitmap and header twice,
   then test plausible element widths against hash links and bucket bounds.
   No candidate is promoted to a known semantic field by size alone. */
static B layoutbuf[262144];
static void layouts(U64 a,U32 bound,U32 off,int sample){
 B h[80],h2[80],bm[512],m[48];
 str("LAYOUT offset=");hx(off,4);str("\n");
 if(off>bound||bound-off<80||!rd(a+off,h,80)){str("LAYOUT_REJECT bounds/header\n");return;}
 U64 ptr=u64(h),bp=u64(h+32); U32 n=u32(h+8),cap=u32(h+12),bits=u32(h+40),free=u32(h+52),buckets=u32(h+72);
 str("LAYOUT_HEADER slots=");hx(n,8);str(" capacity=");hx(cap,8);str(" free=");hx(free,8);str(" buckets=");hx(buckets,8);str("\n");
 if(!ptr||!n||n>cap||cap>4096||bits!=n||free>n||!buckets||buckets>8192||(buckets&(buckets-1))||VirtualQuery((void*)ptr,m,48)!=48||u32(m+32)!=0x1000||u32(m+40)!=0x20000){str("LAYOUT_REJECT header\n");return;}
 U32 bytes=(bits+31)/32*4; if(bp){if(!rd(bp,bm,bytes)){str("LAYOUT_REJECT bitmap\n");return;}}else{if(bytes>16){str("LAYOUT_REJECT inline bitmap\n");return;}for(U32 i=0;i<bytes;i++)bm[i]=h[16+i];}
 U32 active=0;for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8)))active++;
 if(active!=n-free){str("LAYOUT_REJECT active count\n");return;}
 const U32 widths[]={12,16,20,24,32,40,48,56,64,80,96,112,120,128,136,144,152,160,168,176,184,192,200,208,216,224,232,240,248,256};
 for(U32 w=0;w<sizeof(widths)/sizeof(widths[0]);w++){
 U32 stride=widths[w];if(off!=0x3A0 && (stride==120||stride>128))continue;if(n>sizeof(layoutbuf)/stride||!rd(ptr,layoutbuf,(U64)n*stride)||!rd(a+off,h2,80))continue;
 int stable=1;for(U32 j=0;j<80;j++)if(h[j]!=h2[j])stable=0;if(!stable){str("LAYOUT_REJECT changed header\n");return;}
 U32 good=0,maskmatch=0;for(U32 i=0;i<n;i++){if(!(bm[i/8]&(1u<<(i%8))))continue; B *e=layoutbuf+i*stride;U32 next=u32(e+stride-8),bucket=u32(e+stride-4);if(bucket<buckets&&(next==0xffffffffu||(next<n&&next!=i&&(bm[next/8]&(1u<<(next%8))))))good++;if(bucket==(u32(e)&(buckets-1)))maskmatch++;}
 str("LAYOUT_SCORE stride=");hx(stride,4);str(" valid_links=");hx(good,8);str(" active=");hx(active,8);str(" integer_hash_matches=");hx(maskmatch,8);str("\n");
 if(good!=active)continue;
 if(off==0x3A0 && stride==128){static U32 status[256];for(U32 z=0;z<256;z++)status[z]=0;for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8)))status[layoutbuf[i*stride+0x10]]++;for(U32 i=0;i<256;i++)if(status[i]){str("QUEST_STATUS_CANDIDATE value=");hx(i,2);str(" count=");hx(status[i],8);str("\n");}}
 str("LAYOUT_CANDIDATE stride=");hx(stride,4);str(sample?" sampled\n":" full\n");U32 emitted=0;
 for(U32 i=0;i<n;i++){if(!(bm[i/8]&(1u<<(i%8))))continue;if(sample&&emitted>=24)break;str("LAYOUT_ENTRY slot=");hx(i,4);str(" raw=");for(U32 j=0;j<stride;j++)hx(layoutbuf[i*stride+j],2);str("\n");emitted++;}
 str("END_LAYOUT_CANDIDATE\n");
 }
 str("END_LAYOUT\n");
}

static void region_children(U64 a){
 B h[80],h2[80],bm[8];static B buf[96*64];
 if(!rd(a+0x738,h,80))return;U32 n=u32(h+8),cap=u32(h+12),free=u32(h+52);U64 ptr=u64(h);
 if(!ptr||!n||n>64||n>cap||free>n||u32(h+40)!=n)return;
 U64 bp=u64(h+32);if(bp){if(!rd(bp,bm,(n+7)/8))return;}else for(U32 i=0;i<8;i++)bm[i]=h[16+i];
 if(!rd(ptr,buf,n*96)||!rd(a+0x738,h2,80))return;for(U32 i=0;i<80;i++)if(h[i]!=h2[i])return;
 U32 active=0;for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8)))active++;if(active!=n-free)return;
 U32 buckets=u32(h+72);if(!buckets||(buckets&(buckets-1)))return;
 for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8))){B*e=buf+i*96;U32 next=u32(e+88);if(u32(e+92)!=(u32(e)&(buckets-1))||(next!=0xffffffffu&&(next>=n||next==i||!(bm[next/8]&(1u<<(next%8))))))return;}
 for(U32 i=0;i<n;i++)if(bm[i/8]&(1u<<(i%8))){str("REGION_CHILD key=");hx(u32(buf+i*96),8);str("\n");layouts(ptr+i*96,96,8,0);}
}
static void raws(const char*label,U64 a){B b[8];int idx=sourceidx(label);str("RAW_CANDIDATE ");str(label);str("\n");if(idx<0||!sizes[idx]||!rd(a+0x10,b,8)||u64(b)!=sizeclasses[idx]){str("SKIP size or class identity not validated\n");return;}U32 n=sizes[idx];if(n>0x1000)n=0x1000; n&=~15u;memdump(label,a,n); vtable_refs(label,a);
 if(idx==2 && n==0x830){str("ANALYTICS_EXTENDED_CANDIDATES\n"); const U32 offsets[]={0x438,0x490,0x4E0,0x530,0x588,0x5D8,0x648,0x698,0x6E8,0x738,0x788,0x7D8};for(U32 i=0;i<sizeof(offsets)/sizeof(offsets[0]);i++)layouts(a,n,offsets[i],0);region_children(a);}
 if(idx==0 && sizes[idx]==0x358){str("CREATOR_CANDIDATES\n");const U32 offsets[]={0xA8,0x148,0x198,0x1E8,0x248};for(U32 i=0;i<sizeof(offsets)/sizeof(offsets[0]);i++)layouts(a,n,offsets[i],0);}
}
/* Extra manager snapshots: only read after matching the reflected class pointer. */
static U64 extra_class;
static void extra_scan(const char* label,U64 a){B b[8];U32 n,align;
 if(label[5]=='C'){extra_class=a;return;}
 U64 cl=extra_class;extra_class=0;
 str("EXTRA_MANAGER ");str(label);str("\n");
 if(!cl||!rd(a+16,b,8)||u64(b)!=cl||!rd(cl+0x58,b,8)){str("EXTRA_REJECT class\n");return;}
 n=u32(b);align=u32(b+4);if(n<0x28||n>0x1000||(align!=4&&align!=8&&align!=16)){str("EXTRA_REJECT size\n");return;}
 str("EXTRA_SIZE ");hx(n,8);str("\n");memdump(label,a,n&~15u);vtable_refs(label,a);
}

/* Bounded RIP-relative references in code candidates; no instruction execution. */
static void prototype_refs(U64 a){
 B b[256],v[8];U64 seen[12];U32 n=0;if(!rd(a,b,sizeof(b)))return;
 for(U32 i=0;i+7<=sizeof(b)&&n<12;i++){
  if(b[i]!=0x48||(b[i+1]!=0x8b&&b[i+1]!=0x8d)||(b[i+2]&0xc7)!=5)continue;
  U64 slot=a+i+7+(int)u32(b+i+3);if(slot<base||slot+8>limit||exe(slot)||!rd(slot,v,8))continue;
  int dup=0;for(U32 j=0;j<n;j++)if(seen[j]==slot)dup=1;if(dup)continue;seen[n++]=slot;
  str("PROTO_RIP_CANDIDATE site=");hx(a+i-base,8);str(" slot=");hx(slot-base,8);str(" op=");hx(b[i+1],2);str(" qword=");hx(u64(v),16);str("\n");
  memdump("ProtoGlobalSlot",slot,0x20);
  if(b[i+1]==0x8b&&private_readable(u64(v))&&!(u64(v)&7))memdump("ProtoGlobalPointee",u64(v),0x100);
 }
}
static void prototype_code(const char* label,U64 obj){
 B v[8],b[512]; U64 seen[16]; U32 n=0;
 str("PROTO_FUNCTION ");str(label);str(" object=");hx(obj,16);str("\n");
 if(!rd(obj+0xd8,v,8)||!exe(u64(v))){str("PROTO_REJECT native field\n");return;}
 U64 a=u64(v);str("PROTO_WRAPPER RVA=");hx(a-base,8);str("\n");dump(a);prototype_refs(a);
 if(!rd(a,b,sizeof(b))){str("PROTO_REJECT wrapper bytes\n");return;}
 /* Raw candidates, not an instruction decoder. All destinations are read only. */
 for(U32 i=0;i+5<=sizeof(b)&&n<16;i++){
  if(b[i]!=0xe8&&b[i]!=0xe9)continue;
  U64 dst=a+i+5+(int)u32(b+i+1);if(!exe(dst))continue;
  int dup=0;for(U32 j=0;j<n;j++)if(seen[j]==dst)dup=1;if(dup)continue;seen[n++]=dst;
  str("PROTO_BRANCH_CANDIDATE site=");hx(a+i-base,8);str(" opcode=");hx(b[i],2);str(" target=");hx(dst-base,8);str("\n");dump(dst);prototype_refs(dst);
 }
 str("END_PROTO_FUNCTION\n");
}
static U64 proto_cls;
static void prototype_object(const char*label,U64 a){
 B b[8],h[80];if(label[5]=='C'){proto_cls=a;return;}
 U64 cl=proto_cls;proto_cls=0;str("PROTO_OBJECT ");str(label);str("\n");
 if(!cl||!rd(a+16,b,8)||u64(b)!=cl||!rd(cl+0x58,b,8)){str("PROTO_REJECT class\n");return;}
 U32 n=u32(b),al=u32(b+4);if(n<0x28||n>0x1000||(al!=4&&al!=8&&al!=16)){str("PROTO_REJECT size\n");return;}
 str("PROTO_SIZE ");hx(n,8);str("\n");memdump(label,a,n&~15u);vtable_refs(label,a);
 /* Only the first 12 distinct private pointer windows inside the actual object. */
 U64 seen[12];U32 count=0;
 for(U32 off=0x28;off+8<=n&&count<12;off+=8){if(!rd(a+off,b,8))break;U64 dst=u64(b);if((dst&7)||dst==a||!private_readable(dst))continue;int dup=0;for(U32 j=0;j<count;j++)if(seen[j]==dst)dup=1;if(dup)continue;seen[count++]=dst;
 str("PROTO_CHILD offset=");hx(off,4);str("\n");memdump("ProtoChild",dst,0x100);}
 /* Report plausible sparse-map headers only, no guessing of record layouts. */
 for(U32 off=0x78;off+80<=n;off+=8){if(!rd(a+off,h,80))break;U32 slots=u32(h+8),cap=u32(h+12),bits=u32(h+40),free=u32(h+52),buckets=u32(h+72);if(!slots||slots>cap||cap>1000000||bits!=slots||free>slots||!buckets||buckets>2097152||(buckets&(buckets-1))||!private_readable(u64(h)))continue;str("PROTO_MAP_HEADER offset=");hx(off,4);str(" slots=");hx(slots,8);str(" free=");hx(free,8);str(" buckets=");hx(buckets,8);str("\n");}
 str("END_PROTO_OBJECT\n");
}


/* Manual-only map inspection. Raw observations, no inferred state or XP. */
static B wm_raw[4096],wm_array[131072];
static void wm_object(const char*label,U64 a){
 B h[24],c[8],check[16];str("WM_OBJECT ");str(label);str(" address=");hx(a,16);str("\n");
 if(!rd(a,h,24)||!rd(u64(h+16)+0x58,c,8)){str("WM_REJECT header\n");return;}
 U32 n=u32(c),al=u32(c+4);if(n<0x28||n>sizeof(wm_raw)||(al!=4&&al!=8&&al!=16)||!rd(a,wm_raw,n)||u64(wm_raw)!=u64(h)||u64(wm_raw+16)!=u64(h+16)){str("WM_REJECT size\n");return;}
 str("WM_SIZE ");hx(n,8);str(" CLASS ");hx(u64(h+16),16);str("\n");
 for(U32 i=0;i<n;i+=16){str("WM_RAW ");hx(i,4);str(" ");for(U32 j=0;j<16&&i+j<n;j++)hx(wm_raw[i+j],2);str("\n");}
 if(label[1]=='M'){
  /* Array headers are candidates only; dump multiple bounded widths separately. */
  for(U32 off=0x78;off+16<=n;off+=8){B*b=wm_raw+off;U64 ptr=u64(b);U32 count=u32(b+8),cap=u32(b+12);if(!count||count>4096||cap<count||cap>8192||!private_readable(ptr))continue;
   const U32 widths[]={4,8,12,16,24,32};for(U32 k=0;k<6;k++){U32 w=widths[k];if((U64)count*w>sizeof(wm_array)||!rd(ptr,wm_array,(U64)count*w)||!rd(a+off,check,16))continue;int same=1;for(int z=0;z<16;z++)if(check[z]!=b[z])same=0;if(!same)continue;
    str("WM_ARRAY_CANDIDATE offset=");hx(off,4);str(" stride=");hx(w,2);str(" count=");hx(count,8);str("\n");for(U32 j=0;j<count;j++){str("WM_ROW ");hx(j,4);str(" ");for(U32 z=0;z<w;z++)hx(wm_array[j*w+z],2);str("\n");}str("WM_ARRAY_END\n");
   }
  }
 }
 str("WM_OBJECT_END\n");
}

int DllMain(H h,U32 r,void*p){return 1;}
__declspec(dllexport) int luaopen_amp_native(void*L){pos=0;extra_class=0;proto_cls=0;for(int j=0;j<3;j++){sizes[j]=0;sizeclasses[j]=0;}U32 n=0;H f;B b[64];base=(U64)GetModuleHandleW(0);limit=0;if(!paths((const W*)L"\\Stalker2\\Saved\\AMP_native_request.txt"))return 0;f=CreateFileW(path,0x80000000,7,0,3,0x80,0);if(f==(H)-1)return 0;int ok=ReadFile(f,req,sizeof(req)-1,&n,0);CloseHandle(f);if(!ok)return 0;req[n]=0;str("AMP native 0.9.16\nMODULE_BASE ");hx(base,16);str("\n");if(rd(base,b,64)&&b[0]=='M'&&b[1]=='Z'){U32 off=u32(b+60);if(off<0x100000&&rd(base+off,b,64)&&u32(b)==0x4550&&b[24]==0x0b&&b[25]==2){U32 sz;if(rd(base+off+24+56,&sz,4)&&sz>0&&sz<0x80000000)limit=base+sz;}}str("MODULE_END ");hx(limit,16);str("\n");if(limit && limit-base==0xb972000ULL){const char*p=req;for(int i=0;i<32&&*p;i++){char label[64];int j=0;while(*p&&*p!=' '&&*p!='\n'&&j<63)label[j++]=*p++;label[j]=0;if(*p!=' ')break;p++;U64 a=readhex(&p);while(*p&&*p!='\n')p++;if(*p)p++;if(a){if(label[0]=='W')wm_object(label,a);else if(label[0]=='P'&&label[1]=='F')prototype_code(label,a);else if(label[0]=='P'&&label[1]=='O')prototype_object(label,a);else if(label[0]=='E')extra_scan(label,a);else if(label[0]=='Q')quest_root();else if(label[0]=='D')deep_targets();else if(label[0]=='M'){manager(a,label[7]=='M');if(label[7]=='C')case_sids(a);}else if(label[0]=='S')sizescan(label,a);else if(label[0]=='R')raws(label,a);else {inspect(label,a); if(label[0]=='G' && label[3]=='P') { target_code(0x6AF96A8); }}}}}else str("ERROR unsupported image size or invalid PE\n");str("END\n");if(paths((const W*)L"\\Stalker2\\Saved\\AnalyticsManagerProbe_0.9.16_native.log")){f=CreateFileW(path,0x40000000,1,0,2,0x80,0);if(f!=(H)-1){WriteFile(f,out,pos,&n,0);CloseHandle(f);}}return 0;}
/* Live collector: independent buffer, no disk access in tick. */
static U64 live_addr,live_class,live_vtable,live_freq,live_n,live_bad,live_sum,live_max,live_over1ms;
static U64 last[16]; static int live_have; static U32 logpos; static char livelog[8388608];
static B liveentries[65536], livebitmap[512]; static U32 live_slots;
static void ls(const char*s){while(*s&&logpos<sizeof(livelog)-1)livelog[logpos++]=*s++;}
static void dec(U64 v){char b[24];int n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n){char s[2]={b[--n],0};ls(s);}}
static void field(const char*s,U64 v){ls(" ");ls(s);ls("=");dec(v);}
static int snap(U32 off,U32 stride,U32 *count){B h[80],h2[80];if(off+80>0x830||!rd(live_addr+off,h,80))return 0;U32 n=u32(h+8),cap=u32(h+12),bits=u32(h+40),free=u32(h+52);U64 ptr=u64(h),bp=u64(h+32);if(n>cap||cap>4096||bits!=n||free>n||n>sizeof(liveentries)/stride)return 0;*count=n-free;live_slots=n;if(!n)return 1;if(!ptr||!rd(ptr,liveentries,(U64)n*stride))return 0;U32 bytes=(bits+31)/32*4;if(bp){if(!rd(bp,livebitmap,bytes))return 0;}else{if(bytes>16)return 0;for(U32 i=0;i<bytes;i++)livebitmap[i]=h[16+i];}if(!rd(live_addr+off,h2,80))return 0;for(int i=0;i<80;i++)if(h[i]!=h2[i])return 0;U32 c=0,buckets=u32(h+72);if(!buckets||buckets>8192||(buckets&(buckets-1)))return 0;for(U32 i=0;i<n;i++)if(livebitmap[i/8]&(1u<<(i%8))){c++;B*e=liveentries+i*stride;U32 next=u32(e+stride-8),bucket=u32(e+stride-4);if(bucket>=buckets||(next!=0xffffffffu&&(next>=n||next==i||!(livebitmap[next/8]&(1u<<(next%8))))))return 0;if(off!=0x738&&bucket!=(u32(e)&(buckets-1)))return 0;}return c==*count;}
static int active_slot(U32 i){return (livebitmap[i/8]&(1u<<(i%8)))!=0;}
static U32 liveids[18],liveweights[18];
static U64 species[91],previous_species[91],rollbacks;
static U64 pending[16],pending_species[91],held,commits,partial;
static unsigned stable; static int waiting;
/* Bridge uses only C function result counts. Lua passes 15 dummy arguments;
   returning N (0..15) returns N of those existing arguments, no Lua API calls.
   Same game-thread callback owns begin/read/end, no Lua state dereference. */
static U64 bridge_rev,bridge_ack,bridge_frame_rev,bridge_values[16],bridge_frames;
static unsigned bridge_cursor; static int bridge_open,bridge_ack_valid;
static U64 callback_begin,callback_sum,callback_max,callback_n,callback_slow;
__declspec(dllexport) int luaopen_amp_bridge(void*L){return 7;}
__declspec(dllexport) int luaopen_amp_bridge_zero(void*L){return 0;}
__declspec(dllexport) int luaopen_amp_bridge_reset(void*L){bridge_open=0;bridge_ack_valid=0;return 0;}
__declspec(dllexport) int luaopen_amp_bridge_begin(void*L){bridge_open=0;if(!live_have||(bridge_ack_valid&&bridge_ack==bridge_rev))return 0;for(int i=0;i<16;i++)bridge_values[i]=last[i];bridge_frame_rev=bridge_rev;bridge_cursor=0;bridge_open=1;return 1;}
__declspec(dllexport) int luaopen_amp_bridge_next(void*L){if(!bridge_open||bridge_cursor>=256)return 0;unsigned i=bridge_cursor++;return (int)((bridge_values[i/16]>>((i%16)*4))&15);}
__declspec(dllexport) int luaopen_amp_bridge_end(void*L){int ok=bridge_open&&bridge_cursor==256&&bridge_frame_rev==bridge_rev;bridge_open=0;if(ok){bridge_ack=bridge_frame_rev;bridge_ack_valid=1;bridge_frames++;}return ok;}
__declspec(dllexport) int luaopen_amp_callback_begin(void*L){callback_begin=0;QueryPerformanceCounter(&callback_begin);return 0;}
__declspec(dllexport) int luaopen_amp_callback_end(void*L){U64 now=0;if(callback_begin&&QueryPerformanceCounter(&now)&&now>=callback_begin){U64 dt=now-callback_begin;callback_sum+=dt;callback_n++;if(dt>callback_max)callback_max=dt;if(live_freq&&dt>live_freq/1000)callback_slow++;}callback_begin=0;return 0;}
static const char* speciesname(U32 w){switch(w){case 5:return "Tushkan";case 10:return "Rat";case 15:return "Blinddog";case 20:return "Flesh";case 25:return "Boar";case 27:return "MoldyBlinddog";case 30:return "Snork";case 35:return "Bloodsucker";case 40:return "Poltergeist";case 50:return "PseudoDog";case 55:return "Bayun";case 60:return "Deer";case 65:return "Burer";case 70:return "Controller";case 75:return "Pseudogiant";case 80:return "Object68";case 85:return "Chimera";case 90:return "JadedChimera";default:return 0;}}
static int reward(U32 w){switch(w){case 5:case 10:return 1;case 15:return 2;case 20:return 3;case 25:return 4;case 30:return 5;case 35:case 40:return 10;case 50:return 6;case 55:return 8;case 65:return 20;case 70:return 25;case 75:return 50;case 85:return 40;case 27:return 4;case 60:return 50;case 80:case 90:return 100;default:return -1;}}
/* Ordered kill experiment: compare validated complete maps, never infer labels. */
static U32 seq_ids[4096],seq_vals[4096],seq_n,seq_old_ids[4096],seq_old_vals[4096],seq_old_n;
static U32 seq_hash[8192];static U64 seq_total,seq_events;static int seq_have,seq_blocked,seq_notice;
static void seq_reset(void){seq_n=seq_old_n=0;seq_total=seq_events=0;seq_have=seq_blocked=seq_notice=0;}
static void seq_sid(U32 id){B ptr[8],e[32],txt[256];U64 a=(U64)GetModuleHandleW(0);if(id>=262144u)return;U64 slot=a+0x0B129778ULL+(U64)(id/1024)*8;if(!rd(slot,ptr,8)||!private_readable(u64(ptr))||!rd(u64(ptr)+(U64)(id%1024)*32,e,32))return;U32 n=u32(e+8);if(!n||n>128||!rd(u64(e),txt,n*2))return;const char*h="0123456789ABCDEF";ls(" sid_candidate_utf16=");for(U32 i=0;i<n*2;i++){char b[3]={h[txt[i]>>4],h[txt[i]&15],0};ls(b);}}
static U32 seq_slot(U32 id){return (id*2654435761u)&8191u;}
static void seq_sample(U64 total){if(seq_blocked)return;if(!seq_have){seq_have=1;seq_notice=1;ls("KILL_BASELINE");field("total",total);ls("\n");goto commit;}if(total==seq_total&&seq_n==seq_old_n){U32 i=0;for(;i<seq_n;i++)if(seq_ids[i]!=seq_old_ids[i]||seq_vals[i]!=seq_old_vals[i])break;if(i==seq_n)return;}
 for(U32 i=0;i<8192;i++)seq_hash[i]=0;for(U32 i=0;i<seq_old_n;i++){U32 h=seq_slot(seq_old_ids[i]);while(seq_hash[h])h=(h+1)&8191u;seq_hash[h]=i+1;}
 U32 changes=0,matched=0;U64 increases=0;int negative=0;for(U32 i=0;i<seq_n;i++){U32 h=seq_slot(seq_ids[i]);while(seq_hash[h]&&seq_old_ids[seq_hash[h]-1]!=seq_ids[i])h=(h+1)&8191u;U32 old=seq_hash[h]?seq_old_vals[seq_hash[h]-1]:0;if(seq_hash[h])matched++;if(seq_vals[i]!=old){changes++;if(seq_vals[i]<old)negative=1;else increases+=(U64)seq_vals[i]-old;}}
 if(negative||matched!=seq_old_n||total<seq_total||increases!=total-seq_total){ls("KILL_SEQUENCE_INVALIDATED map rollback or rekey; stop and restart\n");seq_blocked=1;seq_notice=1;return;}
 if(changes){seq_events++;seq_notice=1;ls(changes==1&&increases==1?"KILL_EVENT":"KILL_AMBIGUOUS");field("event",seq_events);field("poll",live_n);field("total",total);field("delta",increases);ls("\n");for(U32 i=0;i<seq_n;i++){U32 h=seq_slot(seq_ids[i]);while(seq_hash[h]&&seq_old_ids[seq_hash[h]-1]!=seq_ids[i])h=(h+1)&8191u;U32 old=seq_hash[h]?seq_old_vals[seq_hash[h]-1]:0;if(seq_vals[i]!=old){ls("KILL_ID");field("id",seq_ids[i]);field("before",old);field("after",seq_vals[i]);field("delta",seq_vals[i]-old);seq_sid(seq_ids[i]);ls("\n");}}}
 commit:seq_total=total;seq_old_n=seq_n;for(U32 i=0;i<seq_n;i++){seq_old_ids[i]=seq_ids[i];seq_old_vals[i]=seq_vals[i];}}
__declspec(dllexport) int luaopen_amp_sequence_ready(void*L){return seq_have&&!seq_blocked?1:0;}
__declspec(dllexport) int luaopen_amp_sequence_skip(void*L){if(seq_have&&!seq_blocked){ls("USER_SKIP after_event=");dec(seq_events);ls("\n");}return 0;}

/* Session-local cache. Invalidate on any kill-map decrease/rekey or load hold.
   Unknown names retain the original 8 XP; no unverified rank inference. */
static B sid_cache[262144]; static int sid_anchored;
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int prefix(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return !*b;}
static int suffix(const char*a,const char*b){U32 n=0,m=0,k;while(a[n])n++;while(b[m])m++;k=n;while(k&&a[k-1]>='0'&&a[k-1]<='9')k--;if(k<n&&k&&a[k-1]=='_')n=k-1;if(n<m)return 0;for(k=0;k<m;k++)if(a[n-m+k]!=b[k])return 0;return 1;}
static U32 esr_image_size;
static U64 esr_sid_rva=0xB129778ULL,esr_quest_rva=0xA2E2590ULL,esr_quest_ins=0x6AFA428ULL;
static int esr_profile(U32 size,U32 stamp,U32 checksum){
 if(size==0xb972000&&stamp==0x669e7755&&checksum==0xa6ccd68){esr_image_size=size;esr_sid_rva=0xB129778ULL;esr_quest_rva=0xA2E2590ULL;esr_quest_ins=0x6AFA428ULL;return 1;}
 if(size==0xb954000&&stamp==0x2b1aeebf&&checksum==0xa6b31ee){esr_image_size=size;esr_sid_rva=0xB10F588ULL;esr_quest_rva=0xA2C8610ULL;esr_quest_ins=0x6B088DCULL;return 2;}return 0;}
static int read_sid(U32 id,char*out){B ptr[8],e[32],txt[256];U64 a=(U64)GetModuleHandleW(0);if(id>=262144u)return 0;U64 slot=a+esr_sid_rva+(U64)(id/1024)*8;if(!rd(slot,ptr,8)||!private_readable(u64(ptr))||!rd(u64(ptr)+(U64)(id%1024)*32,e,32))return 0;U32 n=u32(e+8);if(n<2||n>128||!rd(u64(e),txt,n*2)||txt[2*n-2]||txt[2*n-1])return 0;for(U32 i=0;i<n-1;i++){B c=txt[i*2];if(txt[i*2+1]||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;out[i]=c;}out[n-1]=0;return 1;}
/* Encoded: 1..13 = nonmutant XP+1; 51+128 = collar mutant. */
static const char* named_catalog[]={"Agata","Akob","Akopan","Alf","Amadej","AndruhaGiblyj","AntonMarusin","Anton_marusin","Arkan","Artur_peregaz","Asen","AspirantGalagan","AspirantKopylov","AspirantMakarenko","AspirantNazarenko","Assistent_suhov","Assistent_zubko","Atlas","Baan","Badan","Bagdad","Bandit_vlados","Barik","Barmen","Bata","Bedlam","BesenyjStas","Bespredel","Bezumnyj_vartovec","Bolt","Bora_galuska","BorisTrezvyjPisarcuk","Boris_trezvyj_pisarcuk","Boroda","Bridz","Brodaga","Bronevoj","Buran","BusaGorobec","CapitanBojko","Casovoj_sagienko","Cerber","Cernozem","Ces","Cipollino","Cirok","Cypa","DLC01_FreedomBarka","DLC01_MavkaBoss","DLC01_ZulusBoss","DLC01_ZulusMate","DLC01__barabas_0","DLC01_agen_0","DLC01_aleks_blic_0","DLC01_ancik_drobys_0","DLC01_ancik_gajka_0","DLC01_andrej_vol_0","DLC01_angel_0","DLC01_anton_mikser_0","DLC01_arbitr_0","DLC01_arik_tuman_0","DLC01_artrit_0","DLC01_artur_vinner_0","DLC01_aryj_0","DLC01_asma_0","DLC01_assistent_chadikov_0","DLC01_assistent_drankovych_0","DLC01_azot_0","DLC01_azot_1","DLC01_azot_2","DLC01_azot_MQ11","DLC01_azot_yaniv","DLC01_bethoven_0","DLC01_bilonizhko_0","DLC01_bira_0","DLC01_bobrov_0","DLC01_bobrov_SQ07","DLC01_boda_fiksa_0","DLC01_bolshak_0","DLC01_bomber_0","DLC01_bora_gann_0","DLC01_bora_tehasec_0","DLC01_bos_0","DLC01_brajnin_0","DLC01_brajnin_SQ07","DLC01_bulat_0","DLC01_bulat_SQ07","DLC01_caplis_0","DLC01_cehov_0","DLC01_ceroki_0","DLC01_crocus_0","DLC01_cur_0","DLC01_dana_bitl_0","DLC01_dendi_0","DLC01_denis_kull_0","DLC01_denni_haund_0","DLC01_dima_ozog_0","DLC01_dimon_suba_0","DLC01_docent_nagashenko_0","DLC01_doktor_grigorenko_0","DLC01_dzen_0","DLC01_egor_hlopuska_0","DLC01_endru_briz_0","DLC01_endspil_0","DLC01_erudit_0","DLC01_faer_0","DLC01_faraday1_0","DLC01_fenrir_0","DLC01_fudzi_0","DLC01_garpun_0","DLC01_garri_fol_0","DLC01_gejmer_0","DLC01_gembel_0","DLC01_general_tacenko_0","DLC01_geograf_0","DLC01_gera_ciz_0","DLC01_gnat_botalo_0","DLC01_godo_0","DLC01_goliaf_0","DLC01_gollandec_0","DLC01_gosa_ksiva_0","DLC01_griha_kumar_0","DLC01_grot_0","DLC01_gudbaj_0","DLC01_gudvin_0","DLC01_gumorok_0","DLC01_gumorok_1","DLC01_hirurg_0","DLC01_horiv_0","DLC01_hortica_0","DLC01_hrom_0","DLC01_igor_foks_0","DLC01_ila_som_0","DLC01_kajf_0","DLC01_kap_usatij_0","DLC01_kapellan_0","DLC01_kapitan_fesenko_0","DLC01_kapitan_komissarov_0","DLC01_kapitan_varchuk_0","DLC01_kapitan_volkov_0","DLC01_karma_0","DLC01_kastro_0","DLC01_katok_0","DLC01_kazeev_0","DLC01_kazeev_SQ07","DLC01_kefir_0","DLC01_kelt_0","DLC01_kil_0","DLC01_kira_fitil_0","DLC01_kislyj_0","DLC01_kola_rybak_0","DLC01_kola_sinner_0","DLC01_kola_soprano_0","DLC01_kola_traven_0","DLC01_kolan_tycka_0","DLC01_kolba_0","DLC01_komandir_sklar_0","DLC01_kontrakt_0","DLC01_kopot_0","DLC01_kosta_dzeb_0","DLC01_kosta_lotos_0","DLC01_kredo_0","DLC01_krit_0","DLC01_krokodil_0","DLC01_kvin_0","DLC01_latnyj_0","DLC01_leha_biven_0","DLC01_leha_pika_0","DLC01_lejt_sorel_0","DLC01_lejtenant_baranov_0","DLC01_lejtenant_blatin_0","DLC01_lejtenant_buncuk_0","DLC01_lejtenant_curin_0","DLC01_lejtenant_kampana_0","DLC01_lejtenant_komkov_0","DLC01_lejtenant_kozuh_0","DLC01_lejtenant_molotko_0","DLC01_lejtenant_pusko_0","DLC01_lejtenant_raboj_0","DLC01_lejtenant_sklar_0","DLC01_lejtenant_slahtov_0","DLC01_lejtenant_ugarov_0","DLC01_lejtenant_vira_0","DLC01_lejtenant_zaharcuk_0","DLC01_lena_glist_0","DLC01_leo_skiv_0","DLC01_leva_rut_0","DLC01_levcik_avtomat_0","DLC01_lim_0","DLC01_loop_0","DLC01_lukas_0","DLC01_lyzna_0","DLC01_macete_0","DLC01_major_cepurnoj_0","DLC01_major_remizenko_0","DLC01_major_zabuga_0","DLC01_maks_vizen_0","DLC01_makson_cepuha_0","DLC01_marabu_0","DLC01_maunt_0","DLC01_mavka_0","DLC01_mayo_0","DLC01_mazut_Combat_MQ11","DLC01_mazut_MQ11_Technic","DLC01_misa_sajfer_0","DLC01_mokrica_0","DLC01_nik_voron_0","DLC01_nord_0","DLC01_oleg_mizer_0","DLC01_pancer_0","DLC01_paranoik_0","DLC01_paris_0","DLC01_peta_dzaga_0","DLC01_petka_soroh_0","DLC01_piton_0","DLC01_placeholder_npc_one_0","DLC01_placeholder_npc_three_0","DLC01_placeholder_npc_two_0","DLC01_polkovnik_golub_0","DLC01_polkovnik_kosmac_0","DLC01_polkovnik_kravcov_0","DLC01_port_0","DLC01_prap_sapran_0","DLC01_professor_akimenko_0","DLC01_professor_taumin_0","DLC01_rad_bortnik_0","DLC01_rad_gracik_0","DLC01_rad_kahovnik_0","DLC01_rad_steblina_0","DLC01_rad_usik_0","DLC01_rad_venincuk_0","DLC01_radovoj_amadia_0","DLC01_radovoj_bilyakov_0","DLC01_radovoj_gross_0","DLC01_radovoj_gutierrez_0","DLC01_radovoj_kulis_0","DLC01_radovoj_langus_0","DLC01_radovoj_temnikov_0","DLC01_radovoj_tolocko_0","DLC01_radovoj_vang_0","DLC01_radovoj_vasylko_0","DLC01_radovoj_zincenko_0","DLC01_raul_matador_0","DLC01_rodeo_0","DLC01_roma_pauk_0","DLC01_romka_serif_0","DLC01_rubin_0","DLC01_rukav_0","DLC01_rzavyj_0","DLC01_sajko_0","DLC01_sakal_0","DLC01_sana_krytyj_0","DLC01_sana_kurer_0","DLC01_sanco_0","DLC01_santa_0","DLC01_sanyachief_0","DLC01_sanyapirat_0","DLC01_sariv_0","DLC01_saska_caga_0","DLC01_saza_0","DLC01_sedoj_0","DLC01_sekunda_0","DLC01_sena_mun_0","DLC01_serega_dizel_0","DLC01_serzant_bujnov_0","DLC01_serzant_bulba_0","DLC01_serzant_farin_0","DLC01_serzant_gorcak_0","DLC01_serzant_grazev_0","DLC01_serzant_gurza_0","DLC01_serzant_gurza_Combat_MQ11","DLC01_serzant_gvozdko_0","DLC01_serzant_kameneckij_0","DLC01_serzant_kolesnik_0","DLC01_serzant_koontz_0","DLC01_serzant_kurcatov_0","DLC01_serzant_kutasenko_0","DLC01_serzant_rybin_0","DLC01_serzant_svarc_0","DLC01_serzant_veres_0","DLC01_serzant_zerd_0","DLC01_si_cetyre_0","DLC01_skarabej_0","DLC01_skoba_0","DLC01_skvoznak_0","DLC01_slim_0","DLC01_slough_0","DLC01_sold_aguero_0","DLC01_sold_bajdzarov_0","DLC01_sold_cvigun_0","DLC01_sold_pancenko_0","DLC01_sold_rakituk_0","DLC01_soldat_antonenko_0","DLC01_soldat_ceh_0","DLC01_soldat_dobryakov_0","DLC01_soldat_fomin_0","DLC01_soldat_korner_0","DLC01_soldat_rybij_0","DLC01_soldat_utkin_0","DLC01_soldat_zincuk_0","DLC01_sotna_0","DLC01_spatel_0","DLC01_st_karpov_0","DLC01_st_lajko_0","DLC01_starsina_topolnickij_0","DLC01_starsinaprauda_0","DLC01_stefan_tuse_0","DLC01_stilet_0","DLC01_stok_0","DLC01_suslov_0","DLC01_suslov_1","DLC01_tesak_0","DLC01_tima_grizli_0","DLC01_timur_drimer_0","DLC01_tisenko_0","DLC01_toha_hohula_0","DLC01_toha_siga_0","DLC01_tolik_akor_0","DLC01_tomas_sojka_0","DLC01_trasser_0","DLC01_triskacka_0","DLC01_troj_0","DLC01_urka_snyr_0","DLC01_ursin_0","DLC01_valik_dzun_0","DLC01_valik_pogremuha_0","DLC01_valikkantri_0","DLC01_vana_mednyj_0","DLC01_vasa_ajris_0","DLC01_vasok_neptun_0","DLC01_vena_klaksa_0","DLC01_vena_striz_0","DLC01_verin_0","DLC01_vetal_hanter_0","DLC01_veza_0","DLC01_veza_1","DLC01_vita_flesbek_0","DLC01_vita_kobza_0","DLC01_vita_kulis_0","DLC01_vita_polak_0","DLC01_vitala_garaz_0","DLC01_vojnic_0","DLC01_volf_0","DLC01_vova_kes_0","DLC01_vova_lepila_0","DLC01_vovabayker_0","DLC01_vydra_0","DLC01_wave_0","DLC01_zefir_0","DLC01_zora_baklan_0","DLC01_zora_ferz_0","DLC01_zul_azimut_0","DLC01_zulus_0","DLC01_zuravl_0","DLC01_zveno_0","DadkaAr","Dajver","Dana_konserva","Ded_taras","DenaDikij","Denis_vorobev","Deniska","Dervis","Devatyj","DimaKrot","Dizel","Docent","DocentPopov","DocentRatkovskij","DocentTolstolis","Docent_uvarov","Dok","DoktorVlasenko","DoktorZajcev","Doktor_dalin","Doktor_kajmanov","Doktor_krivenko","Doktor_vavilov","Drevko","Dukat","Dymok","Dzamper","Edkov","Eger","EgorDesatka","EgorSuhanov","Evgen_luk","Fakel","Fanat","Faust","FaustClone_Monolith","Favn","FedaTrapej","FedorKiricenko","Fila","Fila_trus","Filimon","Filin","Fima_neverasij","Finik","Fitil","Foks","Fomka","Garik","GarikFantom","GarikTvojdodyr","Gavaec","GenaStift","GeneralVoronin","General_sulga","GepaKrokodil","Gerc","Gnutyj","Golova","Gosa_zurba","Grifel","Grigorij_dankov","Grisa_borec","Grisa_valenok","Guron","Gusar","Gvozd","Hara","Hmuryj","Hobot","Holod","HomaVodolaz","Homak","HomakM","Hors","Hrus","Hudoznik","Hudoznik1","Inzener_belaev","Ivan_kurgan","Kadet","Kamys","KapitanCerkvin","Kapitan_filatov","Kapitan_suhin","Kapusta","Karas","Kardan","Kastet","Kir","Kira","Kirpic","Klen","Kobzar","KolaSlonenok","KolaZaac","Kola_himik","Koldun","KoldunM","Komar","Konder","Korcnoj","Koren","Kosej","Kosoj","Kosta_nalyv","Kostoprav","Kostyl","Kozyr","Krest","Krucenyj","Kucer","Kupon","Kuvet","Kuza","Kuza_pobeguncik","Laborant_babic","Laborant_fearon","Landys","LehaPartizan","LehaStyr","LehaSuhoputnyj","Leha_fart","LejtenanKoptickij","LejtenantFedorcuk","LejtenantOstas","LejtenantParhomenko","LejtenantSosnickij","LejtenantSterev","LejtenantSvager","Lejtenant_bojcuk","Lejtenant_budnik","Lejtenant_novak","Lejtenant_rogoznik","Lejtenant_roman_venik","Lejtenant_skoryj","Lejtenant_smirnov","Lejtenant_stepan_cobitko","LejtenantlKozimkov","LenaPont","LenaSprot","Lena_vist","Lesij","Lesnik","Lesya","Lihoj","Linza","LinzaM","Livsi","Lokot","Los","Lukic","Lysyj","Lyznik","Magnit","MajorGrigorcenko","Major_dvorenkov","Major_garmata","Maks","MaksSubbota","MaksVahter","Malava","Malek","Mars","Martyn","Mastif","Matius","Mavr","Medik_s_ikara","Merlin","Micman","Mif","MihaMacete","Miha_kovboj","Mikluha","MisaMuha","Misa_bokser","Misa_prohorov","Mitaj","Mitek_botvina","MladsijLejtenantResetko","Mol","Mor","Morz","Naparnik","Narkoz","Neman","Nestor","NikitaVyazov","Nikitos","Noj","Novicok","Obormot","OlegVyska","Opanas_urkagan","PasaKaban","Pasa_obrez","Pastet","Pers","PetaErs","PetrOtec","Petruska","Piavka","Plastun","Platon","Podoroznik","Polak","PolkovnikBorodulin","PolkovnikVazemskij","Polkovnik_korsunov","Pomidor","Portnoj","Povar","PowerPlug_Pripyat","Priklad","Pripoj","ProfessorAvramenko","ProfessorFursak","ProfessorGrecisin","ProfessorMalysev","ProfessorRazumovskij","ProfessorSenavskij","ProfessorStrumilo","Professor_dvupalov","Professor_lodocka","Professor_ozerskij","Professor_sulgin","Provodnik","Puzyr","Radon","RadovojAsenskij","RadovojBogdanuk","RadovojBurov","RadovojDodov","RadovojKotc","RadovojKozlov","RadovojKratenko","RadovojKrutov","RadovojKuzmenko","RadovojMironov","RadovojPolanskij","RadovojSkrebko","RadovojSmerdenko","RadovojStepanov","RadovojStorozko","RadovojStrobakov","RadovojStrober","RadovojSuprunenko","RadovojVasilev","RadovojVolnov","RadovojVorobev","RadovojZizko","Radovoj_gorpinic","Radovoj_pilipenko","Radovoj_polanskij","Radovoj_simirenko","Radovoj_voronkov","Radovoj_zernov","Raf","Raha","RanenyjMonolitovec","Rihter","Rodionov","Rosa","Rover","Rudik","Rulon","Ruzvelt","SQ81_Boroda","Sah","SanekPula","Sapa","Sasa_lazar","SaskaPoltisok","Sastnyj","Satun","Savoj","Selest","Sema_Kopac","Semen_dubnyj","Sena_korosta","Serega_baget","SergeantBatalov","SergeantKoval","SergejBezuglyj","Sergej_bezuglyj","SerzEremeev","SerzHoteev","SerzantBelous","SerzantCindaev","SerzantHot","SerzantIonesku","SerzantKolobko","SerzantLebedev","SerzantMihajlov","SerzantOhrimcuk","SerzantPankov","SerzantSerbak","SerzantVojtic","Serzant_fomin","Serzant_goreckij","Serzant_petrusenko","Serzant_ranko","Serzant_serbak","Serzant_simanskij","Serzant_zarecnyj","Sidorovic","Silo","Silok","Sinaj","Sinak","Sip","Sivyj","Slava_portnoj","Slavka_tihij","Smel","Solovej","Soska","Sram","Star","Starevsik","Starik","StarsijSerzantNikitin","StarsijSerzantVolosko","Starsij_serzant_nikitin","Stefan","Stepsel","Stil","Strelok","Styr","Sugai","Suhoj","Sultan","Sum","Surup","Sustryj","Svat","Sved","Syc","Termos","Tihij","Timur_vdovidcenko","Tkacenko","TohaCerepaha","Toha_seben","Tola_dikij","Tolik_sliva","Turist","Udav","Udzin","UrecUdalec","Usta","Utes","Utug","Vala_rybnik","Valera_tekila","Valik_francuz","Valun","VanyaManul","Varan","Varik","VasaKompas","VasaPank","VasilKucij","Vasilek","Veksel","Venka_zivcik","Veter","Vetos_balaban","Vetrov","Videnie","Vilgelm","Vita_poltoraska","Vita_zban","VitalaMorak","VitalijStopkaOvcinnikov","Vitek_sapka","VladAsnyj","Volk","VovaAmalgama","VovaSacok","Vovcik","Zahar_kosak","Zanoza","Zapasnoj","ZekaSvetlyj","ZeleznyjMakarov","Zeltok","Zemela","ZenekDedko","Zenit","Zlatous","Zmeevik","Zora_krot","Zorik","Zukovskij","Zulus","Zveroboj","adik_pedal_0","adruha_voronoj","agava","ago_0","alabaj_0","aleks_eksn_0","aleks_fraj_0","aleks_lesnik_0","aleks_moffat","ales_bavaria_0","an_sturm_0","andruha_blednyj_0","andruha_dvoecka_0","anton_cernovoj","aremca_0","arhip_lisajnik_0","arik_mangust_0","arik_okun","arik_sipuha_0","arik_zuza_0","arkasa_silo","arl_0","arni","artem_livnyj","artem_podvodnik_0","artur_lapa_0","askold","aslan_mordoboj","aspirant_desatov","aspirant_serba_0","assistent_kurilcik_0","assistent_medulin_0","assistent_zaremba_0","azbuka_0","banan","bandit_svory_1","banketnyj","bas_0","bazanuk","bazar","berc_0","bereza_0","bes_0","bison_0","boda_mutnyj","boda_varenyj_0","bogdan_mehanik","bolotnyj_doktor_0","bolsoj_den","bora_brom_0","bora_koleso_0","bora_kranolom","bora_sina","bora_strunnik_0","buben","bugor","buldog_0","byk","byna","cajnataun_0","capa_hmuryj_0","ceba","cekan","centurion","ceremuha","cerep_0","cernyh_0","cernysov_1","cervonec","cetvertyj","cezar","ciba_0","cistyj_0","dada_lena","dana_kolumb_0","dana_ponuryj_0","dantist","darvin","ded_padluk","deker","demcenko_0","den_krasnov_0","dena_lom_0","dena_uznyj","denya_byvalyi_0","dima_bocman","dima_nistak","dima_pricep","dima_smel","dima_usastyj","dima_vertuha_0","dimon_probka","dimon_strateg","dinamit","dinic_0","docent_gersevic_0","docent_grin_0","docent_hodovskij_0","docent_ilahov_0","docent_kartaush_0","docent_kotlarenko","docent_lacis_0","docent_leonid_hoffman_0","docent_orlov","docent_talberg_0","docent_tracuk_0","docent_veresaga_0","doka","doktor_alenskij_0","doktor_hananasvili_0","doktor_raud_0","drabadan","drakula_0","drobas_0","duh_0","dzaga","dzim_0","dzo_inturist","ed_0","edik_baska","edkij_0","efim","efrejtor_hmara","egor_obruc","evgenij_osacka_0","evgesa_odekolon","fantom_skif_0","fara","feda_filon","feda_katod_0","fedka_splint","fila_0","fila_borcuha","fila_ohotskij_0","fila_patlatyj_0","filip_krasnov_0","fima_semafor_0","fint_0","firstscarguard_0","fiska_0","flip","fokusnik_0","foma","foster_0","freon","fura","ganza_0","garik_malyj","garpia_0","gavrilov","gavros","gena_mirnyj","genij","genka_hrak_0","gera_0","gera_lomot","glazgo_0","glusak","goga_tatarin_0","gollivud_0","gomon_0","goncar","gonta_0","gonzo","gorbac","gorbun","gorec","gorsok","gosa_kolt_0","gosa_mogila","gosa_sapoznik_0","gosa_ukol","gosan_0","grac_0","granit_char","greben_0","grecka","gresnyj_0","grif_0","grifon_0","grigorcuk_0","gril_0","grisa_gornyj","grisa_listva","grisa_zlob","grom_0","gudvin","gulaka","gulevic_0","gus","hana_0","hog_0","hottab_0","hristenko_0","igor_petrusko","igor_petrusko_0","igor_valter_0","ila_babaha","ila_periskop","iluha_vorobej_0","inostranec_bob_0","kamen","kapitan_korneev","kapitan_skarlat","kapitan_smidt_0","karim_ciklop_0","karl_zazim_0","kemarik_0","keps","kesa_otbitok_0","kesa_portvejn","kidala","kirill_antonovic_0","kirka_0","kiruha_drajv_0","kiruha_melkij_0","kit_0","kitel_0","klepper_0","klerik_0","kluc_0","kluv","kobalt_live","kodak_0","kogut_0","kola_amsterdam_0","kola_atas_0","kola_gastroler_0","kola_hrustal_0","kola_zelenyj_0","kolan_trepac","kometa_0","konah","kores_zahara","korica_0","korka","kosak","kosta_konus_0","kosta_lomovoj_0","kostan_labuh","kostan_sovuha_0","kovyraska_0","kremnij_0","krikun_0","krucenik","krucok","kruk_0","kruzo_0","kudravyj_0","kudzo_0","kuhol","kukuha","kulak","kunica","kurales_0","kuvalda_0","kvaska_0","laborant_aupov_0","laborant_aupova","laborant_ott_0","laborant_tamm_0","laguha_0","lapin_0","leha_kovs","leha_kul","leha_legenda_0","leha_ogurcik","lejtenant_dola","lejtenant_gess_0","lejtenant_gorovic_0","lejtenant_korban_0","lejtenant_koronov","lejtenant_kracovskij_0","lejtenant_majstrenko","lejtenant_marcenko_0","lejtenant_sebenak","lejtenant_tulub","lejtenant_zolotarev_0","lejvec_0","leva_borzoj","leva_fan_0","levsa_0","lihac","litvin","lot","lotvin_0","lovcij_0","luvr","lyba","m_hyphen_r_grigorcenko_0","major_gorodeckij_0","makar_dyravyj","makis","maks_sonnyj","maks_zvezdocet","maksimyc_0","malar","maloj","marat_cinga","marat_vitaz_0","marik_topot","mark_nakal","marsal_0","masina","mastak","medlak_0","mertvyj_bandit_nestora_sq103_0","meskov","metr_0","miha_fofan","miha_gorsok","miha_kreker","miha_sajgak","mihail_petrovic","mihalyc","miron_trubadur","misa_grusa_0","misa_koraga_0","miska_kisel","mita_nerv","ml_l_hyphen_t_kovtuh_0","mns_kuprienko_0","mokryj_0","molocnik","moloko_0","molotok_0","mona_0","moroz_0","morskoj_0","muhomor_0","multik_0","mumia","muzskoj_golos","mytar","n_reznikov","necitajlo_0","negoda_0","neizvestnyj_iskra_0","nemoj_0","nikita_skvarka","nikita_storoz","nikita_uragan_0","nikitos_raketa","nikolaic","nikolaicM","nikolaj","nikolaj_burahovkij_0","norton_0","novikov_0","nuhac_0","oceret_0","orest","osa","oskar","otec_valeran_0","otselnik_0","pal_palyc_0","panas_karkusa_0","pancir","papirus","parfenov","pasa_cumak","pasa_krecet","pasa_step_0","pasa_surf_0","pastor_0","patno_0","pavlienko_0","peps","petka_belak_0","petka_krasava","petr_erohin_0","petr_mazaj","pifagor_0","pomor","poplavok_0","poslednij_0","praporsik_komissarov_0","predstavitel_0","prof_kuzmenko_0","professor_badbaar_0","professor_german","professor_movcan_0","professor_servul","professor_skvorcov","professor_ulberg","professor_visnevskij","professor_vsevolod_medin_0","professor_zareckij_0","prus","rabina","rad_batejko","rad_didovec","rad_kosac_0","rad_kubrak_0","rad_molotov_0","rad_palij_0","rad_pilipcuk_0","rad_sergienko_0","radovoj_cuprik","radovoj_dobrovolskij_0","radovoj_fedotov","radovoj_fomenko","radovoj_gurevic_0","radovoj_karimov","radovoj_kirill_gorskij","radovoj_pavluk_0","radovoj_pecka","radovoj_rabinin_0","radovoj_somov_0","radovoj_strobakov_0","radovoj_tateev_0","radovoj_usufov","radovoj_zivotko_0","ramirez","rasputin_0","riko","rikoset_0","rodeckij_0","roma_uhov","romka_skakun","romka_sobacik_0","rubincik_0","rudoj_0","rupor_0","ruslan_travnik","ryzij","saleri","samaritanin_0","sana_banderol","sana_bereg","sana_bespalyj","sana_bodrak","sana_galuska_0","sana_hrabryj","sana_hvoryj_0","sana_sajga_0","sana_stopor_0","sana_upokoj","sanchez_0","sanek_levoruk","sanka_buryj","sapov_0","saryc_0","sasa_cajka_0","sasa_mart_0","sasa_rabcik_0","saska_bitok_0","saska_tuzik_0","sava_0","savelev_0","secondscarguard_0","sedoj","sef_0","segol","selma_0","sema_pugac","semen_danilyc_0","semen_soroka","semenyc_0","sena_salyj","sena_stirlic","senat","sepot","serega_dubcenkov_0","serega_kalac","serega_vint","sergej_andreevic","serif","serp","sersen_0","serz_bykovna_0","serz_ivaj_0","serz_molnar_0","serz_nedzela_0","serz_pikman_0","serz_polovin_0","serz_sabaev_0","serz_topolev_0","serzant_baturin_0","serzant_beker_0","serzant_didenko_0","serzant_fahim_0","serzant_gricaenko","serzant_gubin","serzant_hmaruk_0","serzant_iliesku_0","serzant_ivajlov_0","serzant_kondratenko","serzant_korhonen_0","serzant_krasovskij_0","serzant_lazarenko_0","serzant_lebedev_0","serzant_levkovic","serzant_litvak_0","serzant_metlov","serzant_msop_0","serzant_necereda_0","serzant_orlovski_0","serzant_romaniuk_0","serzant_safronov","serzant_savruk_0","serzant_semidomov_0","serzant_sevcuk_0","serzant_sivko","serzant_stepanuk","serzant_svak_0","serzant_vada","serzant_valuev_0","serzant_volkov_0","serzdot_eremeev_0","sestipalyj_0","sever_0","siplyj_0","siska_0","skill_0","skiper","slava_desatnik","slava_farmacevt_0","slavon","smirnaga","soha","sold_cervonenko_0","sold_debrev_0","sold_hejkkinnen_0","sold_kalinin_0","sold_pata_0","soldat_ason_0","soldat_drobysevskij_0","soldat_gersuna_0","soldat_gorsev_0","soldat_hristin_0","soldat_kluev_0","soldat_kluev_1","soldat_koh_0","soldat_kulesov_0","soldat_kunovskij_0","soldat_litvinuk_0","soldat_macek_0","soldat_poluanov_0","soldat_savic_0","soldat_sorokin_0","soldat_stibor_0","soldat_valensa_0","soldat_zagorski_0","sona_kalina","sova","sovenok_0","specnaz","spica_0","spicka","spric","st_kotovskij","st_lejtenant_msop_0","staket","starsij_laborant_grigorij_volov_0","starsij_soldat_kostas_0","starsij_soldat_novak_0","stasan_razmen","stepa_taktik","stepa_zindan","stepanenko","striz","suka","sulc","sumnoj","supack_an_drobysevskij_0","supack_banzaj_0","supack_dimka_hristin_0","supack_guide_vozatyj_0","supack_igor_kompas_0","supack_leha_abrikos_0","supack_nikita_sandrak_0","supack_sana_kvarc_0","supack_technician_banzaj_0","supack_technician_banzaj_fourth_0","supack_tema_krupin_0","supack_tim_puls_0","supack_toha_utug_0","supack_trader_selma_0","sura_peps_0","sura_valenyj","surik","suska_0","svetlyj_0","talant_0","tarhun","teha_karmannik","telegraf_0","tema_dzet_0","tema_lavas","tema_parik_0","temnyj","temyc_0","tesak","timur_molcanov_0","tiran_0","tirg_0","toha_ceka_0","toha_kub","toha_motor_0","toha_rejdzer_0","toha_tunec","tola_bumerang","tola_cerenok","tolan_gadina_0","topol","topuria_0","torf_0","tost","trader_assistent_medulin_0","tregub_0","tundra_0","turga","ucenik_0","uksus","ura_fantomas","ura_kot","urec_rys","urec_rys_0","urij_rubko_0","urik_0","urka_grib_0","urka_plut_0","ustin_bacej_0","vaceslav_kravcov_0","vada_hvorost_0","vada_letun_0","vadik_pank","vadik_petarda_0","vadim_bragin_2","vadim_dryzga","vala_kepka","vala_vagon_0","valik_pernac","valik_zadnij","vana_globus","vana_grob_0","vana_tarantul_0","vana_ula_0","vana_zeton","varag_dva","varag_odin","varta_suhovij_0","vasa_gol","vasa_strih","vasek_cekuska","vaska_oblom_0","vatt","vecer","vektor_0","veles_0","veniamin_0","ventil_0","venya_kalich_0","verevka","vest_0","vetal_suhar","vetal_zhiga_0","viktor_koska_0","viktor_naumenko","viktoria_doroznuk_0","vita_barabek","vita_busel","vita_ded_0","vita_grun_0","vita_karman","vita_kotelsik_0","vita_notarius_0","vita_ryzak_0","vita_suher","vita_tuz","vitalij_ezik","vitalik_hardkor_0","vitek_luna_0","vitka_pastuh_0","vitka_svistun","vitka_toropyga_0","vlad_kastan_0","vlad_korobok_0","vodnyj","voennyj_v_kollektore","vol_0","volkodav_0","vosmoj_0","vova_pantera_0","vova_prutik","vozatyj_0","vympel_0","vyvih_0","zaha_klik","zahar_babaj","zahar_legkij_0","zavhoz","zavhoz_basuhin","zebra_0","zeka_kidala","zeka_lysyj","zeka_zubilo_0","zena","zena_glyba_0","zenek_cirva_0","zenskij_golos","zgut_0","zheka_mamai_0","zitnik","zmena_0","zombirovannyj_1","zombirovannyj_bandit_varana_sq103_0","zombirovannyj_stalker_sq103_0","zombirovannyj_ucenyj_0","zora_krot_0","zora_mamont_0","zora_marsovoj","zora_tuman","zorik_kuca_0","zuk_0"};
static int named_sid(const char*s){U32 lo=0,hi=sizeof(named_catalog)/sizeof(named_catalog[0]);while(lo<hi){U32 m=lo+(hi-lo)/2;const char*a=s,*b=named_catalog[m];while(*a&&*a==*b){a++;b++;}if(*a==*b)return 1;if((unsigned char)*a<(unsigned char)*b)hi=m;else lo=m+1;}return 0;}
static int classify_sid(const char*s){if(prefix(s,"PhantomNPC_")||eq(s,"JadedChimeraPhantom")||eq(s,"PseudoDogCombatSummon")||eq(s,"PseudoDogRetreatSummon")||eq(s,"Bayun_Collar_Clone"))return 1;if(prefix(s,"GeneralZombie_")||prefix(s,"AB_Zombie_")||prefix(s,"Zombie"))return 5;if(eq(s,"Pseudogigant_Collar")||eq(s,"PseudoGiant_Collar"))return 179;if(suffix(s,"_BandFallback"))return 3;if(suffix(s,"_BandSoft"))return 15;if(suffix(s,"_BandStandard"))return 7;if(suffix(s,"_BandReinforced"))return 19;if(suffix(s,"_BandHeavy"))return 11;if(suffix(s,"_BandExtreme"))return 13;return named_sid(s)?17:9;}
static void cache_clear(void){for(U32 i=0;i<sizeof(sid_cache);i++)sid_cache[i]=0;sid_anchored=0;}
static int anchors(void){char s[128];if(esr_image_size!=0xb954000)return read_sid(337,s)&&eq(s,"Flesh")&&read_sid(340,s)&&eq(s,"Boar")&&read_sid(341,s)&&eq(s,"Bloodsucker");U32 f=0,b=0,c=0;for(U32 i=0;i<18;i++){if(liveweights[i]==20)f=liveids[i];if(liveweights[i]==25)b=liveids[i];if(liveweights[i]==35)c=liveids[i];}return f&&b&&c&&read_sid(f,s)&&eq(s,"Flesh")&&read_sid(b,s)&&eq(s,"Boar")&&read_sid(c,s)&&eq(s,"Bloodsucker");}
static int cached_class(U32 id){char s[128];if(id>=sizeof(sid_cache)||!sid_anchored)return 9;if(sid_cache[id])return sid_cache[id];if(!read_sid(id,s))return 9;int c=classify_sid(s);sid_cache[id]=(B)c;ls("CLASSIFIED");field("id",id);ls(" sid=");ls(s);field("class",c);ls("\n");return c;}
static U64 artifact_signature;static int artifact_have;
static void artifact_probe(void){U64 sig=1469598103934665603ULL;for(U32 i=0;i<live_slots;i++)if(active_slot(i)){sig^=u32(liveentries+i*12);sig*=1099511628211ULL;}if(artifact_have&&sig==artifact_signature)return;artifact_have=1;artifact_signature=sig;for(U32 i=0;i<live_slots;i++)if(active_slot(i)){U32 id=u32(liveentries+i*12);char s[128];ls("ARTIFACT_KEY");field("id",id);if(sid_anchored&&read_sid(id,s)){ls(" sid_candidate=");ls(s);}else ls(" unresolved");ls("\n");}}

static U64 kill_counts[29];
static int npc_bucket(int c){switch(c){case 3:return 19;case 15:return 20;case 7:return 21;case 19:return 22;case 11:return 23;case 13:return 24;case 17:return 25;case 5:return 27;case 1:return 28;default:return 26;}}
static const U32 kill_defaults[29]={1,1,2,3,4,5,6,8,10,10,20,25,40,50,50,4,100,100,50,2,4,6,8,10,12,8,8,4,0};
static int collect(U64*v){B b[24],h[16];U32 count,n;U64 g[14];for(int i=0;i<29;i++)kill_counts[i]=0;for(int i=0;i<91;i++)species[i]=0;for(int i=0;i<14;i++)g[i]=0;for(int i=0;i<16;i++)v[i]=0;if(!rd(live_addr,b,24)||u64(b)!=live_vtable||u64(b+16)!=live_class||!rd(live_class+0x58,h,8)||u32(h)!=0x830)return 0;
 if(!snap(0x280,16,&count)||count!=18)return 0;n=live_slots;U32 k=0;for(U32 i=0;i<n;i++)if(active_slot(i)){B*e=liveentries+i*16;U32 id=u32(e),w=u32(e+4);if(reward(w)<0||k>=18)return 0;for(U32 j=0;j<k;j++)if(liveids[j]==id||liveweights[j]==w)return 0;liveids[k]=id;liveweights[k++]=w;}
 if(!snap(0x190,12,&count)||count!=18)return 0;n=live_slots;U32 seen=0;for(U32 i=0;i<n;i++)if(active_slot(i)){U32 id=u32(liveentries+i*12);for(U32 j=0;j<18;j++)if(id==liveids[j])seen|=1u<<j;}if(seen!=0x3ffff)return 0;
 if(!snap(0x2F0,16,&count))return 0;n=live_slots;seen=0;for(U32 i=0;i<n;i++)if(active_slot(i)){B*e=liveentries+i*16;U32 id=u32(e),val=u32(e+4);if(id>=14||val>0x7fffffffu||(seen&(1u<<id)))return 0;seen|=1u<<id;g[id]=val;}
 if(!snap(0x340,16,&count))return 0;n=live_slots;seq_n=0;U64 sum=0;if(!sid_anchored){sid_anchored=anchors();}if(live_have&&!waiting&&g[1]<last[0]&&sid_anchored){cache_clear();sid_anchored=anchors();}for(U32 i=0;i<n;i++)if(active_slot(i)){B*e=liveentries+i*16;U32 id=u32(e),val=u32(e+4);if(val>0x7fffffffu)return 0;seq_ids[seq_n]=id;seq_vals[seq_n++]=val;sum+=val;int found=0;for(U32 j=0;j<18;j++)if(id==liveids[j]){v[1]+=val;species[liveweights[j]]+=val;static const U32 ws[18]={10,5,15,20,25,30,50,55,35,40,65,70,85,75,60,27,90,80};for(int b=0;b<18;b++)if(ws[b]==liveweights[j])kill_counts[b]+=val;v[3]+=(U64)reward(liveweights[j])*val;found=1;break;}if(!found){int c=cached_class(id);if(c&128){v[1]+=val;kill_counts[18]+=val;v[3]+=(U64)((c&127)-1)*val;}else {int b=npc_bucket(c);kill_counts[b]+=val;v[14]+=(U64)kill_defaults[b]*val;}}}
 if(sum!=g[1]||v[1]>sum)return 0;v[0]=sum;v[2]=sum-v[1];v[4]=g[10];v[5]=g[8];v[6]=g[9];v[7]=g[12];v[8]=g[11];v[9]=g[3];
 const U32 offs[]={0x4e0,0x588,0x738,0x5d8};const U32 strides[]={12,12,96,12};for(int i=0;i<4;i++){if(i==2)continue;if(!snap(offs[i],strides[i],&count))return 0;v[10+i]=count;}
 v[15]=v[3]+v[14]+v[4]*4+v[5]*6+v[6]*6+v[7]*6+v[8]*3+v[9]/2500+v[10]*60+v[11]*8+v[13]*40;return 1;}
static const struct {const char*sid;int main;} quest_catalog[]={
{"DLC01_FactionWars_CNPP_Journal",0},
{"DLC01_MQ00_Journal",1},
{"DLC01_MQ02_C01_Journal",1},
{"DLC01_MQ02_Journal",1},
{"DLC01_MQ03_C01_Journal",1},
{"DLC01_MQ03_Journal",1},
{"DLC01_MQ04_Journal",1},
{"DLC01_MQ05_Journal",1},
{"DLC01_MQ06_Journal",1},
{"DLC01_MQ07_Journal",1},
{"DLC01_MQ08_Journal",1},
{"DLC01_MQ09_Journal",1},
{"DLC01_MQ10_B01_Journal",1},
{"DLC01_MQ10_B02_Journal",1},
{"DLC01_MQ11_B01_Journal",1},
{"DLC01_MQ11_B02_Journal",1},
{"DLC01_MQ11_B03_Journal",1},
{"DLC01_MQ12_Journal",1},
{"DLC01_RRQ",0},
{"DLC01_SQ01_Journal",0},
{"DLC01_SQ02_Journal",0},
{"DLC01_SQ04_Journal",0},
{"DLC01_SQ06_C01_Journal",0},
{"DLC01_SQ06_Journal",0},
{"DLC01_SQ07_Journal",0},
{"DLC01_SQ08_Journal",0},
{"DLC01_SQ09_Journal",0},
{"DLC01_SQ13",0},
{"DLC01_SQ14",0},
{"DLC01_SQ15_Journal",0},
{"supack_ANCQ_27",0},
{"TQC_01",1},
{"TQC_02",1},
{"TQC_03",1},
{"TQC_04",1},
{"TQC_05",1},
{"TQC_06",0},
{"TQC_07",0},
{"TQC_08",0},
{"TQC_09",0},
{"TQC_10",0},
{"DKTQ_2",1},
{"DLC00_ItemHunt_Journal",0},
{"E01_MQ01",1},
{"E02_MQ01",1},
{"E02_MQ02_C01",0},
{"E02_MQ02_C03",0},
{"E02_MQ02",1},
{"E02_MQ03_C01",1},
{"E02_MQ03",1},
{"E02_SQ01_C03",0},
{"E02_SQ01_C01",0},
{"E02_SQ02",0},
{"E03_MQ01",1},
{"E03_MQ02",1},
{"E03_MQ03",1},
{"E03_MQ04",1},
{"E03_MQ05",1},
{"E03_MQ06",1},
{"E03_SQ01_C1",0},
{"E03_SQ02",0},
{"E04_MQ01",1},
{"E04_MQ02",1},
{"E04_SQ01",0},
{"E04_SQ02",0},
{"E05_MQ01",1},
{"E05_MQ02",1},
{"E05_MQ03",1},
{"E05_MQ04",1},
{"E05_MQ05",1},
{"E05_SQ01",0},
{"E05_SQ03",0},
{"E05_SQ04",0},
{"E06_MQ01_C01",1},
{"E06_MQ01_C02",1},
{"E06_MQ01",1},
{"E06_MQ02_C01",0},
{"E06_MQ02_C01_E02",0},
{"E06_MQ02_C01_E03",0},
{"E06_MQ02_C02",1},
{"E06_MQ02_C03",1},
{"E06_MQ02",1},
{"E06_MQ03",1},
{"E06_MQ04",1},
{"E07_MQ01_C02",1},
{"E07_MQ01",1},
{"E07_MQ02",1},
{"E07_MQ03",1},
{"E07_MQ04",1},
{"E07_MQ05",1},
{"E07_MQ06",1},
{"E07_SQ01",0},
{"E08_MQ01",1},
{"E08_MQ03",1},
{"E08_MQ04",1},
{"E08_MQ05",1},
{"E08_SQ01",0},
{"E09_MQ01",1},
{"E10_MQ01",1},
{"E10_MQ02",1},
{"E10_SQ01",0},
{"E11_MQ01",1},
{"E11_MQ02",1},
{"E11_MQ03",1},
{"E11_MQ04",1},
{"E11_SQ01",0},
{"E11_SQ02",0},
{"E12_MQ01",1},
{"E14_MQ01",1},
{"E14_MQ02_C02",1},
{"E14_MQ02_C3",0},
{"E14_MQ02",1},
{"E15_MQ01",1},
{"E15_MQ02",1},
{"E15_MQ03",1},
{"E16_MQ01",1},
{"E16_MQ02",1},
{"E16_MQ03",1},
{"EmissionQuest",1},
{"EQ05",0},
{"eq70",0},
{"TQQ_01",1},
{"TQQ_02",1},
{"TQQ_03",1},
{"TQQ_04",1},
{"TQQ_05",1},
{"TQQ_06",0},
{"TQQ_07",0},
{"TQQ_08",0},
{"TQQ_09",0},
{"TQQ_10",0},
{"FastQuest_01",1},
{"TQF_01",1},
{"TQF_10",0},
{"TQF_02",1},
{"TQF_03",1},
{"TQF_04",1},
{"TQF_05",1},
{"TQF_06",0},
{"TQF_07",0},
{"TQF_08",0},
{"TQF_09",0},
{"GTEQ",1},
{"GTQ",1},
{"JournalUICheck",0},
{"MQ01",1},
{"Descriptions",0},
{"OCTE",1},
{"dfsfdsf",1},
{"OldCordonJournal",0},
{"TEST_optional_enter",0},
{"qtc_test_1",0},
{"qtc_test_2",0},
{"qtc_test_3",0},
{"QTC_SideQuest",0},
{"QuestToolCombatTest",1},
{"QuestToolCombatTest_2",1},
{"QuestToolCombatTest_3",1},
{"TEST_Repetable_01",0},
{"RRQ",0},
{"RSQ01",0},
{"RSQ04",0},
{"RSQ05",0},
{"RSQ06",0},
{"RSQ07",0},
{"RSQ08",0},
{"RSQ09",0},
{"RSQ10",0},
{"SQ01",0},
{"SQ02",0},
{"SQ03",0},
{"SQ04_1",0},
{"SQ04_2",0},
{"SQ05",0},
{"SQ06",0},
{"supack_SQ100",0},
{"supack_SQ101",0},
{"supack_SQ102",0},
{"SQ103",0},
{"SQ10",0},
{"SQ11",0},
{"SQ13_mat",0},
{"SQ18_AppleMen",1},
{"SQ18",0},
{"SQ18_1",1},
{"SQ20",0},
{"SQ20_R1",0},
{"SQ20_R2",0},
{"SQ20_R3",0},
{"SQ20_R4",0},
{"SQ20_R5",0},
{"SQ25",0},
{"SQ47_01",0},
{"SQ47",0},
{"SQ50",0},
{"SQ81",0},
{"SQ86",0},
{"SQ87",0},
{"SQ88",0},
{"SQ89",0},
{"SQ90",0},
{"SQ91",0},
{"SQ92",0},
{"SQ93",0},
{"SQ94",0},
{"supack_SQ95",0},
{"supack_SQ96_C01",0},
{"supack_SQ96_C02",0},
{"supack_SQ96_C03",0},
{"supack_SQ96",0},
{"supack_SQ97",0},
{"supack_SQ98_99",0},
{"supack_SQ98",0},
{"SSTQ",0},
{"STQB",0},
{"Test",1},
{"TestEncounter_EQ04",0},
{"Test_MQ01",1},
{"Test_MQ02",1},
{"Test_SQ01",0},
{"TestSQ02",0},
{"Test_MQ03",0},
{"YMTSQ",1},
{"TST",1},
{"UI_QTC_Test_1",1},
{"UI_QTC_Test_2",0},
{"VSTQ",1},
};

static B quest_records[128*1024],quest_bitmap[128];
static U64 quest_signature,quest_good,quest_bad;static int quest_have;static U64 quest_xp,quest_main,quest_side,quest_unknown;
static void livehex(const B*p,U32 n){const char*h="0123456789ABCDEF";for(U32 i=0;i<n;i++){char b[3]={h[p[i]>>4],h[p[i]&15],0};ls(b);}}
static U64 hash_bytes(U64 h,const B*b,U32 n){for(U32 i=0;i<n;i++){h^=b[i];h*=1099511628211ULL;}return h;}
static int catalog_type(const char*s){for(U32 i=0;i<sizeof(quest_catalog)/sizeof(quest_catalog[0]);i++)if(eq(s,quest_catalog[i].sid))return quest_catalog[i].main+1;return 0;}
static int quest_snapshot(int force){
 if(!sid_anchored)return 0;
 B rootbuf[8],h[80],h2[80],cls[8];U64 a=(U64)GetModuleHandleW(0),slot=a+esr_quest_rva;
 const U64 ins[]={esr_quest_ins,esr_quest_ins+0x5c,esr_quest_ins+0xb8,esr_quest_ins+0x114};
 for(U32 i=0;i<4;i++){B b[7];U64 at=a+ins[i];if(!rd(at,b,7)||b[0]!=0x48||b[1]!=0x8b||b[2]!=0x0d||at+7+(int)u32(b+3)!=slot)return 0;}
 if(!rd(slot,rootbuf,8))return 0;U64 root=u64(rootbuf);
 if(!private_readable(root)||!rd(root+16,cls,8)||!rd(u64(cls)+0x58,cls,8)||u32(cls)!=0x680||!rd(root+0x398,h,80))return 0;
 U64 ptr=u64(h),bp=u64(h+40);U32 n=u32(h+16),cap=u32(h+20),bits=u32(h+48),free=u32(h+60);
 if(n>1024||n>cap||cap>4096||bits!=n||free>n)return 0;
 if(n){U32 bytes=((bits+31)/32)*4;if(!private_readable(ptr)||!rd(ptr,quest_records,n*128))return 0;
 if(bp){if(!rd(bp,quest_bitmap,bytes))return 0;}else{if(bytes>16)return 0;for(U32 i=0;i<bytes;i++)quest_bitmap[i]=h[24+i];}}
 if(!rd(root+0x398,h2,80)||!rd(slot,rootbuf,8)||u64(rootbuf)!=root)return 0;for(U32 i=0;i<80;i++)if(h[i]!=h2[i])return 0;
 static U32 st[256];for(U32 z=0;z<256;z++)st[z]=0;U32 active=0;U64 sig=1469598103934665603ULL;
 for(U32 i=0;i<n;i++)if(quest_bitmap[i/8]&(1u<<(i%8))){B*e=quest_records+i*128;active++;st[e[16]]++;sig=hash_bytes(sig,e,20);}
 if(active!=n-free)return 0;quest_good++;
 if(!force&&quest_have&&sig==quest_signature)return 1;quest_signature=sig;quest_have=1;
 ls("QUEST_SNAPSHOT");field("poll",live_n);field("slots",n);field("active",active);field("status1",st[1]);field("status2",st[2]);field("status3",st[3]);ls("\n");
 U32 main=0,side=0,unknown=0;
 for(U32 i=0;i<n;i++)if(quest_bitmap[i/8]&(1u<<(i%8))){B*e=quest_records+i*128;U32 id=u32(e);char name[128];int resolved=sid_anchored&&read_sid(id,name);int type=resolved?catalog_type(name):0;
 ls("QUEST_RECORD");field("slot",i);field("status",e[16]);field("id",id);if(resolved){ls(" sid=");ls(name);}else ls(" unresolved");field("type",type);ls("\n");
 if(e[16]==2){if(type==2)main++;else {side++;if(!type)unknown++;}}}
 quest_main=main;quest_side=side;quest_unknown=unknown;quest_xp=(U64)main*100+(U64)side*40;
 ls("QUEST_TOTAL");field("main",main);field("side",side);field("unknown_in_side",unknown);field("failed",st[3]);field("xp",quest_xp);ls("\n");return 1;
}


static U64 region_addr[3],region_class[3],region_vt[3];static U32 region_size[3];
static const char*region_label[]={"WorldMapManager","AchievementTracker_Discovery","Global"};
static void region_bind(int i,U64 a){B b[24],h[8];region_addr[i]=0;region_size[i]=0;if(!a||!rd(a,b,24)||!rd(u64(b+16)+0x58,h,8))return;U32 size=u32(h),align=u32(h+4);if(size<0x28||size>0x1000||(align!=4&&align!=8&&align!=16))return;region_addr[i]=a;region_class[i]=u64(b+16);region_vt[i]=u64(b);region_size[i]=size;}
static B region_raw[4096],region_data[4096];
static B marker_data[4096*16],marker_bits[512];
static void region_marker_candidates(U64 a,U32 sz){
 // The serialized WorldMapManager starts with a large array of 0x20000000-tagged UIDs.
 // Only emit bounded candidate containers in this manager, on manual request.
 for(U32 off=0x28;off+16<=sz;off+=8){B*h=region_raw+off;U64 ptr=u64(h);U32 n=u32(h+8),cap=u32(h+12);if(n<65||n>4096||n>cap||cap>8192||!private_readable(ptr))continue;
 for(U32 stride=4;stride<=16;stride+=4){if(stride==8)continue;U32 count=n;int sparse=stride!=4;B h2[80];if(sparse){if(off+80>sz||u32(h+40)!=n||u32(h+52)>n)continue;U32 bytes=((n+31)/32)*4;U64 bp=u64(h+32);if(bp){if(!rd(bp,marker_bits,bytes))continue;}else{if(bytes>16)continue;for(U32 k=0;k<bytes;k++)marker_bits[k]=h[16+k];}count=n-u32(h+52);}
 if(!count||!rd(ptr,marker_data,n*stride)||!rd(a+off,h2,sparse?80:16))continue;int same=1;for(U32 k=0;k<(sparse?80u:16u);k++)if(h[k]!=h2[k])same=0;if(!same)continue;
 U32 tagged=0,active=0;for(U32 k=0;k<n;k++){if(sparse&&!(marker_bits[k/8]&(1u<<(k%8))))continue;active++;if((u32(marker_data+k*stride)&0xf0000000u)==0x20000000u)tagged++;}if(active!=count||tagged*5<count*4)continue;
 ls("WORLD_MARKER_CANDIDATE");field("offset",off);field("stride",stride);field("active",count);field("tagged",tagged);ls("\n");for(U32 k=0;k<n;k++){if(sparse&&!(marker_bits[k/8]&(1u<<(k%8))))continue;ls("WORLD_MARKER_ENTRY");field("slot",k);field("key",u32(marker_data+k*stride));ls(" raw=");livehex(marker_data+k*stride,stride);ls("\n");}ls("WORLD_MARKER_END\n");
 }
 }
}
static void region_snapshot(void){
 ls("REGION_SCAN_BEGIN");field("poll",live_n);ls("\n");
 for(int j=-1;j<3;j++){U64 a=j<0?live_addr:region_addr[j],cl=j<0?live_class:region_class[j],vt=j<0?live_vtable:region_vt[j];U32 sz=j<0?0x830:region_size[j];
 ls("REGION_OBJECT ");ls(j<0?"AnalyticsManager":region_label[j]);if(!a||!sz||!rd(a,region_raw,sz)||u64(region_raw)!=vt||u64(region_raw+16)!=cl){ls(" unavailable\n");continue;}field("size",sz);ls("\n");
 for(U32 i=0;i<sz;i+=16){ls("REGION_RAW");field("offset",i);ls(" bytes=");livehex(region_raw+i,sz-i<16?sz-i:16);ls("\n");}
 // Small sparse sets/maps with valid bitmap headers; dump records at plausible strides.
 for(U32 off=0x28;off+80<=sz;off+=8){B*h=region_raw+off;U32 n=u32(h+8),cap=u32(h+12),bits=u32(h+40),free=u32(h+52),buckets=u32(h+72);U64 ptr=u64(h),bp=u64(h+32);B bm[8];
 if(!n||n>64||n>cap||cap>4096||bits!=n||free>n||!buckets||buckets>8192||(buckets&(buckets-1))||!private_readable(ptr))continue;
 U32 bytes=((bits+31)/32)*4;if(bp){if(!rd(bp,bm,bytes))continue;}else for(U32 k=0;k<bytes;k++)bm[k]=h[16+k];U32 active=0;for(U32 k=0;k<n;k++)if(bm[k/8]&(1u<<(k%8)))active++;if(active!=n-free)continue;
 const U32 widths[]={12,16,20,24,32,40,48,56,64,80,96};for(U32 w=0;w<sizeof(widths)/sizeof(widths[0]);w++){U32 stride=widths[w];if(n*stride>sizeof(region_data)||!rd(ptr,region_data,n*stride))continue;U32 valid=0;for(U32 k=0;k<n;k++)if(bm[k/8]&(1u<<(k%8))){B*e=region_data+k*stride;U32 next=u32(e+stride-8),bucket=u32(e+stride-4);if(bucket<buckets&&(next==0xffffffffu||(next<n&&next!=k&&(bm[next/8]&(1u<<(next%8))))))valid++;}if(valid!=active)continue;
 ls("REGION_MAP_CANDIDATE");field("offset",off);field("stride",stride);field("active",active);ls("\n");for(U32 k=0;k<n;k++)if(bm[k/8]&(1u<<(k%8))){B*e=region_data+k*stride;ls("REGION_ENTRY");field("slot",k);field("key",u32(e));char sid[128];if(sid_anchored&&read_sid(u32(e),sid)){ls(" sid_candidate=");ls(sid);}ls(" raw=");livehex(e,stride);ls("\n");}}
 }
 if(j==0)region_marker_candidates(a,sz);ls("REGION_OBJECT_END\n");}
 ls("REGION_SCAN_END\n");
}
__declspec(dllexport) int luaopen_amp_sources_mark(void*L){if(!live_addr)return 0;ls("USER_SOURCE_MARK\n");if(!quest_snapshot(1))ls("QUEST_SNAPSHOT_REJECT\n");region_snapshot();return 0;}

/* Independent experimental time channel. No changes to XP or bridge frames. */
static U64 time_addr[2],time_class[2],time_vt[2],time_minute,time_saved_ms,time_session_ms,time_good,time_bad;
static int time_have;
static int time_bind(int i,U64 a,U32 size){B b[24],h[8];if(!rd(a,b,24)||!rd(u64(b+16)+0x58,h,8)||u32(h)!=size)return 0;time_addr[i]=a;time_vt[i]=u64(b);time_class[i]=u64(b+16);return 1;}
static int time_read(int i,U32 off,U32 size,float *v){B b[24],h[8];union {U32 u;float f;} x;if(!time_addr[i]||!rd(time_addr[i],b,24)||u64(b)!=time_vt[i]||u64(b+16)!=time_class[i]||!rd(time_class[i]+0x58,h,8)||u32(h)!=size||!rd(time_addr[i]+off,h,4))return 0;x.u=u32(h);if(!(x.f>=0.0f&&x.f<1e9f))return 0;*v=x.f;return 1;}
static U64 time_anchor,time_published,time_seen_commits,time_candidate_saved,time_candidate_session;static U32 time_stable;static int time_hold;
static U64 time_boot_start,time_boot_prev;static int time_boot_guard;
static void time_reset(void){time_have=0;time_anchor=time_published=time_seen_commits=time_candidate_saved=time_candidate_session=0;time_stable=0;time_hold=0;time_boot_start=time_boot_prev=0;time_boot_guard=0;}
static U64 combined_last;static int combined_have;
static void time_sample(void){float a,b,c;if(!time_read(0,0x190,0x260,&a)||!time_read(1,0xA8,0x138,&b)||!time_read(0,0x190,0x260,&c)||a!=c){time_bad++;return;}time_good++;
 U64 saved=(U64)((double)a*1000),session=(U64)((double)b*1000),minute=(saved+session)/60000,old=time_published;int event=0;
 if(!time_have){
  /* A previous session may remain in Realtime briefly after the initial load.
     Do not publish that session as part of the newly loaded save. A large
     first value is ambiguous (manual rebind can legitimately be mid-session).
     Wait for reset, or a conservative 30-second advancing-session window. */
  U64 now=0;QueryPerformanceCounter(&now);
  if(!time_boot_guard&&session>60000){time_boot_guard=1;time_boot_start=now;time_boot_prev=session;ls("TIME_BOOT_HOLD\n");}
  if(time_boot_guard){
   int reset=session<time_boot_prev;
   int elapsed=now>=time_boot_start&&now-time_boot_start>=live_freq*30;
   if(!reset&&!(elapsed&&session>time_boot_prev)){time_boot_prev=session;time_hold=1;return;}
   ls(reset?"TIME_BOOT_RESET\n":"TIME_BOOT_TIMEOUT_ADVANCING\n");time_boot_guard=0;time_hold=0;
   /* The usual stable rebase filter also applies to the newly reset session. */
   if(reset){time_have=1;time_seen_commits=commits;time_saved_ms=saved;time_session_ms=session;time_hold=1;time_stable=0;return;}
  }
  time_anchor=saved;time_published=saved+session;event=1;time_seen_commits=commits;
 }
 else {if(waiting||commits!=time_seen_commits||saved<time_saved_ms||session<time_session_ms){if(!time_hold){ls("TIME_HOLD_BEGIN");field("poll",live_n);ls("\n");}time_hold=1;time_stable=0;event=1;}time_seen_commits=commits;
 if(time_hold){if(waiting){time_stable=0;}else{if(!time_stable||saved!=time_candidate_saved||session<=time_candidate_session||session-time_candidate_session>3000)time_stable=1;else time_stable++;time_candidate_saved=saved;time_candidate_session=session;if(time_stable>=4){time_anchor=saved;time_published=saved+session;time_hold=0;time_stable=0;ls("TIME_REBASE_CANDIDATE");field("poll",live_n);field("total_ms",time_published);ls("\n");event=1;}}}
 else{if(saved!=time_saved_ms){ls("TIME_SAVE_BASELINE_CHANGED");field("poll",live_n);field("new_saved_ms",saved);field("anchor_ms",time_anchor);ls("\n");event=1;}U64 estimate=time_anchor+session;if(estimate>=time_published)time_published=estimate;}}
 if(event||!time_have||minute!=time_minute||time_published/60000!=old/60000||saved!=time_saved_ms||session<time_session_ms){ls("TIME_CANDIDATE");field("poll",live_n);field("saved_ms",saved);field("session_ms",session);field("total_minutes",minute);field("xp_hold",waiting);field("anchor_ms",time_anchor);field("filtered_minutes",time_published/60000);field("time_xp_candidate",(time_published/3600000)*2);field("time_hold",time_hold);ls("\n");}
 time_have=1;time_minute=minute;time_saved_ms=saved;time_session_ms=session;}
__declspec(dllexport) int luaopen_amp_live_start(void*L){seq_reset();cache_clear();artifact_have=0;live_addr=0;live_have=0;time_addr[0]=time_addr[1]=0;time_reset();time_good=time_bad=0;quest_have=0;quest_good=quest_bad=0;quest_xp=quest_main=quest_side=quest_unknown=0;combined_have=0;combined_last=0;bridge_rev=bridge_ack=bridge_frame_rev=bridge_frames=0;bridge_open=bridge_ack_valid=0;callback_begin=callback_sum=callback_max=callback_n=callback_slow=0;rollbacks=held=commits=partial=0;waiting=0;stable=0;live_n=live_bad=live_sum=live_max=live_over1ms=0;logpos=0;ls("ESR 2.0 Beta 5 MCM native live reader; no game writes\n");U32 n=0;B b[64];U64 a=(U64)GetModuleHandleW(0);if(!rd(a,b,64)||b[0]!='M'||b[1]!='Z')return 0;U32 off=u32(b+60),sz=0;if(off>=0x100000||!rd(a+off,b,64)||u32(b)!=0x4550||!rd(a+off+80,&sz,4))return 0;U32 checksum=0;if(!rd(a+off+88,&checksum,4))return 0;int profile=esr_profile(sz,u32(b+8),checksum);if(!profile)return 0;ls(profile==1?"PROFILE GOG 2.1\n":"PROFILE STEAM 2.1\n");if(!paths((const W*)L"\\Stalker2\\Saved\\ESR2_live_request.txt"))return 0;H f=CreateFileW(path,0x80000000,7,0,3,0x80,0);if(f==(H)-1)return 0;int ok=ReadFile(f,req,sizeof(req)-1,&n,0);CloseHandle(f);if(!ok)return 0;req[n]=0;const char*p=req;U64 addr=readhex(&p);if(!rd(addr,b,24))return 0;live_class=u64(b+16);live_vtable=u64(b);if(!rd(live_class+0x58,b,8)||u32(b)!=0x830)return 0;if(!QueryPerformanceFrequency(&live_freq)||!live_freq)return 0;live_addr=addr;while(*p==' ')p++;U64 sa=readhex(&p);while(*p==' ')p++;U64 ta=readhex(&p);if(time_bind(0,sa,0x260)&&time_bind(1,ta,0x138))ls("TIME_BIND_OK\n");else {time_addr[0]=time_addr[1]=0;ls("TIME_BIND_REJECT\n");}for(int i=0;i<3;i++){while(*p==' ')p++;region_bind(i,readhex(&p));}ls("START_OK\n");return 0;}
__declspec(dllexport) int luaopen_amp_live_ready(void*L){return live_addr!=0;}
/* Only accepted samples may reach consumers. A decreasing sample enters quarantine. */
static int accept_sample(U64*v){
 int decrease=0, same=1;
 if(live_have){for(int i=0;i<14;i++)if(v[i]<last[i])decrease=1;for(int w=0;w<91;w++)if(species[w]<previous_species[w])decrease=1;}
 if(decrease&&!waiting){waiting=1;stable=0;rollbacks++;ls("LOAD_HOLD_BEGIN");field("poll",live_n);field("old_xp",last[15]);field("raw_xp",v[15]);ls("\n");}
 if(waiting){
  /* Observed mixed-reset state: all progression except regions disappears. Never publish it. */
  int mixed=v[12]>0;for(int i=0;i<14;i++)if(i!=12&&v[i]!=0)mixed=0;
  if(mixed){stable=0;partial++;held++;ls("MIXED_RESET_HELD");field("poll",live_n);field("raw_xp",v[15]);field("published_xp",last[15]);ls("\n");return 0;}
  for(int i=0;i<16;i++)if(v[i]!=pending[i])same=0;
  for(int w=0;w<91;w++)if(species[w]!=pending_species[w])same=0;
  if(!same||!stable){for(int i=0;i<16;i++)pending[i]=v[i];for(int w=0;w<91;w++)pending_species[w]=species[w];stable=1;}else stable++;
  if(stable<4){held++;return 0;}
  waiting=0;stable=0;commits++;ls("LOAD_COMMIT");field("poll",live_n);field("old_xp",last[15]);field("new_xp",v[15]);ls("\n");
  /* A save transition is not a series of new kills. */
 }else if(live_have){for(int w=0;w<91;w++)if(species[w]!=previous_species[w]&&speciesname(w)){ls("SPECIES_CHANGE");field("poll",live_n);ls(" name=");ls(speciesname(w));field("before",previous_species[w]);field("after",species[w]);ls("\n");}}
 int changed=!live_have;for(int w=0;w<91;w++)previous_species[w]=species[w];for(int i=0;i<16;i++)if(v[i]!=last[i])changed=1;
 if(changed){static const char*names[]={"kills","mutants","other","mutant_xp","headshots","stealth","knife","repair","grenades","money","artifacts","anomalies","regions_candidate","blueprints_candidate","other_xp","preview_xp"};ls("SNAPSHOT");field("poll",live_n);for(int i=0;i<16;i++){field(names[i],v[i]);last[i]=v[i];}ls("\n");live_have=1;bridge_rev++;}return 1;
}
__declspec(dllexport) int luaopen_amp_live_tick(void*L){if(!live_addr)return 0;U64 t0=0,t1=0,v[16];QueryPerformanceCounter(&t0);int ok=collect(v);live_n++;if(!ok){live_bad++;stable=0;if(live_have&&!waiting){cache_clear();waiting=1;rollbacks++;ls("INVALID_HOLD_BEGIN");field("poll",live_n);ls("\n");}if(live_bad<=5){ls("INVALID");field("poll",live_n);ls("\n");}}else {seq_sample(v[0]);accept_sample(v);}if(live_n%4==1){U64 oldgood=time_good;if(time_addr[0])time_sample();if(ok&&!waiting){if(!quest_snapshot(0)){quest_bad++;if(quest_bad<=3)ls("QUEST_SNAPSHOT_REJECT\n");}else if(live_have&&time_good>oldgood&&time_have&&!time_hold){U64 tx=(time_published/3600000)*2,total=last[15]+quest_xp+tx;if(!combined_have||combined_last!=total){combined_have=1;combined_last=total;ls("COMBINED_PREVIEW");field("poll",live_n);field("core_xp",last[15]);field("main",quest_main);field("side",quest_side);field("quest_xp",quest_xp);field("time_xp",tx);field("xp_without_regions_deaths",total);ls("\n");}}}}QueryPerformanceCounter(&t1);U64 dt=t1-t0;live_sum+=dt;if(dt>live_max)live_max=dt;if(dt>live_freq/1000)live_over1ms++;int notice=seq_notice;seq_notice=0;return notice;}
__declspec(dllexport) int luaopen_amp_live_stop(void*L){live_addr=0;ls("KILL_SEQUENCE_END");field("events",seq_events);field("invalidated",seq_blocked);ls("\n");ls("PERF");field("polls",live_n);field("invalid",live_bad);field("ticks_total",live_sum);field("ticks_max",live_max);field("frequency",live_freq);field("over_1ms",live_over1ms);field("rollback_candidates",rollbacks);field("bridge_frames",bridge_frames);field("callback_samples",callback_n);field("callback_ticks_total",callback_sum);field("callback_ticks_max",callback_max);field("callback_over_1ms",callback_slow);field("held_samples",held);field("load_commits",commits);field("mixed_resets",partial);field("pending_at_stop",waiting);field("published_xp",live_have?last[15]:0);field("time_samples",time_good);field("time_invalid",time_bad);field("quest_samples",quest_good);field("quest_invalid",quest_bad);field("log_bytes",logpos);ls("\nEND\n");if(paths((const W*)L"\\Stalker2\\Saved\\AnalyticsManagerProbe_0.9.16_live.log")){H f=CreateFileW(path,0x40000000,1,0,2,0x80,0);U32 n;if(f!=(H)-1){WriteFile(f,livelog,logpos,&n,0);CloseHandle(f);}}return 0;}

/* Independent map diagnostic: 64-byte candidate records, no widget scan or XP. */
#define MS_WIDTH 64u
#define MS_MAX 4096u
static B ms_prev[MS_MAX*MS_WIDTH],ms_curr[MS_MAX*MS_WIDTH];
static U64 ms_addr,ms_cls,ms_vt,ms_freq,ms_polls,ms_bad,ms_changes,ms_ticks,ms_max_ticks;
static U32 ms_count;static int ms_have,ms_truncated;
static int ms_equal(const B*a,const B*b,U32 n){for(U32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static int ms_capture(U32 *count){B h[24],h2[16],c[8],check[16];
 if(!rd(ms_addr,h,24)||u64(h)!=ms_vt||u64(h+16)!=ms_cls||!rd(ms_cls+0x58,c,8)||u32(c)!=0x2a8)return 0;
 if(!rd(ms_addr+0x180,h2,16))return 0;U32 n=u32(h2+8),cap=u32(h2+12);U64 ptr=u64(h2);
 if(!n||n>MS_MAX||cap<n||cap>8192||!private_readable(ptr)||!rd(ptr,ms_curr,(U64)n*MS_WIDTH)||!rd(ms_addr+0x180,check,16)||!ms_equal(h2,check,16))return 0;
 U64 vt=u64(ms_curr);if(vt<base||vt>=limit)return 0;U32 matched=0;for(U32 i=0;i<n;i++)if(u64(ms_curr+i*MS_WIDTH)==vt)matched++;
 if(matched*10<n*9)return 0;*count=n;return 1;}
static U32 ms_index[8192];static U64 ms_ignored,ms_duplicates,ms_added,ms_removed;
static B ms_seen[MS_MAX];
static U32 ms_hash(U64 k){return (U32)((k>>4)^(k>>17)^(k>>33))&8191u;}
static U64 ms_key(B*r){return u64(r+8);}
static U32 ms_find(U64 k){U32 h=ms_hash(k);for(U32 j=0;j<8192;j++,h=(h+1)&8191u){U32 v=ms_index[h];if(!v)return MS_MAX;if(ms_key(ms_prev+(v-1)*MS_WIDTH)==k)return v-1;}return MS_MAX;}
static void ms_build(void){for(U32 i=0;i<8192;i++)ms_index[i]=0;for(U32 i=0;i<ms_count;i++){ms_seen[i]=0;U64 k=ms_key(ms_prev+i*MS_WIDTH);if(!k)continue;U32 h=ms_hash(k);while(ms_index[h]&&ms_key(ms_prev+(ms_index[h]-1)*MS_WIDTH)!=k)h=(h+1)&8191u;if(ms_index[h]){ms_duplicates++;continue;}ms_index[h]=i+1;}}
static U32 ms_flags(const B*r){return r[0x3a]|((U32)r[0x3b]<<8)|((U32)r[0x3c]<<16);}
static const struct {const char*name; B mask;} marker_catalog[]={
{"BaseRegion",8},
{"BedMarker",1},
{"BulbArchAnomaly",1},
{"CNPP",8},
{"Empty_DLC01",1},
{"FactionWarAttackLair",1},
{"FactionWarAttackingSquad",1},
{"FactionWarDefendSquad",1},
{"FactionWarDefendingLair",1},
{"FireWhirlArchAnomaly",1},
{"Guider",1},
{"HogweedArchAnomaly",1},
{"LocationMarker",2},
{"Medic",1},
{"MistArchAnomaly",1},
{"PlayerLandmark",1},
{"PlayerStorage",1},
{"PoppyFieldArchAnomaly",1},
{"Technician",1},
{"TestSID",4},
{"TestTitle",4},
{"TornadoArchAnomaly",1},
{"Trader",1},
{"WinderingArchAnomaly",1},
{"cement_factory",8},
{"chemical_plant",8},
{"cooling_towers",8},
{"cordon",8},
{"duga",8},
{"garbage",8},
{"generators",8},
{"hub_enerhetyk",2},
{"hub_zalesie",4},
{"iron_forest",8},
{"jupiter",8},
{"lesser_zone",8},
{"malachite",8},
{"orbita",8},
{"prypiat",8},
{"red_forest",8},
{"rostok",8},
{"sid_locations_DLC01_allies_fortification_name",1},
{"sid_locations_DLC01_archanomaly_flare_name",1},
{"sid_locations_DLC01_enemies_fortification_name",1},
{"sid_locations_DLC01_hub_kurin_name",4},
{"sid_locations_DLC01_hub_water_purification_facility_name",4},
{"sid_locations_DLC01_loc_10_tachenkos_memorial_name",2},
{"sid_locations_DLC01_loc_30_abandoned_checkpoint_name",2},
{"sid_locations_DLC01_loc_30_abk_1_name",2},
{"sid_locations_DLC01_loc_30_abk_2_name",2},
{"sid_locations_DLC01_loc_30_auxiliary_boiler_name",2},
{"sid_locations_DLC01_loc_30_bridge_to_cnpp_name",2},
{"sid_locations_DLC01_loc_30_chemical_water_treatment_tanks_name",2},
{"sid_locations_DLC01_loc_30_construction_site_name",2},
{"sid_locations_DLC01_loc_30_dead_park_name",2},
{"sid_locations_DLC01_loc_30_destroyed_generators_name",2},
{"sid_locations_DLC01_loc_30_dpp_2_name",2},
{"sid_locations_DLC01_loc_30_eastern_gateway_name",2},
{"sid_locations_DLC01_loc_30_freight_yard_name",2},
{"sid_locations_DLC01_loc_30_garage_and_car_wash_name",2},
{"sid_locations_DLC01_loc_30_gas_delay_tank_name",2},
{"sid_locations_DLC01_loc_30_industrial_site_name",2},
{"sid_locations_DLC01_loc_30_isf_name",2},
{"sid_locations_DLC01_loc_30_mab_name",2},
{"sid_locations_DLC01_loc_30_machine_shop_name",2},
{"sid_locations_DLC01_loc_30_module_ib_name",2},
{"sid_locations_DLC01_loc_30_nos_1_name",2},
{"sid_locations_DLC01_loc_30_nos_2_name",2},
{"sid_locations_DLC01_loc_30_ops_1_name",2},
{"sid_locations_DLC01_loc_30_production_workshop_name",2},
{"sid_locations_DLC01_loc_30_romashka_canteen_name",2},
{"sid_locations_DLC01_loc_30_sentry_building_name",2},
{"sid_locations_DLC01_loc_30_sf_loading_dock_name",2},
{"sid_locations_DLC01_loc_30_silicon_irradiation_facility_name",2},
{"sid_locations_DLC01_loc_30_spirit_depot_name",2},
{"sid_locations_DLC01_loc_30_substation_3_name",2},
{"sid_locations_DLC01_loc_30_tmt_name",2},
{"sid_locations_DLC01_loc_30_transformer_on_rails_name",2},
{"sid_locations_DLC01_loc_30_transport_checkpoint_name",2},
{"sid_locations_DLC01_loc_30_turbine_hall_name",2},
{"sid_locations_DLC01_loc_30_turbine_hall_roof_name",2},
{"sid_locations_DLC01_loc_30_unit_1_name",2},
{"sid_locations_DLC01_loc_30_unit_4_name",2},
{"sid_locations_DLC01_loc_30_ventilation_stack_name",2},
{"sid_locations_DLC01_loc_30_wis_1_name",2},
{"sid_locations_DLC01_loc_30_wis_2_name",2},
{"sid_locations_DLC01_loc_31_abandoned_sawmill_name",2},
{"sid_locations_DLC01_loc_31_brook_name",2},
{"sid_locations_DLC01_loc_31_builder_camp_name",2},
{"sid_locations_DLC01_loc_31_chiefs_bunker_name",2},
{"sid_locations_DLC01_loc_31_electric_maze_name",2},
{"sid_locations_DLC01_loc_31_flare_fragment_name",2},
{"sid_locations_DLC01_loc_31_iron_windbreak_name",2},
{"sid_locations_DLC01_loc_31_monitoring_spot_name",2},
{"sid_locations_DLC01_loc_31_overflow_name",2},
{"sid_locations_DLC01_loc_31_power_substation_name",2},
{"sid_locations_DLC01_loc_31_stingray_2_name",2},
{"sid_locations_DLC01_loc_31_swyd_east_checkpoint_name",2},
{"sid_locations_DLC01_loc_31_swyd_south_checkpoint_name",2},
{"sid_locations_DLC01_loc_31_swyd_west_checkpoint_name",2},
{"sid_locations_DLC01_loc_31_testing_ground_name",2},
{"sid_locations_DLC01_loc_31_testing_workshop_name",2},
{"sid_locations_DLC01_loc_31_transformer_name",2},
{"sid_locations_DLC01_loc_31_vehicle_workshop_name",2},
{"sid_locations_DLC01_loc_31_wrecked_wall_name",2},
{"sid_locations_archanomaly_bulba_name",3},
{"sid_locations_archanomaly_fire_whirl_name",3},
{"sid_locations_archanomaly_hogweed_name",3},
{"sid_locations_archanomaly_mist_name",3},
{"sid_locations_archanomaly_poppy_field_name",3},
{"sid_locations_archanomaly_tornado_name",3},
{"sid_locations_archanomaly_wandering_lights_name",3},
{"sid_locations_hub_asulym_name",2},
{"sid_locations_hub_chemplant_name",2},
{"sid_locations_hub_enerhetyk_name",2},
{"sid_locations_hub_ikar_name",2},
{"sid_locations_hub_malahit_name",4},
{"sid_locations_hub_rookievillage_name",2},
{"sid_locations_hub_rostok_name",6},
{"sid_locations_hub_shevchenko_name",2},
{"sid_locations_hub_sultansk_name",2},
{"sid_locations_hub_terricon_name",2},
{"sid_locations_hub_yanov_name",4},
{"sid_locations_hub_zalesie_name",4},
{"sid_locations_loc_01_arms_name",2},
{"sid_locations_loc_01_balloon_tower_name",2},
{"sid_locations_loc_01_barge_name",2},
{"sid_locations_loc_01_boiler_house_name",2},
{"sid_locations_loc_01_cabin__name",2},
{"sid_locations_loc_01_cabin_name",2},
{"sid_locations_loc_01_cave_by_the_barge_name",2},
{"sid_locations_loc_01_cave_under_the_mill_name",2},
{"sid_locations_loc_01_central_checkpoint_name",2},
{"sid_locations_loc_01_comms_point_name",2},
{"sid_locations_loc_01_concrete_tunnel_name",2},
{"sid_locations_loc_01_cowsheds_name",2},
{"sid_locations_loc_01_deaf_meadow_name",2},
{"sid_locations_loc_01_dire_thicket_name",2},
{"sid_locations_loc_01_eastern_checkpoint_name",2},
{"sid_locations_loc_01_fallen_helicopter_name",2},
{"sid_locations_loc_01_fault_name",2},
{"sid_locations_loc_01_fishermans_house_name",2},
{"sid_locations_loc_01_foresters_shack_name",2},
{"sid_locations_loc_01_gaffers_house_name",2},
{"sid_locations_loc_01_hill_house_name",2},
{"sid_locations_loc_01_lenss_garage_name",2},
{"sid_locations_loc_01_levitating_silo_name",2},
{"sid_locations_loc_01_lonely_hut_name",2},
{"sid_locations_loc_01_magnetic_cave_name",2},
{"sid_locations_loc_01_monitoring_station_name",2},
{"sid_locations_loc_01_northern_checkpoint_name",2},
{"sid_locations_loc_01_old_bridge_name",2},
{"sid_locations_loc_01_old_mill_name",2},
{"sid_locations_loc_01_perimeter_decontamination_center_name",2},
{"sid_locations_loc_01_pol_depot_name",2},
{"sid_locations_loc_01_post_office_name",2},
{"sid_locations_loc_01_radiation_hazard_signs_storage_name",2},
{"sid_locations_loc_01_rf_control_point_name",2},
{"sid_locations_loc_01_ribs_name",2},
{"sid_locations_loc_01_rudnya_veresnya_name",2},
{"sid_locations_loc_01_scientists_bunker_name",2},
{"sid_locations_loc_01_sphere_name",2},
{"sid_locations_loc_01_sphere_tunnel_name",2},
{"sid_locations_loc_01_supply_depot_name",2},
{"sid_locations_loc_01_utility_tunnel_name",2},
{"sid_locations_loc_01_wastewater_treatment_plant_name",2},
{"sid_locations_loc_01_water_tower_name",2},
{"sid_locations_loc_01_zalissya_bar_name",2},
{"sid_locations_loc_02_commissary_name",2},
{"sid_locations_loc_02_depot_name",2},
{"sid_locations_loc_02_detention_center_name",2},
{"sid_locations_loc_02_electric_field_name",2},
{"sid_locations_loc_02_excavation_name",2},
{"sid_locations_loc_02_explosion_funnel_name",2},
{"sid_locations_loc_02_factory_name",2},
{"sid_locations_loc_02_flea_market_name",2},
{"sid_locations_loc_02_hlynka_name",2},
{"sid_locations_loc_02_hydroelectric_station_name",2},
{"sid_locations_loc_02_iron_forest_gate_name",2},
{"sid_locations_loc_02_maze_name",2},
{"sid_locations_loc_02_outpost_name",2},
{"sid_locations_loc_02_plant_boiler_station_name",2},
{"sid_locations_loc_02_plant_name",2},
{"sid_locations_loc_02_poisonous_hole_name",2},
{"sid_locations_loc_02_the_brood_name",2},
{"sid_locations_loc_02_the_wards_outpost_name",2},
{"sid_locations_loc_02_vehicle_graveyard_name",2},
{"sid_locations_loc_02_x18_lab_name",2},
{"sid_locations_loc_02_zapillya_name",2},
{"sid_locations_loc_03_central_elevator_name",2},
{"sid_locations_loc_03_chemical_tanks_name",2},
{"sid_locations_loc_03_maintenance_yard_name",2},
{"sid_locations_loc_03_motor_depot_name",2},
{"sid_locations_loc_03_pallet_warehouse_name",2},
{"sid_locations_loc_03_pontoon_bridge_name",2},
{"sid_locations_loc_04_azimuth_station_name",2},
{"sid_locations_loc_04_boathouse_name",2},
{"sid_locations_loc_04_lodochkas_lab_name",2},
{"sid_locations_loc_04_polissya_collective_farm_name",2},
{"sid_locations_loc_04_pontoon_depot_name",2},
{"sid_locations_loc_04_quiets_camp_name",2},
{"sid_locations_loc_04_sand_mine_name",2},
{"sid_locations_loc_04_sawmill_name",2},
{"sid_locations_loc_04_scar_name",2},
{"sid_locations_loc_04_stone_village_name",2},
{"sid_locations_loc_04_waste_processing_station_name",2},
{"sid_locations_loc_05_boiler_name",2},
{"sid_locations_loc_05_canning_factory_name",2},
{"sid_locations_loc_05_cave_network_name",2},
{"sid_locations_loc_05_circus_name",2},
{"sid_locations_loc_05_claw_name",2},
{"sid_locations_loc_05_dredger_name",2},
{"sid_locations_loc_05_fish_farm_name",2},
{"sid_locations_loc_05_fishermans_cabins_name",2},
{"sid_locations_loc_05_fishing_pier_name",2},
{"sid_locations_loc_05_forestry_name",2},
{"sid_locations_loc_05_gas_station_name",2},
{"sid_locations_loc_05_hydrodynamics_lab_name",2},
{"sid_locations_loc_05_izumrudne_name",2},
{"sid_locations_loc_05_kupovate_collective_farm_name",2},
{"sid_locations_loc_05_lviv_name",2},
{"sid_locations_loc_05_marshes_name",2},
{"sid_locations_loc_05_old_barge_name",2},
{"sid_locations_loc_05_opachychi_name",2},
{"sid_locations_loc_05_port_cranes_name",2},
{"sid_locations_loc_05_railway_maintenance_facility_name",2},
{"sid_locations_loc_05_repair_quay_name",2},
{"sid_locations_loc_05_roadside_shop_name",2},
{"sid_locations_loc_05_snork_cave_name",2},
{"sid_locations_loc_05_swamp_tram_name",2},
{"sid_locations_loc_05_vent_name",2},
{"sid_locations_loc_05_weather_station_name",2},
{"sid_locations_loc_06_abandoned_hamlet_name",2},
{"sid_locations_loc_06_burnt_farmstead_name",2},
{"sid_locations_loc_06_clear_sky_base_name",2},
{"sid_locations_loc_06_fishing_hamlet_name",2},
{"sid_locations_loc_06_horodyshche_hamlet_name",2},
{"sid_locations_loc_06_lonely_grave_name",2},
{"sid_locations_loc_06_old_church_name",2},
{"sid_locations_loc_06_pumping_station_name",2},
{"sid_locations_loc_06_second_vanguard_name",2},
{"sid_locations_loc_06_trailer_camp_name",2},
{"sid_locations_loc_07_arl_building_name",2},
{"sid_locations_loc_07_sircaa_exterior_checkpoint_name",2},
{"sid_locations_loc_07_sircaa_main_building_name",2},
{"sid_locations_loc_08_burning_fire_depot_name",2},
{"sid_locations_loc_08_field_radiobiology_base_name",2},
{"sid_locations_loc_08_material_assets_storage_name",2},
{"sid_locations_loc_08_modular_pumping_station_name",2},
{"sid_locations_loc_08_nagirtsi_village_cemetery_name",2},
{"sid_locations_loc_08_red_fortress_name",2},
{"sid_locations_loc_08_skd_assembly_unit_name",2},
{"sid_locations_loc_08_south_cooling_tower_name",2},
{"sid_locations_loc_10_cage_name",2},
{"sid_locations_loc_10_concrete_forest_name",2},
{"sid_locations_loc_10_damb_name",2},
{"sid_locations_loc_10_daredevil_path_name",2},
{"sid_locations_loc_10_eastern_tunnel_name",2},
{"sid_locations_loc_10_floodplain_name",2},
{"sid_locations_loc_10_hangar_name",2},
{"sid_locations_loc_10_hell_name",2},
{"sid_locations_loc_10_intercom_tower_name",2},
{"sid_locations_loc_10_kopachi_name",2},
{"sid_locations_loc_10_machine_tractor_station_name",2},
{"sid_locations_loc_10_reloading_point_name",2},
{"sid_locations_loc_10_temporary_wearhouse_name",2},
{"sid_locations_loc_11_agroprom_factory_name",2},
{"sid_locations_loc_11_agroprom_research_institute_name",2},
{"sid_locations_loc_11_army_warehouses_name",2},
{"sid_locations_loc_11_bloodsucker_village_name",2},
{"sid_locations_loc_11_military_tunnel_name",2},
{"sid_locations_loc_11_mire_name",2},
{"sid_locations_loc_11_promin_cmd_factory_name",2},
{"sid_locations_loc_11_roofed_warehouse_name",2},
{"sid_locations_loc_11_stechanka_name",2},
{"sid_locations_loc_11_storage_on_the_hill_name",2},
{"sid_locations_loc_11_toxic_bog_name",2},
{"sid_locations_loc_11_transformer_on_the_island_name",2},
{"sid_locations_loc_12_brain_scorcher_name",2},
{"sid_locations_loc_12_energiya_vehicle_station_name",2},
{"sid_locations_loc_12_level_crossing_name",2},
{"sid_locations_loc_12_malachite_checkpoint_name",2},
{"sid_locations_loc_12_malachite_railway_tunnel_name",2},
{"sid_locations_loc_12_malachite_repair_facility_name",2},
{"sid_locations_loc_12_monolithian_gathering_name",2},
{"sid_locations_loc_12_scorcher_checkpoint_name",2},
{"sid_locations_loc_12_scorcher_technical_tunnel_name",2},
{"sid_locations_loc_12_troposphere_comm_station_name",2},
{"sid_locations_loc_12_vpc_dzerkalo_name",2},
{"sid_locations_loc_12_x17_lab_name",2},
{"sid_locations_loc_13_arms_depot_name",2},
{"sid_locations_loc_13_block_d_name",2},
{"sid_locations_loc_13_chornobyl_2_checkpoint_name",2},
{"sid_locations_loc_13_city_boiler_house_name",2},
{"sid_locations_loc_13_commissary_store_name",2},
{"sid_locations_loc_13_comms_center_name",2},
{"sid_locations_loc_13_cooling_system_name",2},
{"sid_locations_loc_13_crystal_scs_name",2},
{"sid_locations_loc_13_duga_substation_name",2},
{"sid_locations_loc_13_fire_depot_name",2},
{"sid_locations_loc_13_garages_name",2},
{"sid_locations_loc_13_grocery_store_name",2},
{"sid_locations_loc_13_infirmary_name",2},
{"sid_locations_loc_13_kindergarten_name",2},
{"sid_locations_loc_13_military_unit_name",2},
{"sid_locations_loc_13_officers_quarters_name",2},
{"sid_locations_loc_13_pioneer_camp_bus_stop_name",2},
{"sid_locations_loc_13_radio_center_club_name",2},
{"sid_locations_loc_13_school_name",2},
{"sid_locations_loc_13_school_stadium_name",2},
{"sid_locations_loc_13_tech_zone_checkpoint_name",2},
{"sid_locations_loc_13_technical_tunnel_descent_name",2},
{"sid_locations_loc_13_vehicle_park_name",2},
{"sid_locations_loc_13_watchpost_name",2},
{"sid_locations_loc_14_buryakivka_name",2},
{"sid_locations_loc_14_chystohalivka_name",2},
{"sid_locations_loc_14_rostok_depot_name",2},
{"sid_locations_loc_14_scientist_helicopter_name",2},
{"sid_locations_loc_14_underpass_exit_name",2},
{"sid_locations_loc_14_volkhov_sam_name",2},
{"sid_locations_loc_15_agricultural_workshop_name",2},
{"sid_locations_loc_15_car_dump_name",2},
{"sid_locations_loc_15_chasm_name",2},
{"sid_locations_loc_15_choppers_field__name",2},
{"sid_locations_loc_15_choppers_field_name",2},
{"sid_locations_loc_15_drainage__name",2},
{"sid_locations_loc_15_drainage_name",2},
{"sid_locations_loc_15_pipe_yard_name",2},
{"sid_locations_loc_15_rozsokha_station_name",2},
{"sid_locations_loc_15_scientist_bunker_name",2},
{"sid_locations_loc_15_trailer_dump_name",2},
{"sid_locations_loc_15_tunnel_under_lake_name",2},
{"sid_locations_loc_15_yantar_production_complex_name",2},
{"sid_locations_loc_17_burning_rift_name",2},
{"sid_locations_loc_17_cherevach_cemetery_name",2},
{"sid_locations_loc_17_cherevach_name",2},
{"sid_locations_loc_17_conflagration_name",2},
{"sid_locations_loc_17_distribution_substation_name",2},
{"sid_locations_loc_17_fairy_tale_pioneer_camp_name",2},
{"sid_locations_loc_17_helicopter_base_name",2},
{"sid_locations_loc_17_helicopter_wreck_name",2},
{"sid_locations_loc_17_krug_antenna_complex_name",2},
{"sid_locations_loc_17_orbita_station_name",2},
{"sid_locations_loc_17_perimeter_dam_name",2},
{"sid_locations_loc_17_peruns_hill_name",2},
{"sid_locations_loc_17_repair_station_name",2},
{"sid_locations_loc_17_rozyizhdzhe_name",2},
{"sid_locations_loc_17_swinery_name",2},
{"sid_locations_loc_17_x15_lab_name",2},
{"sid_locations_loc_18_abandoned_farmstead_name",2},
{"sid_locations_loc_18_death_cave_name",2},
{"sid_locations_loc_18_electro_tunnel_name",2},
{"sid_locations_loc_18_lokomotyv_vehicle_station_name",2},
{"sid_locations_loc_18_military_checkpoint_name",2},
{"sid_locations_loc_18_mill_name",2},
{"sid_locations_loc_18_mindscrew_name",2},
{"sid_locations_loc_18_nuclear_waste_burial_name",2},
{"sid_locations_loc_18_outer_checkpoint_name",2},
{"sid_locations_loc_18_pig_farm_name",2},
{"sid_locations_loc_18_transport_tunnel_name",2},
{"sid_locations_loc_18_tunnel_camp_name",2},
{"sid_locations_loc_19_bridge_to_lymansk_name",2},
{"sid_locations_loc_19_bulldoser_cave_name",2},
{"sid_locations_loc_19_containers__name",2},
{"sid_locations_loc_19_containers_name",2},
{"sid_locations_loc_19_forest_cemetery_name",2},
{"sid_locations_loc_19_lishchyna_facility_name",2},
{"sid_locations_loc_19_machine_park_name",2},
{"sid_locations_loc_19_mirage_name",2},
{"sid_locations_loc_19_old_mine_name",2},
{"sid_locations_loc_19_pile_driver_name",2},
{"sid_locations_loc_19_quarry_name",2},
{"sid_locations_loc_19_symbiont_name",2},
{"sid_locations_loc_19_witchs_circle_name",2},
{"sid_locations_loc_20_bog_poppers_name",2},
{"sid_locations_loc_20_boundary_name",2},
{"sid_locations_loc_20_bridge_of_death_name",2},
{"sid_locations_loc_20_caving_name",2},
{"sid_locations_loc_20_conjoined_wagons_name",2},
{"sid_locations_loc_20_dusty_cable_tunnel_name",2},
{"sid_locations_loc_20_klyvyny_waypoint_name",2},
{"sid_locations_loc_20_lisovyi_name",2},
{"sid_locations_loc_20_offloading_terminal_name",2},
{"sid_locations_loc_20_spark_bunker_name",2},
{"sid_locations_loc_20_yaniv_name",2},
{"sid_locations_loc_20_yaniv_station_name",2},
{"sid_locations_loc_21_bread_factory_name",2},
{"sid_locations_loc_21_cdia_name",2},
{"sid_locations_loc_21_fluoridation_station_name",2},
{"sid_locations_loc_21_market_name",2},
{"sid_locations_loc_21_mobile_building_enterprise_name",2},
{"sid_locations_loc_21_prypiat_substation_name",2},
{"sid_locations_loc_21_science_campus_checkpoint_name",2},
{"sid_locations_loc_21_ses_polygon_name",2},
{"sid_locations_loc_21_wsd_base_name",2},
{"sid_locations_loc_22_city_park_name",2},
{"sid_locations_loc_22_ferris_wheel_name",2},
{"sid_locations_loc_22_music_school_name",2},
{"sid_locations_loc_22_olimpiya_cafe_name",2},
{"sid_locations_loc_22_polissya_hotel_name",2},
{"sid_locations_loc_22_prometheus_movie_theater_name",2},
{"sid_locations_loc_22_shopping_mall_name",2},
{"sid_locations_loc_24_bookstore_name",2},
{"sid_locations_loc_24_csc_name",2},
{"sid_locations_loc_24_department_store_name",2},
{"sid_locations_loc_24_industrial_hospital_126_name",2},
{"sid_locations_loc_24_kolosok_bakery_name",2},
{"sid_locations_loc_24_laundry_name",2},
{"sid_locations_loc_24_meat_fish_vegetables_name",2},
{"sid_locations_loc_24_playground_name",2},
{"sid_locations_loc_24_prypiat_1_checkpoint_name",2},
{"sid_locations_loc_24_river_port_name",2},
{"sid_locations_loc_24_school_1_name",2},
{"sid_locations_loc_24_school_stadium_name",2},
{"sid_locations_loc_24_strumok_milk_shop_name",2},
{"sid_locations_loc_24_sunny_kindergarten_name",2},
{"sid_locations_loc_24_white_house_name",2},
{"sid_locations_loc_24_zustrich_canteen_name",2},
{"sid_locations_loc_25_abandoned_science_campus_name",2},
{"sid_locations_loc_25_friendship_kindergarten_name",2},
{"sid_locations_loc_25_start_shop_name",2},
{"sid_locations_mutpartspack_hunters_lodge_name",2},
{"sid_locations_region_cement_factory_name",2},
{"sid_locations_region_chemical_plant_name",2},
{"sid_locations_rostok_location",2},
{"sid_locations_skadovsk_name",2},
{"sid_locations_supack_Kazkovy_Hub2_name",4},
{"sid_locations_supack_Kazkovy_Hub_name",4},
{"sid_misc_DLC01_pda_Map_MarkerAlliedAssault",1},
{"sid_misc_DLC01_pda_Map_MarkerEnemyAssault",1},
{"sid_misc_pda_Map_MarkerBed",1},
{"sid_misc_pda_Map_MarkerPlayerStorage",1},
{"sircaa",8},
{"supack_Kazkovy_Hub",4},
{"supack_Kazkovy_Hub2",4},
{"swamp",8},
{"wild_island",8},
{"yanov",8},
{"yantar",8},
{"zaton",8},
};

static B map_id_kind[262144],map_id_ready[262144];
static U32 map_keys[MS_MAX],map_old_keys[MS_MAX],map_states[MS_MAX],map_old_states[MS_MAX],map_n,map_old_n;
static U64 map_ptrs[MS_MAX];static U32 map_protos[MS_MAX];
static U64 map_child_fail,map_child_reads,map_unclassified,map_over1ms;
static U32 map_last_totals[4];static int map_sample_ok;
static U32 map_kind(U32 id,B type,char*name){
 if(!sid_anchored||!id||id>=262144)return 0;
 if(!map_id_ready[id]){char x[128];if(!read_sid(id,x))return 0;B mask=0;for(U32 i=0;i<sizeof(marker_catalog)/sizeof(marker_catalog[0]);i++)if(eq(x,marker_catalog[i].name)){mask=marker_catalog[i].mask;break;}
 if(prefix(x,"sid_locations_"))mask|=16;if(prefix(x,"sid_locations_archanomaly_")||prefix(x,"sid_locations_DLC01_archanomaly_")||eq(x,"BaseRegion"))mask=16;
 map_id_kind[id]=mask;map_id_ready[id]=1;}
 B mask=map_id_kind[id];U32 kind=0;
 /* Type 25 and 13 are empirical candidates. Unclassified names remain visible, but do not earn preview XP. */
 if(type==13&&(mask&6))kind=2;else if(type==25&&(mask&6))kind=1;else if(type==26&&(mask&8)&&!(mask&6))kind=3;else if(mask&30)kind=4;
 if(kind&&name&&!read_sid(id,name))return 0;return kind;
}
static void map_line(const char*label,U32 key,U32 state,U32 old,U64 ptr,U32 proto){char name[128];U32 id=key>>8;B type=(B)key;U32 kind=map_kind(id,type,name);if(!kind)return;
 if(logpos>sizeof(livelog)-8192){ms_truncated=1;return;}
 ls(label);field("poll",ms_polls);field("id",id);field("type",type);field("kind",kind);field("state",state);if(old!=0xffffffffu)field("old_state",old);field("key",ptr);field("proto_candidate",proto);ls(" sid=");ls(name);ls("\n");}
static void ms_sample(void){map_sample_ok=0;U32 n=0;U64 t0=0,t1=0;QueryPerformanceCounter(&t0);ms_polls++;
 if(!ms_capture(&n)){ms_bad++;if(ms_bad<=10){ls("MAP_READ_REJECT");field("poll",ms_polls);ls("\n");}goto finish;}
 U64 failures_before=map_child_fail;map_n=0;U32 totals[4]={0,0,0,0};U32 unknown=0;U64 vt=u64(ms_curr);
 for(U32 i=0;i<n;i++){B*r=ms_curr+i*MS_WIDTH;B data[152];U64 ptr=ms_key(r);if(u64(r)!=vt||!ptr)continue;
 map_child_reads++;if(!rd(ptr,data,sizeof(data))){map_child_fail++;continue;}
 /* Shared sentinel in observed records, limits false SID matches. */
 if(u64(data+0x68)!=vt)continue;
 U32 id=u32(data+0x90);B state=data[0x80],type=data[0x81];if(state>8)continue;
 U32 kind=map_kind(id,type,0);if(!kind){unknown++;continue;}if(kind==4)unknown++;U32 key=(id<<8)|type;
 U32 j=0;for(;j<map_n;j++)if(map_keys[j]==key)break;
 if(j<map_n){if(map_states[j]!=state)map_states[j]=255;continue;}
 map_keys[map_n]=key;map_states[map_n]=state;map_ptrs[map_n]=ptr;map_protos[map_n++]=u32(data+44);
 }
 if(map_child_fail!=failures_before)goto finish;for(U32 i=0;i<map_n;i++)if(map_states[i]==255)goto finish;map_sample_ok=1;
 for(U32 i=0;i<map_n;i++){U32 key=map_keys[i],state=map_states[i],old=0;for(;old<map_old_n;old++)if(map_old_keys[old]==key)break;
 if(old==map_old_n||map_old_states[old]!=state){ms_changes++;map_line(state==255?"MAP_DUPLICATE_CONFLICT":old==map_old_n?"MAP_OBJECT":"MAP_OBJECT_CHANGE",key,state,old==map_old_n?0xffffffffu:map_old_states[old],map_ptrs[i],map_protos[i]);}}
 for(U32 i=0;i<map_n;i++)if(map_states[i]==3){U32 k=map_kind(map_keys[i]>>8,(B)map_keys[i],0);if(k<4)totals[k]++;}
 for(U32 i=0;i<map_old_n;i++){U32 j=0;for(;j<map_n;j++)if(map_keys[j]==map_old_keys[i])break;if(j==map_n){ms_removed++;map_line("MAP_OBJECT_MISSING",map_old_keys[i],255,map_old_states[i],0,0);}}
 if(!ms_have||totals[1]!=map_last_totals[1]||totals[2]!=map_last_totals[2]||totals[3]!=map_last_totals[3]||ms_polls%30==0){ls("MAP_PREVIEW_UNVERIFIED");field("poll",ms_polls);field("objects",map_n);field("locations_state3",totals[1]);field("hubs_state3",totals[2]);field("regions_state3",totals[3]);field("xp_candidate",totals[1]*20+totals[2]*40+totals[3]*80);field("unclassified",unknown);ls("\n");}
 for(U32 i=0;i<4;i++)map_last_totals[i]=totals[i];for(U32 i=0;i<map_n;i++){map_old_keys[i]=map_keys[i];map_old_states[i]=map_states[i];}map_old_n=map_n;map_unclassified=unknown;ms_count=n;ms_have=1;
 finish:QueryPerformanceCounter(&t1);if(t1>=t0){U64 dt=t1-t0;ms_ticks+=dt;if(dt>ms_max_ticks)ms_max_ticks=dt;if(dt>ms_freq/1000)map_over1ms++;}}
__declspec(dllexport) int luaopen_amp_map_start(void*L){ms_addr=0;map_old_n=0;map_child_reads=map_child_fail=map_over1ms=map_unclassified=0;for(U32 i=0;i<262144;i++)map_id_ready[i]=0;ms_have=ms_truncated=0;ms_count=0;ms_ignored=ms_duplicates=ms_added=ms_removed=0;ms_polls=ms_bad=ms_changes=ms_ticks=ms_max_ticks=0;logpos=0;ls("AMP 0.9.16 MAP DIAGNOSTIC; candidate layout only; no game writes\n");B b[64];base=(U64)GetModuleHandleW(0);limit=0;if(!rd(base,b,64)||b[0]!='M'||b[1]!='Z')return 0;U32 off=u32(b+60),sz=0;if(off>=0x100000||!rd(base+off,b,64)||u32(b)!=0x4550||!rd(base+off+80,&sz,4)||sz!=0xb972000)return 0;limit=base+sz;
 if(!paths((const W*)L"\\Stalker2\\Saved\\AMP_map_request.txt"))return 0;H f=CreateFileW(path,0x80000000,7,0,3,0x80,0);if(f==(H)-1)return 0;U32 n=0;int ok=ReadFile(f,req,sizeof(req)-1,&n,0);CloseHandle(f);if(!ok)return 0;req[n]=0;const char*p=req;U64 a=readhex(&p);if(!rd(a,b,24))return 0;ms_vt=u64(b);ms_cls=u64(b+16);if(!rd(ms_cls+0x58,b,8)||u32(b)!=0x2a8||!QueryPerformanceFrequency(&ms_freq)||!ms_freq)return 0;sid_anchored=anchors();ms_addr=a;ms_sample();if(!ms_have){ms_addr=0;return 0;}return 1;}
__declspec(dllexport) int luaopen_amp_map_tick(void*L){if(ms_addr)ms_sample();return 0;}
__declspec(dllexport) int luaopen_amp_map_stop(void*L){ms_addr=0;ls("MAP_PERF");field("polls",ms_polls);field("invalid",ms_bad);field("changes",ms_changes);field("last_count",ms_count);field("ticks_total",ms_ticks);field("ticks_max",ms_max_ticks);field("frequency",ms_freq);field("ignored",ms_ignored);field("duplicates",ms_duplicates);field("added",ms_added);field("removed",ms_removed);field("child_reads",map_child_reads);field("child_fail",map_child_fail);field("over_1ms",map_over1ms);field("unclassified",map_unclassified);field("truncated",ms_truncated);ls("\nEND\n");if(!paths((const W*)L"\\Stalker2\\Saved\\AnalyticsManagerProbe_0.9.16_map_live.log"))return 0;H f=CreateFileW(path,0x40000000,1,0,2,0x80,0);if(f==(H)-1)return 0;U32 n=0;int ok=WriteFile(f,livelog,logpos,&n,0);CloseHandle(f);return ok&&n==logpos?1:0;}

/* ESR 2 beta: coherent raw counters, no game writes, no UI dependencies. */
#define ESR_FIELDS 51
static U64 esr_frame[ESR_FIELDS],esr_candidate[ESR_FIELDS],esr_revision,esr_ack,esr_bad,esr_samples,esr_ticks,esr_max;
static unsigned esr_cursor,esr_stable;static U64 esr_map_commit;static int esr_have,esr_open,esr_ready,esr_hold;
static int esr_map_bind(U64 a){B b[24];base=(U64)GetModuleHandleW(0);limit=base+esr_image_size;if(!rd(a,b,24))return 0;ms_vt=u64(b);ms_cls=u64(b+16);if(!rd(ms_cls+0x58,b,8)||u32(b)!=0x2a8)return 0;ms_addr=a;ms_freq=live_freq;ms_have=0;map_old_n=0;ms_polls=ms_bad=ms_changes=ms_ticks=ms_max_ticks=map_child_reads=map_child_fail=0;for(U32 i=0;i<262144;i++)map_id_ready[i]=0;return 1;}
__declspec(dllexport) int luaopen_esr_start(void*L){esr_ready=esr_have=esr_open=esr_hold=0;esr_revision=esr_ack=esr_bad=esr_samples=esr_ticks=esr_max=0;esr_stable=0;esr_map_commit=0;ms_addr=0;luaopen_amp_live_start(L);if(!live_addr||!time_addr[0]||!time_addr[1])return 0;const char*p=req;for(int i=0;i<3;i++){while(*p==' ')p++;readhex(&p);}while(*p==' ')p++;U64 a=readhex(&p);if(!esr_map_bind(a)){live_addr=0;return 0;}return 1;}
static int esr_publish(U64*v){int decrease=0,same=1;for(int i=0;i<ESR_FIELDS;i++){if(esr_have&&i!=15&&v[i]<esr_frame[i])decrease=1;if(v[i]!=esr_candidate[i])same=0;}if(!esr_have||decrease||esr_hold){if(!same||!esr_stable){for(int i=0;i<ESR_FIELDS;i++)esr_candidate[i]=v[i];esr_stable=1;}else esr_stable++;esr_hold=1;esr_ready=0;if(esr_stable<4)return 0;}esr_hold=0;esr_stable=0;int changed=!esr_have;for(int i=0;i<ESR_FIELDS;i++){if(esr_frame[i]!=v[i])changed=1;esr_frame[i]=v[i];}esr_have=esr_ready=1;if(changed){esr_revision++;ls("ESR_FRAME");field("revision",esr_revision);field("core",v[15]);field("main",v[16]);field("side",v[17]);field("hours",v[18]);field("locations",v[19]);field("hubs",v[20]);field("regions",v[21]);ls("\n");}return 1;}
__declspec(dllexport) int luaopen_esr_tick(void*L){if(!live_addr||!ms_addr)return 0;U64 t0,t1,v[ESR_FIELDS];QueryPerformanceCounter(&t0);live_n++;int ok=collect(v);if(!ok||!sid_anchored){live_bad++;esr_ready=0;esr_hold=1;esr_stable=0;goto end;}if(!accept_sample(v)||waiting){esr_ready=0;esr_hold=1;esr_stable=0;goto end;}if(live_n%4==1||!esr_have){if(esr_map_commit!=commits){for(U32 i=0;i<262144;i++)map_id_ready[i]=0;esr_map_commit=commits;}U64 tg=time_good;time_sample();if(time_good==tg||time_hold||!quest_snapshot(0)){esr_ready=0;esr_hold=1;esr_stable=0;goto end;}ms_sample();if(!map_sample_ok||map_last_totals[3]>23||map_n<100){esr_ready=0;esr_hold=1;esr_stable=0;goto end;}for(int i=0;i<16;i++)v[i]=last[i];v[16]=quest_main;v[17]=quest_side;v[18]=time_published/3600000;v[19]=map_last_totals[1];v[20]=map_last_totals[2];v[21]=map_last_totals[3];for(int i=0;i<29;i++)v[22+i]=kill_counts[i];esr_publish(v);}end:QueryPerformanceCounter(&t1);esr_samples++;esr_ticks+=t1-t0;if(t1-t0>esr_max)esr_max=t1-t0;return esr_ready?1:0;}
__declspec(dllexport) int luaopen_esr_begin(void*L){esr_open=0;if(!esr_ready||esr_ack==esr_revision)return 0;esr_cursor=0;esr_open=1;return 1;}
__declspec(dllexport) int luaopen_esr_next(void*L){if(!esr_open||esr_cursor>=ESR_FIELDS*16)return 0;unsigned i=esr_cursor++;return (int)((esr_frame[i/16]>>((i%16)*4))&15);}
__declspec(dllexport) int luaopen_esr_end(void*L){int ok=esr_open&&esr_cursor==ESR_FIELDS*16&&esr_ready;esr_open=0;if(ok)esr_ack=esr_revision;return ok;}
static U64 phase_start[3],phase_total[3],phase_max[3],phase_count[3];
static void phase_begin(int i){phase_start[i]=0;QueryPerformanceCounter(&phase_start[i]);}
static void phase_end(int i){U64 now=0;if(phase_start[i]&&QueryPerformanceCounter(&now)&&now>=phase_start[i]){U64 dt=now-phase_start[i];phase_total[i]+=dt;phase_count[i]++;if(dt>phase_max[i])phase_max[i]=dt;}phase_start[i]=0;}
#define PHASE(name,i) __declspec(dllexport) int luaopen_esr_##name##_begin(void*L){phase_begin(i);return 0;} __declspec(dllexport) int luaopen_esr_##name##_end(void*L){phase_end(i);return 0;}
PHASE(bridge,0) PHASE(rank,1) PHASE(ui,2)
static const struct {const char*sid; U32 xp;} esr_artifact_catalog[]={
{"Artifact_WaterDrip",150},
{"DLC01_ArtifactHeartofChimera",150},
{"EArtifactFlash",20},
{"EArtifactSoul",40},
{"EArtifactSnowflake",20},
{"GArtifactNightStar",60},
{"EArtifactDummy",20},
{"CArtifactCrystalThorn",20},
{"EArtifactBattery",20},
{"FArtifactCrystal",20},
{"EArtifactMoonlight",40},
{"FArtifactMomsBeads",20},
{"EArtifactJellyFish",20},
{"EArtifactTow",40},
{"EArtifactThunderHedgehog",40},
{"EArtifactWorm",20},
{"EArtifactCloud",40},
{"EArtifactAtom",60},
{"EArtifactRazor",60},
{"EArtifactSparkler",20},
{"FArtifactFireBall",20},
{"GArtifactGoldFish",20},
{"FArtifactSteak",20},
{"GArtifactStoneDrop",20},
{"FArtifactBakedBolts",40},
{"FArtifactGlass",20},
{"FArtifactDeadSponge",40},
{"FArtifactHellishHedgehog",40},
{"FArtifactPlasma",40},
{"FArtifactCandle",60},
{"FArtifactRingOmnipotence",100},
{"FArtifactFireworks",60},
{"FArtifactCore",60},
{"FArtifactBurntHunk",20},
{"FArtifactResin",20},
{"GArtifactSpring",40},
{"CArtifactPellicle",60},
{"CArtifactChunkMeat",20},
{"GArtifactGravy",20},
{"FArtifactDrops",20},
{"FArtifactEye",20},
{"CArtifactBun",40},
{"CArtifactThorn",20},
{"GArtifactWrenched",20},
{"GArtifactBloodStone",20},
{"GArtifactGraphiteBlock",40},
{"GArtifactSplitStone",60},
{"GArtifactTrunk",20},
{"GArtifactRubiksCube",100},
{"GArtifactSponge",20},
{"GArtifactHedgehog",40},
{"GArtifactBud",60},
{"GArtifactPlane",20},
{"CArtifactMica",20},
{"CArtifactBubble",20},
{"CArtifactSlime",20},
{"CArtifactSlug",20},
{"CArtifactEchinus",40},
{"GArtifactCompass",100},
{"CArtifactKryptonite",20},
{"CArtifactBung",20},
{"EArtifactCrystalGlass",60},
{"CArtifactCottonWool",20},
{"GArtifactLandSlug",20},
{"CArtifactRosin",40},
{"CArtifactPlasticine",40},
{"EArtifactDope",100},
{"CArtifactBouncyBall",60},
{"CArtifactDevilsMushroom",60},
{"EArtifactChocolate",20},
{"CArtifactLiquidStone",100},
{"PArtifactBrain",60},
{"AArtifactWeirdBall",150},
{"AArtifactWeirdWater",150},
{"AArtifactWeirdNut",150},
{"AArtifactWeirdFlower",150},
{"AArtifactWeirdBolt",150},
{"AArtifactWeirdKettle",150},
};

static U32 esr_artifact_reward(const char*sid){for(U32 i=0;i<sizeof(esr_artifact_catalog)/sizeof(esr_artifact_catalog[0]);i++)if(eq(sid,esr_artifact_catalog[i].sid))return esr_artifact_catalog[i].xp;return 60;}
/* Manual status report only. Never infer a prototype from opaque instance keys. */
static void esr_artifact_report(void){B b[24];U32 count;
 if(!esr_ready||!live_addr||!rd(live_addr,b,24)||u64(b)!=live_vtable||u64(b+16)!=live_class){ls("ARTIFACT_REPORT_NOT_READY\n");return;}
 if(snap(0x4e0,12,&count)){ls("ARTIFACT_FOUND_SET");field("count",count);ls("\n");for(U32 i=0;i<live_slots;i++)if(active_slot(i)){ls("ARTIFACT_FOUND_KEY");field("id",u32(liveentries+i*12));ls("\n");}}else ls("ARTIFACT_FOUND_SET_INVALID\n");
 if(snap(0x530,12,&count)){ls("ARTIFACT_ARCH_SET");field("count",count);ls("\n");for(U32 i=0;i<live_slots;i++)if(active_slot(i)){U32 id=u32(liveentries+i*12);char sid[128];ls("ARTIFACT_ARCH_KEY");field("id",id);if(sid_anchored&&read_sid(id,sid)){ls(" sid=");ls(sid);field("catalog_xp_candidate",esr_artifact_reward(sid));}else ls(" unresolved");ls("\n");}}else ls("ARTIFACT_ARCH_SET_INVALID\n");
}
__declspec(dllexport) int luaopen_esr_report(void*L){for(int i=0;i<3;i++){ls(i==0?"ESR_PHASE_BRIDGE":i==1?"ESR_PHASE_RANK":"ESR_PHASE_UI");field("samples",phase_count[i]);field("ticks_total",phase_total[i]);field("ticks_max",phase_max[i]);ls("\n");}ls("ESR_PERF");field("samples",esr_samples);field("ticks_total",esr_ticks);field("ticks_max",esr_max);field("frequency",live_freq);field("invalid",live_bad);field("ready",esr_ready);field("map_samples",ms_polls);field("map_invalid",ms_bad);field("child_fail",map_child_fail);field("quest_samples",quest_good);field("time_samples",time_good);field("callback_samples",callback_n);field("callback_ticks_total",callback_sum);field("callback_ticks_max",callback_max);field("callback_over_1ms",callback_slow);ls("\n");if(!paths((const W*)L"\\Stalker2\\Saved\\ExpSystemRanks_2.0_Beta_live.log"))return 0;H f=CreateFileW(path,0x40000000,1,0,2,0x80,0);if(f==(H)-1)return 0;U32 n=0;int ok=WriteFile(f,livelog,logpos,&n,0);CloseHandle(f);return ok&&n==logpos?1:0;}
