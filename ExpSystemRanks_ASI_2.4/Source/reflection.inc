/* Read-only reflection probe. No ProcessEvent invocation or game memory writes. */
static unsigned short r16(U a){unsigned short x=0;rd(a,&x,2);return x;}
static int contains(const char*s,const char*p){for(;*s;s++)if(prefix(s,p))return 1;return 0;}
static int objname(U o,char*s){U n;return rd(o+0x18,&n,8)&&name(n,s);}
static int object_valid(U o){if(!o||!q(o+0x10))return 0;D idx=d(o+0xc),num=d(image+profile->gobj+0x24);if(idx>=num)return 0;U chunks=q(image+(profile->gobj+0x10)),chunk=q(chunks+8ULL*(idx/65536));return chunk&&q(chunk+24ULL*(idx%65536))==o;}
static int derives(U cls,const char*target){for(int i=0;cls&&i<32;i++){char cn[256];if(!objname(cls,cn))return 0;if(eq(cn,target))return 1;U next=q(cls+0x40);if(next==cls)return 0;cls=next;}return 0;}
static void describe_obj(U o){char s[256];str(" obj=");hex(o);str(" name=");if(objname(o,s))str(s);else str("?");str(" class=");if(objname(q(o+0x10),s))str(s);else str("?");str("\r\n");}
static void prop_list(U owner,int all,U instance){U prop=q(owner+0x50);for(int i=0;prop&&i<512;i++){char pn[256];U id;if(!rd(prop+0x20,&id,8)||!name(id,pn))break;D off=d(prop+0x44),sz=d(prop+0x34),dim=d(prop+0x30);U flags=q(prop+0x38);if(all||contains(pn,"Rank")||eq(pn,"Pawn")||eq(pn,"Text")||eq(pn,"AdditionalText")||eq(pn,"Slot")||eq(pn,"Slots")||eq(pn,"WidgetTree")||eq(pn,"Content")||eq(pn,"Parent")){str(" PROPERTY ");str(pn);str(" offset=");hex(off);str(" size=");dec(sz);str(" dim=");dec(dim);str(" flags=");hex(flags);if(instance&&off<d(q(instance+0x10)+0x58)&&sz&&sz<=8&&dim==1){U val=0;if(rd(instance+off,&val,sz)){str(" raw=");hex(val);}}str("\r\n");}U next=q(prop+0x18);if(next==prop)break;prop=next;}}
static U findprop(U cls,const char*target){for(int j=0;cls&&j<32;j++){U prop=q(cls+0x50);for(int i=0;prop&&i<512;i++){char pn[256];U id;if(!rd(prop+0x20,&id,8)||!name(id,pn))break;if(eq(pn,target))return prop;U next=q(prop+0x18);if(next==prop)break;prop=next;}U next=q(cls+0x40);if(next==cls)break;cls=next;}return 0;}
static void class_props(U cls,U instance){for(int j=0;cls&&j<32;j++){prop_list(cls,0,instance);U next=q(cls+0x40);if(next==cls)break;cls=next;}}
#include "dispatch.inc"
#include "ui.inc"
#include "mcm.inc"
static int ui_needs_job(void){return ui_bound()&&ui_owner_controller()&&!ui_attempted&&(!ui_mounted()||ui_text_stale()||ui_values_dirty(ui_data_ready())||layout_due()||icon_due());}
/* A prepared UI task skipped before execution must not be reported as run. */
static void ui_cancel_job(void){ui_job=0;}
static int ui_prepare_job(void){ui_job=ui_needs_job();ui_jobxp=lastxp;ui_job_ready=ui_data_ready();if(ui_job)ui_result=-1;return ui_job;}
static void ui_exception(void){ui_result=99;ui_attempted=30;str("UI_EXCEPTION_RETRY\r\n");}
static void ui_report(void){if(ui_rebind_requested){ui_rebind_requested=0;ui_stale_row=umounted;ui_stale_parent=upanel;upage=(Binding){0};utree=(Binding){0};usample=(Binding){0};upanel=(Binding){0};uartifact=(Binding){0};umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};str("UI_REDISCOVERY_REQUIRED\r\n");}if(ui_job){metric("UI_RESULT=",(D)ui_result);metric("UI_STYLE_BRUSHES=",style_brushes);metric("UI_STYLE_COLORS=",style_colors);metric("UI_STYLE_FALLBACKS=",style_fallbacks);str(ui_result==0?"UI_NATIVE_OK\r\n":"UI_NATIVE_PENDING_OR_REJECT\r\n");}ui_job=0;}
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
static const char* wanted[]={"SpawnObject","GetRank","SetRank","ExecuteConsoleCommand","Create","GetParent","SetText","AddChildToHorizontalBox","AddChildToVerticalBox","AddChildToScrollBox","SetSize","SetHorizontalAlignment","SetVerticalAlignment","SetPadding","RemoveChild","GetChildrenCount","GetChildAt","GetVisibility","SetVisibility","Conv_StringToText","GetFont","SetFont","SetColorAndOpacity","SetBrush","SetBrushColor","SetRenderOpacity","GetAllChildren","GetDesiredSize","SetHeightOverride","InvalidateLayoutAndVolatility","SetBrushFromTexture","ImportFileAsTexture2D","GetCurrentLanguage","Conv_TextToString","ForceLayoutPrepass"};
static int interesting_function(const char*n,const char*owner){for(unsigned j=0;j<sizeof(wanted)/sizeof(wanted[0]);j++)if(eq(n,wanted[j])){if(eq(n,"GetCurrentLanguage"))return eq(owner,"KismetInternationalizationLibrary");if(eq(n,"ImportFileAsTexture2D"))return eq(owner,"KismetRenderingLibrary");if(eq(n,"GetRank")||eq(n,"SetRank"))return 1;if(eq(n,"ExecuteConsoleCommand"))return eq(owner,"KismetSystemLibrary");if(eq(n,"SpawnObject"))return eq(owner,"GameplayStatics");if(eq(n,"Create"))return eq(owner,"WidgetBlueprintLibrary");return contains(owner,"Widget")||contains(owner,"Box")||contains(owner,"Slot")||contains(owner,"Text")||contains(owner,"Panel")||contains(owner,"Border")||contains(owner,"Image");}return 0;}
#define R_CACHE 32768u
static U rkeys[R_CACHE]; static unsigned char rtypes[R_CACHE];
static unsigned rtype(U cls){D h=(D)((cls>>4)^(cls>>19))&(R_CACHE-1);for(D i=0;i<R_CACHE;i++,h=(h+1)&(R_CACHE-1)){if(rkeys[h]==cls)return rtypes[h];if(!rkeys[h]){char s[256];unsigned t=0;if(!objname(cls,s))return 0;if(eq(s,"Function")||eq(s,"DelegateFunction"))t=1;else if(contains(s,"PDAStatisticsSlot")||contains(s,"Statistic")||contains(s,"StatSlot")||contains(s,"StatRow"))t=2;else if(contains(s,"PlayerController")||derives(cls,"PlayerController"))t=3;else if(eq(s,"UIManagerEx"))t=4;else if(eq(s,"BP_MCM_Manager_C"))t=6;else if(eq(s,"MWS_MCM_C"))t=7;else if(eq(s,"BP_ExpSystemRanksMCM_C"))t=8;else if(eq(s,"GameEngine")||eq(s,"Stalker2GameEngine"))t=5;rkeys[h]=cls;rtypes[h]=(unsigned char)t;return t;}}return 0;}
/* Inspect only children owned by the live statistics WidgetTree. No widget writes. */
static U ui_tree;
static D live_pages;
static int manual_reflection;
/* Read-only hint; never installs a binding or calls game functions. */
static Binding rebind_pc_hint;static D rebind_pc_offset,rebind_pc_count;
static int rebind_pawn_ready(void){
 if(rebind_pc_count!=1||!valid_binding(rebind_pc_hint)||rebind_pc_offset>rebind_pc_hint.size||rebind_pc_hint.size-rebind_pc_offset<8)return 0;
 U pawn=q(rebind_pc_hint.obj+rebind_pc_offset);Binding b=capture_binding(pawn);
 if(!b.obj||!valid_binding(rebind_pc_hint)||q(rebind_pc_hint.obj+rebind_pc_offset)!=pawn)return 0;
 rebind_pc_count=0;return 1;
}
static Binding ui_manager;static D ui_manager_matches;static U ui_view_prop,ui_view_prop_cls;static int ui_view_diag;
static void ui_dump(U chunks,D num,D nc){
 if(live_pages!=1||!ui_tree||!object_valid(ui_tree)){str("UI_TREE_NOT_READY\r\n");return;}
 field("UI_TREE=",ui_tree);D rows=0,children=0;
 for(D ci=0;ci<nc&&(U)ci*65536<num&&names_ok;ci++){U ch=q(chunks+8ULL*ci);if(!ch)continue;D count=num-ci*65536;if(count>65536)count=65536;
 for(D off=0;off<count&&names_ok;off+=512){D n=count-off;if(n>512)n=512;if(!rd(ch+24ULL*off,items,24ULL*n))continue;
 for(D j=0;j<n&&names_ok;j++){U o=from(items+24*j);if(!o||q(o+0x20)!=ui_tree||d(o+0xc)!=ci*65536+off+j||(d(o+8)&0x30))continue;U cls=q(o+0x10);if(!cls||q(cls+0x110)==o)continue;children++;if(children>256)continue;
 char on[256];if(objname(o,on)){if(eq(on,"StatsMoneyEarned"))usample=capture_binding(o);else if(eq(on,"StatsArtifactsFound"))uartifact=capture_binding(o);else if(eq(on,"VerticalBox_556")&&derives(cls,"VerticalBox"))upanel=capture_binding(o);}if(!manual_reflection&&!diagnostic_verbose)continue;str("UI_TREE_CHILD");describe_obj(o);U slot=findprop(cls,"Slot");if(slot&&d(slot+0x34)==8&&d(slot+0x44)+8<=d(cls+0x58)){U so=q(o+d(slot+0x44));if(object_valid(so)){U parent=findprop(q(so+0x10),"Parent");if(parent&&d(parent+0x34)==8&&d(parent+0x44)+8<=d(q(so+0x10)+0x58)){U pa=q(so+d(parent+0x44));if(object_valid(pa)){str(" UI_PARENT");describe_obj(pa);}}}}
 U a=findprop(cls,"Text"),b=findprop(cls,"AdditionalText");if(a&&b&&d(a+0x34)==8&&d(b+0x34)==8&&d(a+0x44)+8<=d(cls+0x58)&&d(b+0x44)+8<=d(cls+0x58)){U l=q(o+d(a+0x44)),r=q(o+d(b+0x44));if(object_valid(l)&&object_valid(r)){rows++;str("UI_NATIVE_ROW");describe_obj(o);str(" UI_LABEL");describe_obj(l);str(" UI_VALUE");describe_obj(r);}}
 }}}
 metric("ui_tree_children=",children);if(manual_reflection||diagnostic_verbose)metric("ui_native_rows=",rows);str("UI_TREE_END read only\r\n");
}
/* Single manual pass, bounded function/instance reports. */
static void reflection_probe(void){rebind_pc_hint=(Binding){0};rebind_pc_count=0;rebind_pc_offset=0;dispatch_reset_candidates();mcm_reset_candidates();ui_manager=(Binding){0};ui_manager_matches=0;ui_reset_functions();ui_tree=0;live_pages=0;const int verbose=manual_reflection||diagnostic_verbose;str(verbose?"REFLECTION_BEGIN manual\r\n":"REFLECTION_BEGIN automatic\r\n");metric("REFLECTION_AT_MS=",GetTickCount64());if(verbose){field("ProcessEvent_RVA=",profile->process);field("GameEngineTick_RVA=",profile->tick);unsigned char code[32];if(rd(image+profile->tick,code,32)){str("TICK_BYTES ");for(int i=0;i<32;i++){char b[3]={"0123456789ABCDEF"[code[i]>>4],"0123456789ABCDEF"[code[i]&15],0};str(b);}str("\r\n");}}for(D i=0;i<R_CACHE;i++){rkeys[i]=0;rtypes[i]=0;}
U arr=image+(profile->gobj+0x10),chunks=q(arr);D num=d(arr+0x14),max=d(arr+0x10),nc=d(arr+0x1c);if(!chunks||!num||num>max||max>16000000||!nc||nc>1024||(U)nc*65536<num){str("REFLECTION_REJECT array\r\n");return;}D funcs=0,pcs=0,widgets=0,engines=0,ui=0;int complete=1;for(D ci=0;ci<nc&&(U)ci*65536<num&&names_ok;ci++){U chunk=q(chunks+8ULL*ci);if(!chunk){complete=0;continue;}D count=num-ci*65536;if(count>65536)count=65536;for(D off=0;off<count&&names_ok;off+=512){D n=count-off;if(n>512)n=512;if(!rd(chunk+24ULL*off,items,24ULL*n)){complete=0;continue;}for(D j=0;j<n&&names_ok;j++){U o=from(items+24*j);if(!o||d(o+0xc)!=ci*65536+off+j)continue;U cls=q(o+0x10);if(!cls||!q(cls))continue;unsigned t=rtype(cls);if(!t)continue;if(t==1){char fn[256],own[256];if(!objname(o,fn))continue;ui_lifecycle_candidate(o,fn);int match=0;for(unsigned k=0;k<sizeof(wanted)/sizeof(wanted[0]);k++)if(eq(fn,wanted[k])){match=1;break;}if(!match||!objname(q(o+0x20),own)||!interesting_function(fn,own))continue;funcs++;ui_capture_fn(o,own,fn);if(eq(fn,"GetRank")&&eq(own,"Obj"))dispatch_function(o);if(eq(fn,"ExecuteConsoleCommand")&&eq(own,"KismetSystemLibrary"))dispatch_command(o);if(verbose){str("FUNCTION ");str(own);str("::");str(fn);str(" address=");hex(o);str(" flags=");hex(d(o+0xb0));str(" parms_size=");dec(r16(o+0xb6));str(" return_offset=");dec(r16(o+0xb8));str(" native=");hex(q(o+0xd8));str("\r\n");prop_list(o,1,0);}continue;}if((d(o+8)&0x30)||q(cls+0x110)==o)continue;if(t>=6&&t<=8){mcm_candidate(o,t);continue;}if(t==3){pcs++;if(verbose){str("PLAYER_CONTROLLER");describe_obj(o);}U p=findprop(cls,"Pawn");if(p&&d(p+0x34)==8&&d(p+0x30)==1&&d(p+0x44)+8<=d(cls+0x58)){U pawn=q(o+d(p+0x44));if(object_valid(pawn)){dispatch_controller(o,pawn,d(p+0x44));if(verbose){str("PLAYER_PAWN");describe_obj(pawn);class_props(q(pawn+0x10),pawn);}}else {Binding hint=capture_binding(o);if(hint.obj){rebind_pc_count++;rebind_pc_hint=hint;rebind_pc_offset=d(p+0x44);}str("PAWN_NOT_READY\r\n");}}else str("PAWN_PROPERTY_NOT_FOUND\r\n");}else if(t==2){widgets++;if(verbose){str("PDA_WIDGET");describe_obj(o);U outer=q(o+0x20);for(int depth=0;outer&&depth<8;depth++){str(" OUTER");describe_obj(outer);U next=q(outer+0x20);if(next==outer)break;outer=next;}class_props(cls,o);}{char nm[256],cn[256];if(objname(o,nm)&&objname(cls,cn)&&eq(nm,"StatisticPage")&&eq(cn,"W_StatisticPage_C")&&ui_page_owner_ok(o)){U tree=ui_ptr(o,"WidgetTree");if(object_valid(tree)){ui_tree=tree;live_pages++;if(upage.obj!=o||!valid_binding(upage)){if(valid_binding(umounted)&&valid_binding(upanel)){ui_stale_row=umounted;ui_stale_parent=upanel;}upage=capture_binding(o);utree=capture_binding(tree);usample=(Binding){0};upanel=(Binding){0};uartifact=(Binding){0};umounted=(Binding){0};ui_attempted=0;}}}}}else if(t==4){ui++;Binding b=capture_binding(o);if(b.obj){ui_manager=b;ui_manager_matches++;}if(verbose){str("UI_MANAGER");describe_obj(o);}}else if(t==5){engines++;dispatch_engine(o);if(verbose){str("GAME_ENGINE");describe_obj(o);field(" engine_vtable=",q(o));}}}}}
if(!complete||!names_ok||q(arr)!=chunks||d(arr+0x14)<num){
 dispatch_reset_candidates();mcm_reset_candidates();ui_manager=(Binding){0};ui_manager_matches=0;ui_reset_functions();rebind_pc_count=0;str("REFLECTION_INCOMPLETE; candidates discarded\r\n");return;
}
if(pcs!=1||pc_matches)rebind_pc_count=0;metric("reflection_functions=",funcs);metric("reflection_controllers=",pcs);metric("reflection_widgets=",widgets);metric("reflection_ui_managers=",ui);metric("reflection_engines=",engines);str("REFLECTION_END (read-only metadata)\r\n");if(live_pages!=1&&!ui_bound()){upage=(Binding){0};utree=(Binding){0};}if(manual_reflection)ui_dump(chunks,num,nc);ui_report_page();}

/* Incremental worker discovery, independent of the 30s rank timer. The object
   headers are guarded by SEH; we validate a candidate in GUObjectArray before
   reading its WidgetTree. No full reflection dump on first PDA open. */
#define UI_CLASS_CACHE 16384u
static D ui_class_ids[UI_CLASS_CACHE];static unsigned char ui_class_types[UI_CLASS_CACHE];
static D ui_scan_cursor,ui_scan_limit;static Binding ui_pending_page,ui_pending_tree,ui_pending_sample,ui_pending_panel,ui_pending_artifact;
static D ui_anchor_cursor;static int ui_scan_active;
static int ui_page_type(U cls){U id=0;__try {id=*(volatile U*)(cls+0x18);}__except(1){return 0;}D key=(D)id;if(!key)return 0;D h=(key*2654435761u)&(UI_CLASS_CACHE-1);for(D i=0;i<UI_CLASS_CACHE;i++,h=(h+1)&(UI_CLASS_CACHE-1)){if(ui_class_ids[h]==key)return ui_class_types[h]==2;if(!ui_class_ids[h]){char nm[256];if(!object_valid(cls)||!name(id,nm))return 0;ui_class_ids[h]=key;ui_class_types[h]=eq(nm,"W_StatisticPage_C")?2:1;return ui_class_types[h]==2;}}return 0;}
static U ui_candidate(U o,D idx){U cls=0;D flags=0,oi=0; if(!o||o<0x10000||o>=0x800000000000ULL)return 0;__try {flags=*(volatile D*)(o+8);oi=*(volatile D*)(o+0xc);cls=*(volatile U*)(o+0x10);}__except(1){return 0;}if(oi!=idx||(flags&0x30)||cls<0x10000||cls>=0x800000000000ULL||!ui_page_type(cls))return 0;return o;}
static void ui_pending_reset(void){ui_pending_page=(Binding){0};ui_pending_tree=(Binding){0};ui_pending_sample=(Binding){0};ui_pending_panel=(Binding){0};ui_pending_artifact=(Binding){0};ui_anchor_cursor=0;}
static void ui_anchor(U w){if(!object_valid(w)||q(w+0x20)!=ui_pending_tree.obj||(d(w+8)&0x30))return;char nm[256];if(!objname(w,nm))return;if(eq(nm,"StatsMoneyEarned"))ui_pending_sample=capture_binding(w);else if(eq(nm,"StatsArtifactsFound"))ui_pending_artifact=capture_binding(w);else if(eq(nm,"VerticalBox_556")&&derives(q(w+0x10),"VerticalBox"))ui_pending_panel=capture_binding(w);}
static int ui_commit_page(void){if(!valid_binding(ui_pending_page)||!valid_binding(ui_pending_tree)||!valid_binding(ui_pending_sample)||!valid_binding(ui_pending_artifact)||!valid_binding(ui_pending_panel)||!ui_ancestor(ui_pending_sample.obj,ui_pending_panel.obj)||!ui_ancestor(ui_pending_artifact.obj,ui_pending_panel.obj)||!ui_ptr(ui_pending_sample.obj,"Text")||!ui_ptr(ui_pending_sample.obj,"AdditionalText"))return 0;if(upage.obj!=ui_pending_page.obj||upage.serial!=ui_pending_page.serial||utree.obj!=ui_pending_tree.obj||utree.serial!=ui_pending_tree.serial){if(valid_binding(umounted)&&valid_binding(upanel)){ui_stale_row=umounted;ui_stale_parent=upanel;}umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};ui_attempted=0;}upage=ui_pending_page;utree=ui_pending_tree;usample=ui_pending_sample;upanel=ui_pending_panel;uartifact=ui_pending_artifact;if(!ui_bound())return 0;str("UI_AUTO_BOUND widget tree\r\n");ui_report_page();ui_pending_reset();return 1;}
static int ui_bind_page(U o,D num){Binding pg=capture_binding(o);if(!pg.obj||q(pg.cls+0x110)==o||!ui_page_owner_ok(o))return 0;char nm[256];if(!objname(o,nm)||!eq(nm,"StatisticPage"))return 0;U tree=ui_ptr(o,"WidgetTree");Binding tr=capture_binding(tree);if(!tr.obj)return 0;if(ui_pending_page.obj!=o||ui_pending_page.serial!=pg.serial||ui_pending_tree.obj!=tree||ui_pending_tree.serial!=tr.serial){ui_pending_reset();ui_pending_page=pg;ui_pending_tree=tr;ui_anchor_cursor=num;str("UI_AUTO_PAGE_FOUND\r\n");}U nodes[256];int n=ui_walk(ui_ptr(tree,"RootWidget"),nodes,256);for(int i=0;i<n;i++)ui_anchor(nodes[i]);return ui_commit_page();}
/* 2.1 uses UIManagerEx.OpenViews to identify the open PDA. The proven
   StatisticPage outer chain is WidgetTree -> W_PDABookView_C instance. */
static void ui_check_active_view(void){if(ui_manager_matches!=1||!valid_binding(ui_manager)){ui_active_view=(Binding){0};return;}U cls=ui_manager.cls;if(ui_view_prop_cls!=cls||!ui_view_prop){ui_view_prop_cls=cls;ui_view_prop=findprop(cls,"OpenViews");ui_view_diag=0;}U p=ui_view_prop;if(!p||d(p+0x34)!=16||d(p+0x30)!=1||d(p+0x44)+16>ui_manager.size||d(q(p+0x78)+0x34)!=8){if(!ui_view_diag){str("UI_OPENVIEWS_LAYOUT_PENDING\r\n");ui_view_diag=1;}ui_active_view=(Binding){0};return;}unsigned char h[16],h2[16];U at=ui_manager.obj+d(p+0x44),views[64];if(!rd(at,h,16))return;D n=u32(h+8),cap=u32(h+12);if(n>64||cap<n||cap>256||(n&&!rd(from(h),views,n*8))||!rd(at,h2,16)||!samebytes(h,h2,16))return;Binding found={0};D matches=0;for(D i=0;i<n;i++){U o=views[i];if(!object_valid(o))continue;char cn[256];if(!objname(q(o+0x10),cn))continue;if(eq(cn,"W_PDABookView_C")){Binding b=capture_binding(o);if(b.obj){found=b;matches++;}}}if(matches>1){ui_active_view=(Binding){0};return;}if(matches==0){if(ui_active_view.obj)str("UI_PDA_VIEW_CLOSED\r\n");ui_active_view=(Binding){0};return;}if(ui_active_view.obj==found.obj&&ui_active_view.serial==found.serial)return;ui_active_view=found;field("UI_PDA_ACTIVE_VIEW=",found.obj);metric("UI_PDA_VIEW_OPEN_AT_MS=",GetTickCount64());ui_pending_reset();ui_scan_cursor=0;ui_scan_active=0;/* Fast path: the Blueprint page is normally a bound property of the open view. */U page=ui_ptr(found.obj,"StatisticPage");if(page&&ui_page_owner_ok(page)&&ui_bind_page(page,d(image+(profile->gobj+0x10)+0x14)))str("UI_PDA_ACTIVE_PAGE_BOUND\r\n");}
static int ui_auto_discover(void){if(ui_bound())return 1;U arr=image+(profile->gobj+0x10),chunks=q(arr);D num=d(arr+0x14),max=d(arr+0x10),nc=d(arr+0x1c);if(!chunks||!num||num>max||max>16000000||!nc||nc>1024||(U)nc*65536<num)return 0;
 /* Match the proven F7 ownership scan, but amortize it over worker cycles. */
 if(ui_pending_page.obj&&(!ui_page_owner_ok(ui_pending_page.obj)||!valid_binding(ui_pending_page)||!valid_binding(ui_pending_tree)||ui_ptr(ui_pending_page.obj,"WidgetTree")!=ui_pending_tree.obj))ui_pending_reset();
 D budget=32768;
 if(ui_pending_page.obj){if(!ui_anchor_cursor||ui_anchor_cursor>num)ui_anchor_cursor=num;while(ui_anchor_cursor&&budget&&names_ok){D end=ui_anchor_cursor,ci=(end-1)/65536,off=(end-1)%65536+1,n=off<512?off:512;if(n>budget)n=budget;U ch=q(chunks+8ULL*ci);ui_anchor_cursor-=n;budget-=n;if(!ch||!rd(ch+24ULL*(off-n),items,24ULL*n))continue;for(D j=n;j>0;j--){U o=from(items+24*(j-1));U outer=0;if(!o)continue;__try{outer=*(volatile U*)(o+0x20);}__except(1){continue;}if(outer==ui_pending_tree.obj)ui_anchor(o);}if(ui_commit_page())return 1;}if(!ui_anchor_cursor){str("UI_AUTO_ANCHOR_RETRY\r\n");ui_pending_reset();}return 0;}
 if(valid_binding(upage)&&ui_bind_page(upage.obj,num))return 1;if(ui_pending_page.obj)return 0;
 /* Finish a pass even when the object array grows; the next pass starts at its new end. */
 if(!ui_scan_active||ui_scan_cursor>num){ui_scan_cursor=num;ui_scan_limit=num;ui_scan_active=1;}while(ui_scan_cursor&&budget&&names_ok){D end=ui_scan_cursor,ci=(end-1)/65536,off=(end-1)%65536+1,n=off<512?off:512;if(n>budget)n=budget;U ch=q(chunks+8ULL*ci);ui_scan_cursor-=n;budget-=n;if(!ch||!rd(ch+24ULL*(off-n),items,24ULL*n))continue;for(D j=n;j>0;j--){U o=ui_candidate(from(items+24*(j-1)),ci*65536+off-n+j-1);if(o&&ui_bind_page(o,num))return 1;if(ui_pending_page.obj)return 0;}}if(!ui_scan_cursor){ui_scan_active=0;if(manual_reflection)metric("UI_AUTO_PASS_OBJECTS=",ui_scan_limit);}return 0;}

/* Early UI-only discovery: no XP/analytics/MCM binding writes. It reuses the
   already verified engine dispatch target, but keeps its controller/pawn
   candidates separate from rank and death bookkeeping. Bounded by the
   validated object array; worker thread only, never on a game Tick. */
static U ui_bootstrap_next;static Binding load_pc_hint;static D load_pc_offset;static int load_early_conflict;
static void ui_bootstrap_probe(U now){
 if(now<ui_bootstrap_next)return;
 ui_bootstrap_next=now+5000;
 U arr=image+(profile->gobj+0x10),chunks=q(arr);D num=d(arr+0x14),max=d(arr+0x10),nc=d(arr+0x1c);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>1024||(U)nc*65536<num)return;
 metric("UI_EARLY_DISCOVERY_AT_MS=",now);
 Binding pc={0},pawn={0},engine={0},manager={0},hint={0},early_mcm[3]={{0}};D poff=0,pcs=0,engines=0,managers_found=0,hints=0,hoff=0,early_mcm_count[3]={0};U page=0;D pages=0;int early_complete=1;
 for(D i=0;i<R_CACHE;i++){rkeys[i]=0;rtypes[i]=0;}
 ui_reset_functions();
 for(D ci=0;ci<nc&&(U)ci*65536<num&&names_ok;ci++){
  U chunk=q(chunks+8ULL*ci);if(!chunk){early_complete=0;continue;}D count=num-ci*65536;if(count>65536)count=65536;
  for(D off=0;off<count&&names_ok;off+=512){
   D n=count-off;if(n>512)n=512;if(!rd(chunk+24ULL*off,items,24ULL*n)){early_complete=0;continue;}
   for(D j=0;j<n&&names_ok;j++){
    U o=from(items+24*j);if(!o||d(o+0xc)!=ci*65536+off+j)continue;
    U cls=q(o+0x10);if(!cls||!q(cls))continue;unsigned t=rtype(cls);
    if(t==1){char fn[256],own[256];if(!objname(o,fn))continue;ui_lifecycle_candidate(o,fn);
     int wanted_ui=0;for(int k=0;k<UF_COUNT;k++)if(eq(fn,ui_funcs[k])){wanted_ui=1;break;}
     if(wanted_ui&&objname(q(o+0x20),own))ui_capture_fn(o,own,fn);continue;}
    if(!t||(d(o+8)&0x30)||q(cls+0x110)==o)continue;
    if(t==3){U p=findprop(cls,"Pawn");if(p&&d(p+0x34)==8&&d(p+0x30)==1){D offp=d(p+0x44);Binding a=capture_binding(o);
      if(a.obj&&offp<=a.size&&a.size-offp>=8){hint=a;hoff=offp;hints++;Binding b=capture_binding(q(o+offp));if(ui_controller_valid(a,b,offp)){pc=a;pawn=b;poff=offp;pcs++;}}}}
    else if(t>=6&&t<=8){Binding b=capture_binding(o);if(b.obj){early_mcm[t-6]=b;early_mcm_count[t-6]++;}}
    else if(t==5){Binding b=capture_binding(o);if(b.obj){engine=b;engines++;}}
    else if(t==4){Binding b=capture_binding(o);if(b.obj){manager=b;managers_found++;}}
    else if(t==2){char nm[256],cn[256];if(objname(o,nm)&&objname(cls,cn)&&eq(nm,"StatisticPage")&&eq(cn,"W_StatisticPage_C")&&ui_page_owner_ok(o)){page=o;pages++;}}
   }
  }
 }
 if(!early_complete||!names_ok||q(arr)!=chunks||d(arr+0x14)<num){ui_reset_functions();str("UI_EARLY_DISCOVERY_INCOMPLETE; retry\r\n");return;}
  load_early_conflict=pcs>1;
  ui_early_pc=pcs==1?pc:(Binding){0};ui_early_pawn=pcs==1?pawn:(Binding){0};ui_early_pawn_offset=pcs==1?poff:0;load_pc_hint=hints==1?hint:(Binding){0};load_pc_offset=hints==1?hoff:0;
 /* AllSettings reads need one unique manager; migration still needs all actors. */
 if(early_complete&&names_ok&&early_mcm_count[0]==1&&valid_binding(early_mcm[0])){
  if(mcm_matches!=1||!valid_binding(mcm_manager)||mcm_manager.obj!=early_mcm[0].obj||mcm_manager.serial!=early_mcm[0].serial){
   mcm_reset_candidates();mcm_manager=early_mcm[0];mcm_matches=1;metric("XP_MCM_DISCOVERED_AT_MS=",now);
  }
  mcm_sub_matches=early_mcm_count[1];mcm_subsystem=mcm_sub_matches==1?early_mcm[1]:(Binding){0};
  mcm_actor_matches=early_mcm_count[2];mcm_actor=mcm_actor_matches==1?early_mcm[2]:(Binding){0};
 }else if(early_complete&&names_ok&&early_mcm_count[0]!=1){mcm_reset_candidates();}
 if(engine_matches!=1||!valid_binding(rank_engine)){rank_engine=engines==1?engine:(Binding){0};engine_matches=engines;}
 ui_manager=managers_found==1?manager:(Binding){0};ui_manager_matches=managers_found;
 metric("UI_EARLY_CONTROLLERS=",pcs);metric("UI_EARLY_ENGINES=",engines);metric("UI_EARLY_PAGES=",pages);
 if(pages==1&&!ui_bound())ui_bind_page(page,num);
 ui_report_page();
}

/* Observe the live controller's Pawn property without waiting for PDA or XP.
   Prefer the unique proven rank controller; reject conflicting live candidates. */
static Binding load_pawn,load_controller;
static D load_pawn_offset;
static Binding load_candidate(Binding pc,D off){
 if(!valid_binding(pc)||off>pc.size||pc.size-off<8)return (Binding){0};
 Binding b=capture_binding(q(pc.obj+off));return ui_controller_valid(pc,b,off)?b:(Binding){0};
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
  Binding current=load_candidate(candidates[i],offsets[i]);
  if(!current.obj)continue;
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
static int dispatch_context_ready(void){return load_player_ready();}
static int dispatch_rank_context_ready(void){return dispatch_context_ready()&&dispatch_same_owner(rank_pc,load_controller)&&dispatch_same_owner(rank_pawn,load_pawn);}
static void load_context_poll(void){
 Binding pc,pawn;D off;
 if(!load_select_context(&pc,&pawn,&off)){pc=(Binding){0};pawn=(Binding){0};off=0;}
 int old=load_pawn.obj!=0,changed=old&&(!dispatch_same_owner(pawn,load_pawn)||!dispatch_same_owner(pc,load_controller)||off!=load_pawn_offset);
 if(changed){hold_xp("player context changed or unavailable");death_binding=(DeathBinding){0};metric("XP_LOAD_CONTEXT_LOST_AT_MS=",GetTickCount64());}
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
static void commit_player_context(void){if(load_player_ready()){committed_pawn=load_pawn.obj;committed_pawn_serial=load_pawn.serial;}}
