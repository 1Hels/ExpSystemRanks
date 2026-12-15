typedef struct {
 int active;
 U chunks,started,seen_chunks[1024];
 D cursor,limit,valid,candidates,identified,matches[3];
 Binding found[3],analytics;
} ManagerScan;
static ManagerScan manager_scan;
#define MANAGER_SCAN_ITEMS 4096u
#define MANAGER_SCAN_US 15000u
static int manager_scan_reject(const char *why){
 manager_scan.active=0;scan_incomplete=1;str("MANAGER_SCAN_INCOMPLETE ");str(why);str("\r\n");return 0;
}
static int scan(U base){
 U arr=base+profile->gobj+0x10;unsigned char hdr[32];
 if(!rd(arr,hdr,32))return manager_scan_reject("array read");
 U chunks=from(hdr);D max=u32(hdr+16),num=u32(hdr+20),mc=u32(hdr+24),nc=u32(hdr+28);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>mc||mc>1024||(U)nc*65536<num){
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
   D idx=0,sz=0,flags=0;U cls=0;
   if(!rd(o+0xc,&idx,4)||idx!=s->cursor+j||!rd(o+0x10,&cls,8)||!cls||!q(cls)||!rd(cls+0x58,&sz,4)||!rd(o+8,&flags,4))return manager_scan_reject("object metadata changed");
   s->valid++;
   if(flags&0x30||q(cls+0x110)==o)continue;
   int kind=-1;for(int k=0;k<3;k++)if(sz==manager_sizes[k])kind=k;
   if(sz==0x830)kind=3;
   if(kind<0)continue;
   char cn[256];U id=0;
   if(!rd(cls+0x18,&id,8)||!name(id,cn))return manager_scan_reject("candidate name unresolved");
   if(kind==3)s->candidates++;
   if(!eq(cn,kind==3?"AnalyticsManager":manager_names[kind]))continue;
   U item=chunk+24ULL*(off+j);D serial=0;
   if(!rd(item+0x10,&serial,4))return manager_scan_reject("candidate serial unavailable");
   Binding b={o,cls,item,serial,idx,sz};
   if(!valid_binding(b))return manager_scan_reject("candidate binding changed");
   if(kind==3){s->analytics=b;s->identified++;}else{s->found[kind]=b;s->matches[kind]++;}
  }
  s->cursor+=n;budget-=n;
  if(started&&perf_elapsed(started,perf_clock())>=MANAGER_SCAN_US)break;
 }
 if(!rd(arr,hdr,32)||from(hdr)!=chunks||u32(hdr+20)<s->limit)return manager_scan_reject("registry changed during slice");
 if(s->cursor<s->limit||u32(hdr+20)>s->limit)return 0;
 D last=(s->limit-1)/65536;
 for(D ci=0;ci<=last;ci++)if(!s->seen_chunks[ci]||q(chunks+8ULL*ci)!=s->seen_chunks[ci])return manager_scan_reject("registry chunk replaced before commit");
 if(!rd(arr,hdr,32)||from(hdr)!=chunks||u32(hdr+20)!=s->limit)return manager_scan_reject("registry changed before commit");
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
