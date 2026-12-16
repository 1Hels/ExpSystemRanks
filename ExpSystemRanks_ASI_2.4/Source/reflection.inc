/* Read-only reflection probe. No ProcessEvent invocation or game memory writes. */
static unsigned short r16(U a){unsigned short x=0;rd(a,&x,2);return x;}
static int contains(const char*s,const char*p){for(;*s;s++)if(prefix(s,p))return 1;return 0;}
static int objname(U o,char*s){U n;return rd(o+0x18,&n,8)&&name(n,s);}
/* Registry identity observation also serves CDO/class readers, so unlike
   valid_binding it does not reject template flags or assume an instance size. */
static int object_valid(U o){
 if(!profile||!o)return 0;
 U cls=0,cls2=0,arr=image+profile->gobj+0x10,ch=0,ch2=0,observed=0;
 D idx=0,idx2=0,serial=0,serial2=0;unsigned char hdr[32],hdr2[32];
 if(!rd(o+0x10,&cls,8)||!cls||!rd(o+0xc,&idx,4)||!rd(arr,hdr,32)||!object_registry_header(hdr,idx))return 0;
 U chunks=from(hdr),loc=chunks+8ULL*(idx/65536);
 if(!rd(loc,&ch,8)||!ch)return 0;
 U item=ch+24ULL*(idx%65536);
 if(!rd(item,&observed,8)||observed!=o||!rd(item+0x10,&serial,4))return 0;
 return rd(arr,hdr2,32)&&object_registry_header(hdr2,idx)&&from(hdr2)==chunks&&
        rd(loc,&ch2,8)&&ch2==ch&&rd(item,&observed,8)&&observed==o&&
        rd(item+0x10,&serial2,4)&&serial2==serial&&
        rd(o+0xc,&idx2,4)&&idx2==idx&&rd(o+0x10,&cls2,8)&&cls2==cls;
}
static int derives(U cls,const char*target){for(int i=0;cls&&i<32;i++){char cn[256];if(!objname(cls,cn))return 0;if(eq(cn,target))return 1;U next=q(cls+0x40);if(next==cls)return 0;cls=next;}return 0;}
static void describe_obj(U o){char s[256];str(" obj=");hex(o);str(" name=");if(objname(o,s))str(s);else str("?");str(" class=");if(objname(q(o+0x10),s))str(s);else str("?");str("\r\n");}
static void prop_list(U owner,int all,U instance){U prop=q(owner+0x50);for(int i=0;prop&&i<512;i++){char pn[256];U id;if(!rd(prop+0x20,&id,8)||!name(id,pn))break;D off=d(prop+0x44),sz=d(prop+0x34),dim=d(prop+0x30);U flags=q(prop+0x38);if(all||contains(pn,"Rank")||eq(pn,"Pawn")||eq(pn,"Text")||eq(pn,"AdditionalText")||eq(pn,"Slot")||eq(pn,"Slots")||eq(pn,"WidgetTree")||eq(pn,"Content")||eq(pn,"Parent")){str(" PROPERTY ");str(pn);str(" offset=");hex(off);str(" size=");dec(sz);str(" dim=");dec(dim);str(" flags=");hex(flags);if(instance&&off<d(q(instance+0x10)+0x58)&&sz&&sz<=8&&dim==1){U val=0;if(rd(instance+off,&val,sz)){str(" raw=");hex(val);}}str("\r\n");}U next=q(prop+0x18);if(next==prop)break;prop=next;}}
/* A failed read is not proof that the derived class lacks a property.
   Preserve normal most-derived lookup; only descend on a fully observed
   end of the current list. Do not select an inherited field after a
   truncated, cyclic or unreadable derived list. */
static U findprop(U cls,const char*target){
 for(int j=0;cls&&j<32;j++){
  U prop=0;
  if(!rd(cls+0x50,&prop,8))return 0;
  for(int i=0;prop&&i<512;i++){
   char pn[256];U id=0,next=0;
   if(!rd(prop+0x20,&id,8)||!name(id,pn))return 0;
   if(eq(pn,target))return prop;
   if(!rd(prop+0x18,&next,8)||next==prop)return 0;
   prop=next;
  }
  if(prop)return 0;
  U next=0;
  if(!rd(cls+0x40,&next,8)||next==cls)return 0;
  cls=next;
 }
 return 0;
}
static __attribute__((unused)) void class_props(U cls,U instance){for(int j=0;cls&&j<32;j++){prop_list(cls,0,instance);U next=q(cls+0x40);if(next==cls)break;cls=next;}}
#include "dispatch.inc"
#include "ui.inc"
#include "mcm.inc"
static int ui_needs_job(void){return ui_owner_controller()&&!ui_attempted&&(ui_cleanup_needed()||(layout_restore_pending()&&!ui_mounted())||(ui_bound()&&(!ui_mounted()||ui_text_stale()||ui_values_dirty(ui_data_ready())||layout_due()||icon_due())));}
/* A prepared UI task skipped before execution must not be reported as run. */
static void ui_cancel_job(void){ui_job=0;}
static void ui_mark_stale_completion(void){if(ui_job){ui_result=8;ui_rebind_requested=1;}}
static int ui_prepare_job(void){ui_job=ui_needs_job();ui_capture_job_data();if(ui_job)ui_result=-1;return ui_job;}
static void ui_exception(void){ui_result=99;ui_attempted=30;str("UI_EXCEPTION_RETRY\r\n");}
static void ui_report(void){ui_publish_locale();if(ui_rebind_requested&&ui_remember_stale()){ui_rebind_requested=0;upage=(Binding){0};utree=(Binding){0};usample=(Binding){0};upanel=(Binding){0};uartifact=(Binding){0};umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};str("UI_REDISCOVERY_REQUIRED\r\n");}if(ui_job){metric("UI_RESULT=",(D)ui_result);metric("UI_STYLE_BRUSHES=",style_brushes);metric("UI_STYLE_COLORS=",style_colors);metric("UI_STYLE_FALLBACKS=",style_fallbacks);str(ui_result==0?"UI_NATIVE_OK\r\n":"UI_NATIVE_PENDING_OR_REJECT\r\n");}ui_job=0;}
/* Read-only lifecycle metadata. This identifies candidates, not executed events. */
static U ui_lifecycle_logged[64];static unsigned ui_lifecycle_count;
static U load_lifecycle_logged[64];static unsigned load_lifecycle_count;
static void ui_lifecycle_candidate(U o,const char*fn){
 if(load_lifecycle_count<64&&(contains(fn,"Load")||contains(fn,"Ready")||contains(fn,"Progress")||contains(fn,"AnyKey"))){char owner[256];if(objname(q(o+0x20),owner)&&(contains(owner,"LoadingScreen")||contains(owner,"LoadScreen")||contains(owner,"SaveLoad"))){int seen=0;for(unsigned i=0;i<load_lifecycle_count;i++)if(load_lifecycle_logged[i]==o)seen=1;if(!seen){load_lifecycle_logged[load_lifecycle_count++]=o;str("XP_LOAD_LIFECYCLE_METADATA ");str(owner);str("::");str(fn);str(" flags=");hex(d(o+0xb0));str(" parms=");dec(r16(o+0xb6));str("\r\n");}}}

 if(!contains(fn,"Construct")&&!contains(fn,"Initializ")&&!contains(fn,"Destruct")&&!contains(fn,"Show")&&!contains(fn,"Hide")&&!contains(fn,"Activat")&&!contains(fn,"Statistic")&&!contains(fn,"PDA")&&!contains(fn,"PDABook")&&!contains(fn,"ExecuteUbergraph"))return;
 char own[256];if(!objname(q(o+0x20),own)||(!eq(own,"W_StatisticPage_C")&&!eq(own,"W_PDABookView_C")&&!eq(own,"UserWidget")))return;
 for(unsigned i=0;i<ui_lifecycle_count;i++)if(ui_lifecycle_logged[i]==o)return;
 if(ui_lifecycle_count>=64)return;ui_lifecycle_logged[ui_lifecycle_count++]=o;
 str("UI_LIFECYCLE_METADATA ");str(own);str("::");str(fn);str(" flags=");hex(d(o+0xb0));str(" parms=");dec(r16(o+0xb6));str(" native=");hex(q(o+0xd8));str("\r\n");
}
static Binding ui_reported_page;
static void ui_report_page(void){
 if(ui_bound()&&(ui_reported_page.obj!=upage.obj||ui_reported_page.serial!=upage.serial)){
  ui_reported_page=upage;metric("UI_PAGE_BOUND_AT_MS=",GetTickCount64());metric("UI_PAGE_BOUND_DATA_READY=",ui_data_ready());
 }
}
/* Read-only hint; never installs a binding or calls game functions. */
static Binding rebind_pc_hint;static D rebind_pc_offset,rebind_pc_count;
static int rebind_pawn_ready(void){
 if(rebind_pc_count!=1||!valid_binding(rebind_pc_hint)||rebind_pc_offset>rebind_pc_hint.size||rebind_pc_hint.size-rebind_pc_offset<8)return 0;
 U pawn=q(rebind_pc_hint.obj+rebind_pc_offset);Binding b=capture_binding(pawn);
 if(!b.obj||!valid_binding(rebind_pc_hint)||q(rebind_pc_hint.obj+rebind_pc_offset)!=pawn)return 0;
 rebind_pc_count=0;return 1;
}
static Binding ui_manager;static D ui_manager_matches;static U ui_view_prop;static Binding ui_view_class;static int ui_view_diag;

/* Incremental worker discovery, independent of the 30s rank timer. The object
   headers are guarded by SEH; we validate a candidate in GUObjectArray before
   reading its WidgetTree. No full reflection dump on first PDA open. */
static Binding ui_pending_page,ui_pending_tree,ui_pending_sample,ui_pending_panel,ui_pending_artifact;
static D ui_anchor_cursor,ui_anchor_limit;static U ui_anchor_chunks,ui_anchor_started,ui_anchor_seen[1024];static int metadata_page_requested,ui_anchor_conflict;
static void ui_pending_reset(void){ui_pending_page=(Binding){0};ui_pending_tree=(Binding){0};ui_pending_sample=(Binding){0};ui_pending_panel=(Binding){0};ui_pending_artifact=(Binding){0};ui_anchor_cursor=ui_anchor_limit=0;ui_anchor_chunks=ui_anchor_started=0;ui_anchor_conflict=0;}
static void ui_anchor_accept(Binding *dst,Binding candidate){
 if(!valid_binding(candidate)){ui_anchor_conflict=1;return;}
 if(dst->obj&&!ui_same_binding(*dst,candidate)){ui_anchor_conflict=1;return;}
 *dst=candidate;
}
static void ui_anchor(U w){
 if(!object_valid(w)||q(w+0x20)!=ui_pending_tree.obj||(d(w+8)&0x30))return;
 char nm[256];if(!objname(w,nm)){ui_anchor_conflict=1;return;}
 if(eq(nm,"StatsMoneyEarned"))ui_anchor_accept(&ui_pending_sample,capture_binding(w));
 else if(eq(nm,"StatsArtifactsFound"))ui_anchor_accept(&ui_pending_artifact,capture_binding(w));
 else if(eq(nm,"VerticalBox_556")){if(!derives(q(w+0x10),"VerticalBox")){ui_anchor_conflict=1;return;}ui_anchor_accept(&ui_pending_panel,capture_binding(w));}
}
static int ui_commit_page(void){
 if(ui_anchor_conflict||!ui_bindings_valid(ui_pending_page,ui_pending_tree,ui_pending_sample,ui_pending_panel,ui_pending_artifact)||!ui_ptr(ui_pending_sample.obj,"Text")||!ui_ptr(ui_pending_sample.obj,"AdditionalText"))return 0;
 if(!ui_same_binding(upage,ui_pending_page)||!ui_same_binding(utree,ui_pending_tree)||!ui_same_binding(upanel,ui_pending_panel)){
  if(!ui_remember_stale())return 0;
  umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};ui_attempted=0;
 }
 upage=ui_pending_page;utree=ui_pending_tree;usample=ui_pending_sample;upanel=ui_pending_panel;uartifact=ui_pending_artifact;
 str("UI_AUTO_BOUND widget tree\r\n");ui_report_page();ui_pending_reset();return 1;
}
static int ui_bind_page(U o,D num){Binding pg=capture_binding(o);if(!pg.obj||q(pg.cls+0x110)==o||!ui_page_owner_ok(o))return 0;char nm[256];if(!objname(o,nm)||!eq(nm,"StatisticPage"))return 0;U tree=ui_ptr(o,"WidgetTree");Binding tr=capture_binding(tree);if(!tr.obj)return 0;if(!ui_same_binding(ui_pending_page,pg)||!ui_same_binding(ui_pending_tree,tr)||ui_anchor_conflict){ui_pending_reset();ui_pending_page=pg;ui_pending_tree=tr;ui_anchor_cursor=num;str("UI_AUTO_PAGE_FOUND\r\n");}if(ui_anchor_chunks)return 0;U nodes[256];int n=ui_walk(ui_ptr(tree,"RootWidget"),nodes,256);if(n<0)return 0;for(int i=0;i<n;i++)ui_anchor(nodes[i]);return ui_commit_page();}
/* 2.1 uses UIManagerEx.OpenViews to identify the open PDA. The proven
   StatisticPage outer chain is WidgetTree -> W_PDABookView_C instance. */
/* A stable header alone is not a stable list of open views. Unreadable
   non-null entries are unknown, not evidence that there is only one PDA. */
static int ui_read_active_views(Binding manager,U p,Binding *found,D *matches){
 *found=(Binding){0};*matches=0;
 D sz=0,dim=0,off=0,inner_size=0;U inner=0;
 if(!valid_binding(manager)||!p||!rd(p+0x34,&sz,4)||!rd(p+0x30,&dim,4)||
    !rd(p+0x44,&off,4)||!rd(p+0x78,&inner,8)||!inner||!rd(inner+0x34,&inner_size,4)||
    sz!=16||dim!=1||inner_size!=8||off>manager.size||manager.size-off<16)return 0;
 unsigned char h[16],h2[16];U at=manager.obj+off,views[64],verify[64];
 if(!rd(at,h,16))return 0;
 D n=u32(h+8),cap=u32(h+12);U data=from(h);
 if(n>64||cap<n||cap>256||(n&&(!data||!rd(data,views,n*8))))return 0;
 for(D i=0;i<n;i++){
  U o=views[i];if(!o)continue;
  Binding b=capture_binding(o);char cn[256];
  if(!b.obj||!objname(b.cls,cn)||!valid_binding(b))return 0;
  if(eq(cn,"W_PDABookView_C")){*found=b;(*matches)++;}
 }
 if(n&&(!rd(data,verify,n*8)||!samebytes((unsigned char*)views,(unsigned char*)verify,n*8)))return 0;
 return rd(at,h2,16)&&samebytes(h,h2,16)&&valid_binding(manager)&&(*matches!=1||valid_binding(*found));
}
static void ui_view_uncertain(void){ui_active_view_conflict=1;ui_active_view_closed=0;ui_active_view=(Binding){0};ui_pending_reset();}
static void ui_check_active_view(void){
 if(ui_manager_matches!=1||!valid_binding(ui_manager)){
  ui_active_view_closed=0;
  if(ui_manager_matches||ui_active_view.obj)ui_view_uncertain();
  return;
 }
 Binding cls=capture_binding(ui_manager.cls);
 if(!cls.obj){ui_view_uncertain();return;}
 if(!valid_binding(ui_view_class)||ui_view_class.obj!=cls.obj||ui_view_class.item!=cls.item||ui_view_class.serial!=cls.serial||!ui_view_prop){
  ui_view_class=cls;ui_view_prop=findprop(cls.obj,"OpenViews");ui_view_diag=0;
 }
 Binding found;D matches;
 if(!ui_read_active_views(ui_manager,ui_view_prop,&found,&matches)){
  if(!ui_view_diag){str("UI_OPENVIEWS_LAYOUT_OR_SNAPSHOT_PENDING\r\n");ui_view_diag=1;}
  ui_view_uncertain();return;
 }
 ui_view_diag=0;
 if(matches>1){ui_view_uncertain();return;}
 ui_active_view_conflict=0;
 if(!matches){ui_active_view_closed=1;if(ui_active_view.obj)str("UI_PDA_VIEW_CLOSED\r\n");ui_active_view=(Binding){0};return;}
 ui_active_view_closed=0;
 if(ui_active_view.obj==found.obj&&ui_active_view.item==found.item&&ui_active_view.serial==found.serial)return;
 ui_active_view=found;field("UI_PDA_ACTIVE_VIEW=",found.obj);metric("UI_PDA_VIEW_OPEN_AT_MS=",GetTickCount64());ui_pending_reset();
 U page=ui_ptr(found.obj,"StatisticPage");
 if(page&&ui_page_owner_ok(page)&&ui_bind_page(page,d(image+(profile->gobj+0x10)+0x14)))str("UI_PDA_ACTIVE_PAGE_BOUND\r\n");
}
/* A fallback pass is only admitted for one observed registry extent.
   Reset rather than mix candidate identities across changes or unreadable
   entries. The object registry has no atomic global generation. */
static int ui_anchor_reject(const char *why){
 str("UI_AUTO_ANCHOR_REJECT ");str(why);str("\r\n");ui_pending_reset();metadata_page_requested=1;return 0;
}
static int ui_anchor_header_valid(const unsigned char *h){
 D max=u32(h+16),num=u32(h+20),mc=u32(h+24),nc=u32(h+28);
 return from(h)&&num&&num<=max&&max<=16000000&&nc&&nc<=mc&&mc<=1024&&(U)nc*65536>=num;
}
static int ui_anchor_step(U now){
 U arr=image+profile->gobj+0x10;unsigned char hdr[32];
 if(!rd(arr,hdr,32))return ui_anchor_reject("array read");
 U chunks=from(hdr);D num=u32(hdr+20);
 if(!ui_anchor_header_valid(hdr))return ui_anchor_reject("array layout");
 if(!ui_anchor_chunks){
  ui_anchor_chunks=chunks;ui_anchor_limit=ui_anchor_cursor=num;ui_anchor_started=now;
  for(D i=0;i<1024;i++)ui_anchor_seen[i]=0;
  ui_pending_sample=ui_pending_panel=ui_pending_artifact=(Binding){0};ui_anchor_conflict=0;
 }
 if(chunks!=ui_anchor_chunks||num!=ui_anchor_limit||now-ui_anchor_started>60000||!names_ok)return ui_anchor_reject("registry extent or expiry");
 D budget=4096;U started=perf_clock();
 while(ui_anchor_cursor&&budget){
  D end=ui_anchor_cursor,ci=(end-1)/65536,off=(end-1)%65536+1,n=off<64?off:64;if(n>budget)n=budget;
  U ch=0;
  if(!rd(chunks+8ULL*ci,&ch,8)||!ch||(ui_anchor_seen[ci]&&ui_anchor_seen[ci]!=ch)||!rd(ch+24ULL*(off-n),items,24ULL*n))return ui_anchor_reject("chunk change/read");
  ui_anchor_seen[ci]=ch;
  for(D j=n;j>0;j--){
   U o=from(items+24*(j-1));if(!o)continue;
   U outer=0;D idx=0;
   if(!rd(o+0x20,&outer,8)||!rd(o+0xc,&idx,4)||idx!=end-n+j-1)return ui_anchor_reject("object metadata");
   if(outer==ui_pending_tree.obj){if(!object_valid(o))return ui_anchor_reject("candidate identity");ui_anchor(o);if(ui_anchor_conflict)return ui_anchor_reject("anchor conflict");}
  }
  ui_anchor_cursor-=n;budget-=n;
  if(started&&perf_elapsed(started,perf_clock())>=15000)return 0;
 }
 if(!rd(arr,hdr,32)||!ui_anchor_header_valid(hdr)||from(hdr)!=chunks||u32(hdr+20)!=ui_anchor_limit)return ui_anchor_reject("registry changed during slice");
 if(ui_anchor_cursor)return 0;
 for(D ci=0;ci<=(ui_anchor_limit-1)/65536;ci++){U ch=0;if(!ui_anchor_seen[ci]||!rd(chunks+8ULL*ci,&ch,8)||ch!=ui_anchor_seen[ci])return ui_anchor_reject("chunk replaced before commit");}
 if(!rd(arr,hdr,32)||!ui_anchor_header_valid(hdr)||from(hdr)!=chunks||u32(hdr+20)!=ui_anchor_limit)return ui_anchor_reject("registry changed before commit");
 if(ui_commit_page())return 1;
 return ui_anchor_reject("incomplete or rejected candidates");
}
static int ui_auto_discover(void){
 if(ui_bound()){metadata_page_requested=0;return 1;}if(ui_active_view_conflict||ui_active_view_closed)return 0;
 U arr=image+profile->gobj+0x10;D num=d(arr+0x14);
 if(ui_pending_page.obj&&(!ui_page_owner_ok(ui_pending_page.obj)||!valid_binding(ui_pending_page)||!valid_binding(ui_pending_tree)||ui_ptr(ui_pending_page.obj,"WidgetTree")!=ui_pending_tree.obj))ui_pending_reset();
 if(ui_pending_page.obj)return ui_anchor_step(GetTickCount64());
 if(valid_binding(upage)&&ui_bind_page(upage.obj,num))return 1;
 if(ui_pending_page.obj)return 0;
 if(valid_binding(ui_active_view)&&!ui_active_view_conflict){
  U page=ui_ptr(ui_active_view.obj,"StatisticPage");
  if(page&&ui_bind_page(page,num))return 1;
  if(ui_pending_page.obj)return 0;
 }
 metadata_page_requested=1;return 0;
}

#include "metadata_scan.inc"

/* Observe the live controller's Pawn property without waiting for PDA or XP.
   Prefer the unique proven rank controller; reject conflicting live candidates. */
static Binding load_pawn,load_controller;
static D load_pawn_offset;
/* Distinguish an absent/retired controller or stable null Pawn from
   incomplete observation of a competing hint. Never treat failure as absence. */
static int load_candidate(Binding pc,D off,Binding *pawn){
 *pawn=(Binding){0};
 if(!pc.obj)return 0;
 if(!valid_binding(pc))return layout_identity_retired(pc)?0:-1;
 if(off>pc.size||pc.size-off<8)return -1;
 U first=0,second=0;
 if(!rd(pc.obj+off,&first,8))return -1;
 Binding b=first?capture_binding(first):(Binding){0};
 if((first&&!b.obj)||!valid_binding(pc)||!rd(pc.obj+off,&second,8)||
    second!=first||!valid_binding(pc))return -1;
 if(!first)return 0;
 if(!ui_controller_valid(pc,b,off))return -1;
 *pawn=b;return 1;
}
static int dispatch_same_owner(Binding a,Binding b){return a.obj==b.obj&&a.item==b.item&&a.serial==b.serial;}
/* A conflict is sticky for this selection, not a reason to fall back to a
   third hint. Check current pawn backlinks, not the cached early pawn. */
static int load_select_context(Binding *pc,Binding *pawn,D *off){
 *pc=(Binding){0};*pawn=(Binding){0};*off=0;
 if(pc_matches>1||load_early_conflict)return 0;
 Binding candidates[3]={pc_matches==1?rank_pc:(Binding){0},load_pc_hint,ui_early_pc};
 D offsets[3]={rank_pawn_offset,load_pc_offset,ui_early_pawn_offset};
 for(unsigned i=0;i<3;i++){
  Binding current;
  int observed=load_candidate(candidates[i],offsets[i],&current);
  if(observed<0){*pc=(Binding){0};*pawn=(Binding){0};*off=0;return 0;}
  if(!observed)continue;
  if(pawn->obj&&(!dispatch_same_owner(*pc,candidates[i])||!dispatch_same_owner(*pawn,current)||*off!=offsets[i])){
   *pc=(Binding){0};*pawn=(Binding){0};*off=0;return 0;
  }
  *pc=candidates[i];*pawn=current;*off=offsets[i];
 }
 return pawn->obj&&ui_controller_valid(*pc,*pawn,*off);
}
/* Both the worker's XP commit and the game-thread admission must reject
   contradictory readable hints. This is not a local-player authority proof. */
static int load_player_ready(void){
 Binding pc,pawn;D off;
 return ui_controller_valid(load_controller,load_pawn,load_pawn_offset)&&load_select_context(&pc,&pawn,&off)&&
        dispatch_same_owner(pc,load_controller)&&dispatch_same_owner(pawn,load_pawn)&&off==load_pawn_offset;
}
static U load_ui_owner(void){return load_player_ready()?load_controller.obj:0;}
static int dispatch_context_ready(void){return load_player_ready();}
static int dispatch_rank_context_ready(void){return dispatch_context_ready()&&dispatch_same_owner(rank_pc,load_controller)&&dispatch_same_owner(rank_pawn,load_pawn);}
static void load_context_poll(void){
 Binding pc,pawn;D off;
 if(!load_select_context(&pc,&pawn,&off)){pc=(Binding){0};pawn=(Binding){0};off=0;}
 int old=load_pawn.obj!=0,changed=old&&(!dispatch_same_owner(pawn,load_pawn)||!dispatch_same_owner(pc,load_controller)||off!=load_pawn_offset);
 if(changed){
  /* A previous player's observed rank and verified settings provenance
     cannot accompany a newly committed context. Keep the configured rates. */
  last_actual_rank=-1;settings_status_publish(0);
  hold_xp("player context changed or unavailable");death_binding=(DeathBinding){0};metric("XP_LOAD_CONTEXT_LOST_AT_MS=",GetTickCount64());
 }
 if(pawn.obj&&(!old||changed)){metric("XP_LOAD_CONTEXT_READY_AT_MS=",GetTickCount64());if(xp_have&&!hold)hold_xp("player context acquired");}
 load_controller=pc;load_pawn=pawn;load_pawn_offset=off;
 if(pawn.obj&&(!ui_controller_valid(ui_early_pc,ui_early_pawn,ui_early_pawn_offset))){ui_early_pc=pc;ui_early_pawn=pawn;ui_early_pawn_offset=off;}
}

static Binding load_metadata_owner;
static void load_metadata_poll(void){
 Binding b=managers[0];if(!valid_binding(b))return;
 if(load_metadata_owner.obj==b.obj&&load_metadata_owner.serial==b.serial)return;
 load_metadata_owner=b;metric("XP_SAVE_MANAGER_READY_AT_MS=",GetTickCount64());
 /* Names and property metadata only; unknown fields never control XP. */
 unsigned logged=0;U cls=b.cls;
 for(unsigned depth=0;cls&&depth<32&&logged<64;depth++){
  U prop=q(cls+0x50);for(unsigned i=0;prop&&i<512&&logged<64;i++){
   char nm[256];U id;if(!rd(prop+0x20,&id,8)||!name(id,nm))break;
   if(contains(nm,"Load")||contains(nm,"Save")||contains(nm,"Ready")||contains(nm,"Progress")||contains(nm,"State")){
    str("XP_LOAD_PROPERTY ");str(nm);str(" offset=");hex(d(prop+0x44));str(" size=");dec(d(prop+0x34));str("\r\n");logged++;}
   U next=q(prop+0x18);if(next==prop)break;prop=next;
  }
  U f=q(cls+0x48);for(unsigned i=0;f&&i<512&&logged<64;i++){
   char nm[256];if(!object_valid(f)||!objname(f,nm))break;
   if(contains(nm,"Load")||contains(nm,"Save")||contains(nm,"Ready")||contains(nm,"Progress")){
    str("XP_LOAD_FUNCTION ");str(nm);str(" flags=");hex(d(f+0xb0));str(" parms=");dec(r16(f+0xb6));str("\r\n");logged++;}
   U next=q(f+0x28);if(next==f)break;f=next;
  }
  U next=q(cls+0x40);if(next==cls)break;cls=next;
 }
 metric("XP_LOAD_METADATA_COUNT=",logged);
}
/* Read-only native death sample on the worker, never on game Tick. The active
   candidate is bound to the exact live pawn address+GUObject serial. */
static void death_poll_worker(void){
 if(!rates[39]){if(death_state!=-1){esr_death_reset();death_binding=(DeathBinding){0};death_state=-1;str("DEATH_DISABLED\r\n");}return;}
 if(!load_player_ready()){death_accept(&death_binding,0,0,0);if(death_state!=0){death_state=0;str("DEATH_WAIT_PAWN\r\n");}return;}
 DeathSample s={0};int ok=0;static int reader_fault; if(!reader_fault){__try {ok=esr_death_read(path,&s);}__except(1){reader_fault=1;str("DEATH_READER_EXCEPTION_DISABLED\r\n");}}
 if(!ok||!load_player_ready()){death_accept(&death_binding,0,0,0);if(death_state!=1){death_state=1;str("DEATH_READER_PENDING ");if(!reader_fault)str(esr_death_error());str("\r\n");}return;}
 int changed=!death_binding.ready||!death_id_equal(&death_binding.sample,&s)||death_binding.sample.deaths!=s.deaths||death_binding.pawn!=load_pawn.obj||death_binding.serial!=load_pawn.serial;
 death_accept(&death_binding,&s,load_pawn.obj,load_pawn.serial);
 if(death_binding.ready&&(changed||death_state!=2)){death_state=2;metric("DEATH_SELECTED_SLOT=",s.active);metric("DEATH_COUNT=",s.deaths);str("DEATH_BINDING_READY\r\n");}
}

static U committed_pawn;static D committed_pawn_serial;
static int new_player_context(void){return committed_pawn&&load_player_ready()&&(load_pawn.obj!=committed_pawn||load_pawn.serial!=committed_pawn_serial);}
static int commit_player_context(void){if(!load_player_ready())return 0;committed_pawn=load_pawn.obj;committed_pawn_serial=load_pawn.serial;return 1;}
