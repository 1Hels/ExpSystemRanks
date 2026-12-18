/* Automatic metadata discovery shares a single bounded pass for UI, MCM
   and rank. No candidate bindings are published during a partial pass.
   F7 requests this same staged pass; no separate publication path. */
static Binding load_pc_hint;static D load_pc_offset;static int load_early_conflict;
#define META_CACHE_WAYS 4u
#define META_CACHE_SETS 16384u
#define META_CACHE (META_CACHE_SETS*META_CACHE_WAYS)
#define META_ITEMS 4096u
#define META_US 60000u
typedef struct {Binding binding;U name_id;D epoch;unsigned type;} MetaClass;
#define META_OWNER_WAYS 4u
#define META_OWNER_SETS 4096u
#define META_OWNER_CACHE (META_OWNER_SETS*META_OWNER_WAYS)
typedef struct {U owner,id;D epoch;unsigned flags;} MetaOwner;
static MetaOwner metadata_owners[META_OWNER_CACHE];
typedef struct {
 int active;
 U started,chunks,seen_chunks[1024];
 D cursor,limit,class_cursor,chunk_cursor;
 Binding functions[UF_COUNT],pc,pawn,engine,manager,hint,mcm[3],getrank,command,page;
 D function_count[UF_COUNT],pcs,poff,engines,managers_found,hints,hoff,mcm_count[3],rank_count,command_count,pages;
} MetadataScan;
static MetadataScan metadata_scan;
static MetaClass metadata_classes[META_CACHE];
static unsigned metadata_class_clock,metadata_owner_clock;
static D metadata_scan_epoch;
/* A world/menu transition changes the validated object-registry extent or,
   when Unreal recycles free slots, the sampled object/serial identities.
   Small stable-menu noise stays below these thresholds. */
#define META_EXTENT_DELTA 256u
#define META_SAMPLE_COUNT 64u
static U metadata_extent_chunks;static D metadata_extent_num;
static D metadata_sample_index[META_SAMPLE_COUNT];
static U metadata_sample_obj[META_SAMPLE_COUNT];
static D metadata_sample_serial[META_SAMPLE_COUNT];
static unsigned metadata_sample_count;
static void metadata_note_extent(U chunks,D num){
 metadata_extent_chunks=chunks;metadata_extent_num=num;metadata_sample_count=0;
 if(!chunks||!num)return;
 for(unsigned k=0;k<META_SAMPLE_COUNT;k++){
  D idx=(D)(((U)(num-1)*(k+1))/(META_SAMPLE_COUNT+1));if(idx>=num)continue;
  U ch=0,obj=0,item=0;D ser=0;
  if(!rd(chunks+8ULL*(idx/65536),&ch,8)||!ch)continue;
  item=ch+24ULL*(idx%65536);
  if(!rd(item,&obj,8)||!rd(item+0x10,&ser,4))continue;
  metadata_sample_index[metadata_sample_count]=idx;
  metadata_sample_obj[metadata_sample_count]=obj;
  metadata_sample_serial[metadata_sample_count]=ser;
  metadata_sample_count++;
 }
}
static int metadata_sample_changed(U chunks,D num){
 for(unsigned k=0;k<metadata_sample_count;k++){
  D idx=metadata_sample_index[k];if(idx>=num)return 1;
  U ch=0,obj=0,item=0;D ser=0;
  if(!rd(chunks+8ULL*(idx/65536),&ch,8)||!ch)return 1;
  item=ch+24ULL*(idx%65536);
  if(!rd(item,&obj,8)||!rd(item+0x10,&ser,4))return 1;
  if(obj!=metadata_sample_obj[k]||ser!=metadata_sample_serial[k])return 1;
 }
 return 0;
}
static int metadata_registry_changed(void){
 unsigned char hdr[32];
 if(!rd(image+profile->gobj+0x10,hdr,32))return 0;
 U chunks=from(hdr);D max=u32(hdr+16),num=u32(hdr+20),mc=u32(hdr+24),nc=u32(hdr+28);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>mc||mc>1024||(U)nc*65536<num)return 0;
 if(!metadata_extent_chunks)return 0;
 if(chunks!=metadata_extent_chunks)return 1;
 D delta=num>=metadata_extent_num?num-metadata_extent_num:metadata_extent_num-num;
 if(delta>=META_EXTENT_DELTA)return 1;
 return metadata_sample_changed(chunks,num);
}
static int metadata_reject(const char *why){
 metadata_scan.active=0;str("METADATA_PASS_REJECT ");str(why);str("\r\n");return -1;
}
static int metadata_class_type_depth(U cls,unsigned *out,int depth){
 if(!cls||depth>=32)return 0;
 D set=(D)(((cls>>4)^(cls>>19))&(META_CACHE_SETS-1));
 MetaClass *base=&metadata_classes[set*META_CACHE_WAYS],*c=0;
 for(unsigned w=0;w<META_CACHE_WAYS;w++)if(base[w].binding.obj==cls){c=&base[w];break;}
 U id=0;
 if(c){
  if(c->epoch==metadata_scan_epoch){*out=c->type;return 1;}
  if(!rd(cls+0x18,&id,8))return 0;
  if(c->name_id==id){c->epoch=metadata_scan_epoch;*out=c->type;return 1;}
 }else if(!rd(cls+0x18,&id,8))return 0;
 Binding b=capture_binding(cls);char s[256];unsigned t=0;
 if(!b.obj||!name(id,s))return 0;
 if(eq(s,"Function")||eq(s,"DelegateFunction"))t=1;
 else if(contains(s,"PDAStatisticsSlot")||contains(s,"Statistic")||contains(s,"StatSlot")||contains(s,"StatRow"))t=2;
 else if(contains(s,"PlayerController"))t=3;
 else if(eq(s,"UIManagerEx"))t=4;
 else if(eq(s,"BP_MCM_Manager_C"))t=6;
 else if(eq(s,"MWS_MCM_C"))t=7;
 else if(eq(s,"BP_ExpSystemRanksMCM_C"))t=8;
 else if(eq(s,"GameEngine")||eq(s,"Stalker2GameEngine"))t=5;
 else {
  U super=0;if(!rd(cls+0x40,&super,8))return 0;
  if(super&&super!=cls){unsigned st=0;if(!metadata_class_type_depth(super,&st,depth+1))return 0;if(st==3)t=3;}
 }
 if(!valid_binding(b))return 0;
 MetaClass *slot=c;
 if(!slot)for(unsigned w=0;w<META_CACHE_WAYS;w++)if(!base[w].binding.obj){slot=&base[w];break;}
 if(!slot)for(unsigned w=0;w<META_CACHE_WAYS;w++)if(base[w].epoch!=metadata_scan_epoch){slot=&base[w];break;}
 if(!slot)slot=&base[(metadata_class_clock++)&(META_CACHE_WAYS-1)];
 *slot=(MetaClass){b,id,metadata_scan_epoch,t};*out=t;return 1;
}
static int metadata_class_type(U cls,unsigned *out){return metadata_class_type_depth(cls,out,0);}
static unsigned metadata_owner_flags(const char*own){
 unsigned f=0;
 for(unsigned k=0;k<UF_COUNT;k++)if(eq(own,ui_owners[k])){f|=1u;break;}
 if(eq(own,"Obj")||eq(own,"KismetSystemLibrary"))f|=1u;
 if(eq(own,"W_StatisticPage_C")||eq(own,"W_PDABookView_C")||eq(own,"UserWidget")||
    contains(own,"LoadingScreen")||contains(own,"LoadScreen")||contains(own,"SaveLoad"))f|=2u;
 return f;
}
static int metadata_collect(MetadataScan *s,U o,D index){
 unsigned char ob[40];D flags=0,idx=0;U cls=0,cdo=0;
 if(!rd(o,ob,40))return 0;
 idx=u32(ob+0xc);flags=u32(ob+8);cls=from(ob+0x10);
 if(idx!=index||!cls)return 0;
 unsigned t=0;
 if(!metadata_class_type(cls,&t))return 0;
 if(t==1){
  char fn[256],own[256];U owner=from(ob+0x20);int wanted_fn=0;
  if(!owner)return 0;
  D set=(D)(((owner>>4)^(owner>>17))&(META_OWNER_SETS-1));
  MetaOwner *base=&metadata_owners[set*META_OWNER_WAYS],*oc=0;
  for(unsigned w=0;w<META_OWNER_WAYS;w++)if(base[w].owner==owner){oc=&base[w];break;}
  unsigned of;
  if(oc&&oc->epoch==metadata_scan_epoch)of=oc->flags;
  else{
   U oid=0;if(!rd(owner+0x18,&oid,8))return 0;
   if(oc&&oc->id==oid)of=oc->flags;
   else{
    if(!objname(owner,own))return 0;
    of=metadata_owner_flags(own);
    if(!oc)for(unsigned w=0;w<META_OWNER_WAYS;w++)if(!base[w].owner){oc=&base[w];break;}
    if(!oc)for(unsigned w=0;w<META_OWNER_WAYS;w++)if(base[w].epoch!=metadata_scan_epoch){oc=&base[w];break;}
    if(!oc)oc=&base[(metadata_owner_clock++)&(META_OWNER_WAYS-1)];
    *oc=(MetaOwner){owner,oid,metadata_scan_epoch,of};
   }
   if(oc)oc->epoch=metadata_scan_epoch;
  }
  if(!of)return 1;
  if(!objname(o,fn))return 0;
  if(of&2u)ui_lifecycle_candidate(o,fn);
  for(unsigned k=0;k<UF_COUNT;k++)if(eq(fn,ui_funcs[k]))wanted_fn=1;
  if(!wanted_fn&&!eq(fn,"GetRank")&&!eq(fn,"ExecuteConsoleCommand"))return 1;
  if(!objname(owner,own))return 0;
  Binding b=capture_binding(o);if(!b.obj)return 0;
  for(unsigned k=0;k<UF_COUNT;k++)if(eq(fn,ui_funcs[k])&&eq(own,ui_owners[k])){
   s->functions[k]=b;s->function_count[k]++;
  }
  if(eq(fn,"GetRank")&&eq(own,"Obj")){s->getrank=b;s->rank_count++;}
  if(eq(fn,"ExecuteConsoleCommand")&&eq(own,"KismetSystemLibrary")){s->command=b;s->command_count++;}
  return 1;
 }
 if(!t||(flags&0x30))return 1;
 if(!rd(cls+0x110,&cdo,8))return 0;
 if(cdo==o)return 1;
 if(t==2){
  char nm[256],cn[256];
  if(!objname(o,nm)||!objname(cls,cn))return 0;
  if(eq(nm,"StatisticPage")&&eq(cn,"W_StatisticPage_C")&&ui_page_owner_ok(o)){
   Binding b=capture_binding(o);if(!b.obj)return 0;s->page=b;s->pages++;
  }
  return 1;
 }
 Binding b=capture_binding(o);if(!b.obj)return 0;
 if(t==3){
  U prop=findprop(cls,"Pawn"),pawn=0;D sz=0,dim=0,off=0;
  if(!prop||!rd(prop+0x34,&sz,4)||!rd(prop+0x30,&dim,4)||!rd(prop+0x44,&off,4)||
     sz!=8||dim!=1||off>b.size||b.size-off<8||!rd(o+off,&pawn,8))return 0;
  s->hint=b;s->hoff=off;s->hints++;
  if(pawn){Binding pb=capture_binding(pawn);if(!ui_controller_valid(b,pb,off))return 0;s->pc=b;s->pawn=pb;s->poff=off;s->pcs++;}
 }else if(t==4){s->manager=b;s->managers_found++;}
 else if(t==5){s->engine=b;s->engines++;}
 else if(t>=6&&t<=8){s->mcm[t-6]=b;s->mcm_count[t-6]++;}
 return 1;
}
static int metadata_unique(Binding b,D n){return n!=1||valid_binding(b);}
static int metadata_same(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static unsigned metadata_commit_reason;
static int metadata_commit(MetadataScan *s,U now){
 (void)now;U cdo=0,owner=0;metadata_commit_reason=0;
 if(!metadata_unique(s->pc,s->pcs)||!metadata_unique(s->pawn,s->pcs)){metadata_commit_reason=1;return 0;}
 if(s->pcs==1&&!ui_controller_valid(s->pc,s->pawn,s->poff)){metadata_commit_reason=2;return 0;}
 if(!metadata_unique(s->hint,s->hints)||!metadata_unique(s->engine,s->engines)||
    !metadata_unique(s->manager,s->managers_found)){metadata_commit_reason=3;return 0;}
 if(!metadata_unique(s->getrank,s->rank_count)||
    !metadata_unique(s->command,s->command_count)||!metadata_unique(s->page,s->pages)){metadata_commit_reason=4;return 0;}
 for(unsigned i=0;i<UF_COUNT;i++)if(!metadata_unique(s->functions[i],s->function_count[i])){metadata_commit_reason=16+i;return 0;}
 for(unsigned i=0;i<3;i++)if(!metadata_unique(s->mcm[i],s->mcm_count[i])){metadata_commit_reason=0x100+i;return 0;}
 if(s->command_count==1&&(!rd(s->command.obj+0x20,&owner,8)||!owner||!rd(owner+0x110,&cdo,8))){metadata_commit_reason=0x200;return 0;}
 /* Single worker publication, never during an in-flight game callback. */
 rank_pc=s->pcs==1?s->pc:(Binding){0};rank_pawn=s->pcs==1?s->pawn:(Binding){0};rank_pawn_offset=s->pcs==1?s->poff:0;pc_matches=s->pcs;
 rank_fn=s->rank_count==1?s->getrank:(Binding){0};fn_matches=s->rank_count;
 command_fn=s->command_count==1?s->command:(Binding){0};command_matches=s->command_count;command_cdo=cdo;
 rank_engine=s->engines==1?s->engine:(Binding){0};engine_matches=s->engines;
 load_early_conflict=s->pcs>1;ui_early_pc=rank_pc;ui_early_pawn=rank_pawn;ui_early_pawn_offset=rank_pawn_offset;
 load_pc_hint=s->hints==1?s->hint:(Binding){0};load_pc_offset=s->hints==1?s->hoff:0;
 rebind_pc_count=s->hints==1&&!s->pcs?1:0;rebind_pc_hint=rebind_pc_count?s->hint:(Binding){0};rebind_pc_offset=rebind_pc_count?s->hoff:0;
 for(unsigned i=0;i<UF_COUNT;i++){uf[i]=s->function_count[i]==1?s->functions[i]:(Binding){0};uf_matches[i]=s->function_count[i];}
 Binding new_mcm=s->mcm_count[0]==1?s->mcm[0]:(Binding){0};
 if(mcm_matches!=s->mcm_count[0]||!metadata_same(mcm_manager,new_mcm)){
  mcm_reset_candidates();if(new_mcm.obj)metric("XP_MCM_DISCOVERED_AT_MS=",GetTickCount64());
 }
 mcm_manager=new_mcm;mcm_matches=s->mcm_count[0];
 mcm_sub_matches=s->mcm_count[1];mcm_subsystem=mcm_sub_matches==1?s->mcm[1]:(Binding){0};
 mcm_actor_matches=s->mcm_count[2];mcm_actor=mcm_actor_matches==1?s->mcm[2]:(Binding){0};
 ui_manager=s->managers_found==1?s->manager:(Binding){0};ui_manager_matches=s->managers_found;
 metric("UI_EARLY_CONTROLLERS=",s->pcs);metric("UI_EARLY_ENGINES=",s->engines);metric("UI_EARLY_PAGES=",s->pages);
 if(s->pages==1&&!ui_bound()){ui_bind_page(s->page.obj,s->limit);if(ui_pending_page.obj||ui_bound())metadata_page_requested=0;}
 else if(ui_bound()||s->pages==0)metadata_page_requested=0;
 ui_report_page();return 1;
}
static int metadata_scan_step(U now){
 U arr=image+profile->gobj+0x10;unsigned char hdr[32];
 if(!rd(arr,hdr,32))return metadata_reject("array read");
 U chunks=from(hdr);D max=u32(hdr+16),num=u32(hdr+20),mc=u32(hdr+24),nc=u32(hdr+28);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>mc||mc>1024||(U)nc*65536<num)return metadata_reject("array layout");
 MetadataScan *s=&metadata_scan;
 if(!s->active){
  *s=(MetadataScan){0};
  metadata_scan_epoch++;if(!metadata_scan_epoch)metadata_scan_epoch=1;
  s->active=1;s->started=now;s->chunks=chunks;s->limit=num;
  metadata_note_extent(chunks,num);
  metric("METADATA_PASS_BEGIN=",now);
 }
 if(!names_ok||s->chunks!=chunks||num<s->limit)return metadata_reject("registry change");
 if(now>s->started&&now-s->started>60000)s->started=now;
 if(num>s->limit){s->limit=num;s->class_cursor=0;s->chunk_cursor=0;}
 U started=perf_clock();D budget=META_ITEMS;
 while(s->cursor<s->limit&&budget){
  D ci=s->cursor/65536,off=s->cursor%65536,n=s->limit-s->cursor;U chunk=0;
  if(n>64)n=64;if(n>budget)n=budget;if(n>65536-off)n=65536-off;
  if(!rd(chunks+8ULL*ci,&chunk,8)||!chunk||(s->seen_chunks[ci]&&s->seen_chunks[ci]!=chunk)||
     !rd(chunk+24ULL*off,items,24ULL*n))return metadata_reject("chunk changed/read failed");
  s->seen_chunks[ci]=chunk;
  for(D j=0;j<n;j++){U o=from(items+24*j);if(o&&!metadata_collect(s,o,s->cursor+j))return metadata_reject("object metadata unavailable");}
  s->cursor+=n;budget-=n;
  if(started&&perf_elapsed(started,perf_clock())>=META_US)return 0;
 }
 if(s->cursor<s->limit)return 0;
 /* Validate cached class identities and all visited chunks before publication,
    with the same slice budget. The registry has no atomic global generation. */
 while(s->class_cursor<META_CACHE&&budget){
  MetaClass *c=&metadata_classes[s->class_cursor++];budget--;
  if(c->binding.obj){
   if(c->epoch!=metadata_scan_epoch){c->binding.obj=0;c->epoch=0;}
   else{U id=0;if(!rd(c->binding.obj+0x18,&id,8)||id!=c->name_id)return metadata_reject("class cache identity changed");}
  }
  if((s->class_cursor&63)==0&&started&&perf_elapsed(started,perf_clock())>=META_US)return 0;
 }
 if(s->class_cursor<META_CACHE)return 0;
 D last=(s->limit-1)/65536;
 while(s->chunk_cursor<=last&&budget){
  D ci=s->chunk_cursor++;U ch=0;budget--;
  if(!rd(chunks+8ULL*ci,&ch,8)||!ch||ch!=s->seen_chunks[ci])return metadata_reject("chunk changed before publish");
  if(started&&perf_elapsed(started,perf_clock())>=META_US)return 0;
 }
 if(s->chunk_cursor<=last)return 0;
 if(!rd(arr,hdr,32)||from(hdr)!=chunks||u32(hdr+20)<s->limit)return metadata_reject("registry changed before publish");
 D finalmax=u32(hdr+16),finalnum=u32(hdr+20),finalmc=u32(hdr+24),finalnc=u32(hdr+28);
 if(!finalnum||finalnum>finalmax||finalmax>16000000||!finalnc||finalnc>finalmc||finalmc>1024||(U)finalnc*65536<finalnum)return metadata_reject("registry layout changed before publish");
 if(u32(hdr+20)>s->limit)return 0;
 if(!metadata_commit(s,now)){metric("METADATA_COMMIT_REASON=",metadata_commit_reason);return metadata_reject("candidate identity changed before publish");}
 s->active=0;metadata_note_extent(chunks,finalnum);metric("METADATA_PASS_COMPLETE=",GetTickCount64());return 1;
}
