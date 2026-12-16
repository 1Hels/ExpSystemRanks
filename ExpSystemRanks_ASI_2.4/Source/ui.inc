/* Native PDA preview. All mutations run only on the confirmed engine Tick.
   Function identities are captured anew by reflection, never hardcoded pointers. */
enum {UF_CREATE,UF_SPAWN,UF_TEXT,UF_ADDH,UF_ADDV,UF_SIZE,UF_HALIGN,UF_VALIGN,UF_HPAD,UF_VPAD,UF_VHALIGN,UF_REMOVE,UF_PARENT,UF_SET,UF_BRUSH,UF_IMAGE,UF_BORDER_STYLE,UF_IMAGE_STYLE,UF_VSIZE,UF_VVALIGN,UF_DESIRED,UF_HEIGHT,UF_INVALIDATE,UF_TEXTURE,UF_IMPORT,UF_LANGUAGE,UF_TEXT_STRING,UF_PREPASS,UF_CLEAR_HEIGHT,UF_COUNT};
static const char* ui_owners[UF_COUNT]={"WidgetBlueprintLibrary","GameplayStatics","KismetTextLibrary","HorizontalBox","VerticalBox","HorizontalBoxSlot","HorizontalBoxSlot","HorizontalBoxSlot","HorizontalBoxSlot","VerticalBoxSlot","VerticalBoxSlot","PanelWidget","Widget","TextBlock","Border","Image","Border","Image","VerticalBoxSlot","VerticalBoxSlot","Widget","SizeBox","Widget","Image","KismetRenderingLibrary","KismetInternationalizationLibrary","KismetTextLibrary","Widget","SizeBox"};
static const char* ui_funcs[UF_COUNT]={"Create","SpawnObject","Conv_StringToText","AddChildToHorizontalBox","AddChildToVerticalBox","SetSize","SetHorizontalAlignment","SetVerticalAlignment","SetPadding","SetPadding","SetHorizontalAlignment","RemoveChild","GetParent","SetText","SetBrushColor","SetColorAndOpacity","SetBrush","SetBrush","SetSize","SetVerticalAlignment","GetDesiredSize","SetHeightOverride","InvalidateLayoutAndVolatility","SetBrushFromTexture","ImportFileAsTexture2D","GetCurrentLanguage","Conv_TextToString","ForceLayoutPrepass","ClearHeightOverride"};
static const unsigned short ui_sizes[UF_COUNT]={32,24,32,16,16,8,1,1,16,16,1,9,8,16,16,16,208,208,8,1,16,4,0,9,32,16,32,0,0};
static const unsigned short ui_returns[UF_COUNT]={24,16,16,8,8,65535,65535,65535,65535,65535,65535,8,0,65535,65535,65535,65535,65535,65535,65535,0,65535,65535,65535,24,0,16,65535,65535};
static int ui_active_view_conflict,ui_active_view_closed;
static Binding uf[UF_COUNT],upage,utree,usample,upanel,uartifact,umounted,urank,uxp,utext[4],ui_active_view;
static D ui_job_thresholds[8],ui_job_generation,ui_locale_index,ui_locale_generation;
static D uf_matches[UF_COUNT];static U ui_lastxp,ui_jobxp;static int ui_job,ui_result,ui_attempted;static int ui_job_ready,ui_last_ready=-1;static D ui_lasttier,ui_lastgen,ui_lastlang;static int ui_rebind_requested;static Binding ui_stale_row,ui_stale_parent;static unsigned ui_create_fail;
static __attribute__((unused)) void ui_reset_functions(void){for(int i=0;i<UF_COUNT;i++){uf[i]=(Binding){0};uf_matches[i]=0;}}
static __attribute__((unused)) void ui_capture_fn(U o,const char*owner,const char*fn){for(int i=0;i<UF_COUNT;i++)if(eq(owner,ui_owners[i])&&eq(fn,ui_funcs[i])){Binding b=capture_binding(o);if(b.obj){uf[i]=b;uf_matches[i]++;}}}
static int ui_fn_ok(int i){
 if(i<0||i>=UF_COUNT||uf_matches[i]!=1||!valid_binding(uf[i]))return 0;
 unsigned short size=0,ret=0;U p=0;ParamSpan spans[8];unsigned count=0;
 if(!function_params(uf[i].obj,0x400,&size,&ret,&p))return 0;
 int sizeok=i==UF_DESIRED?(size==8||size==16):i==UF_HEIGHT?(size==4||size==8):size==ui_sizes[i];
 if(!sizeok||ret!=ui_returns[i]||!param_spans(p,size,ret,spans,&count))return 0;
 if(i==UF_DESIRED||i==UF_HEIGHT){if(count!=1||spans[0].off||spans[0].size!=size)return 0;}
 else if((i==UF_INVALIDATE||i==UF_PREPASS||i==UF_CLEAR_HEIGHT)?count!=0:count==0)return 0;
 return valid_binding(uf[i]);
}
static U ui_cdo(int i){U cls=q(uf[i].obj+0x20),o=q(cls+0x110);return object_valid(o)&&q(o+0x10)==cls?o:0;}
static int ui_call(int i,U o,void*p){if(!ui_fn_ok(i)||!object_valid(o)||!owner_matches(q(o+0x10),q(uf[i].obj+0x20)))return 0;return native_process_call(o,uf[i].obj,p);}
/* Reflected property lookup is the hot path of PDA tree traversal and owner
   validation. Resolve each (class,property) once per process, never caching
   failed reads; a miss performs the full fail-closed findprop traversal. */
#define UI_PROP_CACHE 1024u
typedef struct {U cls; U prop; char name[32];} UiPropCacheEntry;
static UiPropCacheEntry ui_prop_cache[UI_PROP_CACHE];
#define UI_PANEL_CACHE 256u
typedef struct {U cls; signed char panel;} UiPanelCacheEntry;
static UiPanelCacheEntry ui_panel_cache[UI_PANEL_CACHE];
static __attribute__((unused)) void ui_prop_cache_clear(void){
 for(unsigned i=0;i<UI_PROP_CACHE;i++){ui_prop_cache[i].cls=0;ui_prop_cache[i].prop=0;ui_prop_cache[i].name[0]=0;}
 for(unsigned i=0;i<UI_PANEL_CACHE;i++){ui_panel_cache[i].cls=0;ui_panel_cache[i].panel=0;}
}
static U ui_prop_cached(U cls,const char *target,int *hit){
 if(hit)*hit=0;
 if(!cls||!target)return 0;
 const char *scan=target;U h=1469598103934665603ULL;
 while(*scan){h^=(unsigned char)*scan;h*=1099511628211ULL;scan++;}
 unsigned len=(unsigned)(scan-target);
 if(len>=31)return findprop(cls,target);
 unsigned slot=(unsigned)((((cls>>4)^(cls>>13)) ^ (h>>7))&(UI_PROP_CACHE-1));
 UiPropCacheEntry *e=&ui_prop_cache[slot];
 if(e->cls==cls&&eq(e->name,target)){if(hit)*hit=1;return e->prop;}
 U p=findprop(cls,target);
 if(p){e->cls=cls;e->prop=p;for(unsigned i=0;i<=len;i++)e->name[i]=target[i];}
 return p;
}
static int ui_pointer_layout(U p,D size,D *off){
 D width=0,dim=0,o=0;
 if(!p||!rd(p+0x34,&width,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&o,4)||
    width!=8||dim!=1||o>size||size-o<8)return 0;
 *off=o;return 1;
}
/* A stable null is different from failed/contradictory observation. */
static int ui_pointer_observe(U o,const char*pn,U *out){
 *out=0;
 Binding owner=capture_binding(o);
 if(!owner.obj)return 0;
 int cached=0;U p=ui_prop_cached(owner.cls,pn,&cached),v=0,v2=0;D off=0,off2=0;
 if(!ui_pointer_layout(p,owner.size,&off)||!rd(o+off,&v,8))return 0;
 Binding child=v?capture_binding(v):(Binding){0};
 U p2=cached?p:findprop(owner.cls,pn);
 if((v&&!child.obj)||!valid_binding(owner)||p2!=p||
    !ui_pointer_layout(p,owner.size,&off2)||off2!=off||!rd(o+off,&v2,8)||v2!=v||
    !valid_binding(owner)||(v&&!valid_binding(child)))return 0;
 *out=v;return 1;
}
static U ui_ptr(U o,const char*pn){U v=0;return ui_pointer_observe(o,pn,&v)?v:0;}
static U ui_parent(U o){return ui_ptr(ui_ptr(o,"Slot"),"Parent");}
static int ui_ancestor(U o,U parent){for(int i=0;o&&i<16;i++,o=ui_parent(o))if(o==parent)return 1;return 0;}
/* Before the PDA is open, reject CDOs/templates and require the proven live
   StatisticPage -> WidgetTree -> W_PDABookView_C ownership chain. */
static int ui_page_owner_ok(U page){
 U tree=0,view=0,cls=0,tree_cls=0,cdo=0,check=0;D flags=0;char cn[256];
 if(!object_valid(page)||!rd(page+0x20,&tree,8)||!object_valid(tree)||
    !rd(tree+0x20,&view,8)||!object_valid(view)||!rd(view+0x10,&cls,8)||!cls||
    !rd(page+8,&flags,4)||(flags&0x30)||!rd(view+8,&flags,4)||(flags&0x30)||
    !rd(cls+0x110,&cdo,8)||cdo==view||!rd(tree+0x10,&tree_cls,8)||!tree_cls||
    !derives(tree_cls,"WidgetTree")||!objname(cls,cn)||!eq(cn,"W_PDABookView_C"))return 0;
 U actual=0;if(!ui_pointer_observe(view,"WidgetTree",&actual)||(actual&&actual!=tree))return 0;
 if(!object_valid(page)||!object_valid(tree)||!object_valid(view)||
    !rd(page+0x20,&check,8)||check!=tree||!rd(tree+0x20,&check,8)||check!=view||
    !rd(view+0x10,&check,8)||check!=cls||!rd(tree+0x10,&check,8)||check!=tree_cls||
    !rd(cls+0x110,&check,8)||check!=cdo||
    !rd(page+8,&flags,4)||(flags&0x30)||!rd(view+8,&flags,4)||(flags&0x30))return 0;
 return !ui_active_view_conflict&&(!valid_binding(ui_active_view)||view==ui_active_view.obj);
}
static Binding ui_early_pc,ui_early_pawn;static D ui_early_pawn_offset;
static int ui_controller_valid(Binding pc,Binding pawn,D off){
 return valid_binding(pc)&&valid_binding(pawn)&&off<=pc.size&&pc.size-off>=8&&q(pc.obj+off)==pawn.obj;
}
/* All PDA work must use the same selected controller as XP admission. */
static U load_ui_owner(void);
static U ui_owner_controller(void){return load_ui_owner();}
static int ui_creation_ready(void){
 for(int i=0;i<UF_COUNT;i++){if(i>=UF_BORDER_STYLE||i==UF_SET||i==UF_PARENT||i==UF_BRUSH||i==UF_IMAGE)continue;if(!ui_fn_ok(i))return 0;}
 return 1;
}
#include "ui_policy.h"
static int ui_data_ready(void){return esr_ui_ready(xp_have,hold)&&committed_generation==settings_generation;}
static int ui_values_dirty(int ready){
 return esr_ui_values_dirty(ui_last_ready,ready,ui_lastxp,lastxp,ui_lastgen,committed_generation,ui_lastlang,locale_generation);
}

static int ui_bindings_valid(Binding page,Binding tree,Binding sample,Binding panel,Binding artifact){
 return valid_binding(page)&&ui_page_owner_ok(page.obj)&&valid_binding(tree)&&ui_ptr(page.obj,"WidgetTree")==tree.obj&&valid_binding(sample)&&valid_binding(panel)&&valid_binding(artifact)&&q(sample.obj+0x20)==tree.obj&&q(panel.obj+0x20)==tree.obj&&q(artifact.obj+0x20)==tree.obj&&ui_ancestor(sample.obj,panel.obj)&&ui_ancestor(artifact.obj,panel.obj);
}

static void ui_capture_job_data(void){
 ui_jobxp=lastxp;ui_job_ready=ui_data_ready();ui_job_generation=committed_generation;
 for(unsigned i=0;i<8;i++)ui_job_thresholds[i]=thresholds[i];
}
static int ui_job_values_dirty(int ready){
 return esr_ui_values_dirty(ui_last_ready,ready,ui_lastxp,ui_jobxp,ui_lastgen,ui_job_generation,ui_lastlang,ui_locale_generation);
}
static void ui_publish_locale(void){
 locale_index=ui_locale_index;locale_generation=ui_locale_generation;
}

static int ui_bound(void){return ui_bindings_valid(upage,utree,usample,upanel,uartifact);}
static int ui_mounted(void){return valid_binding(umounted)&&valid_binding(upanel)&&ui_parent(umounted.obj)==upanel.obj&&valid_binding(urank)&&valid_binding(uxp)&&ui_parent(urank.obj)==umounted.obj&&ui_parent(uxp.obj)==umounted.obj;}
static int ui_text_stale(void){if(!ui_mounted())return 0;for(int i=0;i<4;i++)if(!valid_binding(utext[i]))return 1;return 0;}
static U ui_add(int i,U parent,U child){U p[2]={child,0};if(!ui_call(i,parent,p)||!object_valid(p[1]))return 0;return p[1];}
static U ui_create(U pc,U cls){
 U p[4]={pc,cls,pc,0};ui_create_fail=0;
 if(!ui_fn_ok(UF_CREATE)||!valid_binding(uf[UF_CREATE])){ui_create_fail=1;return 0;}
 U f=uf[UF_CREATE].obj,cdo=ui_cdo(UF_CREATE);
 if(!cdo){ui_create_fail=2;return 0;}
 if(!owner_matches(q(cdo+0x10),q(f+0x20))){ui_create_fail=3;return 0;}
 if(!native_process_call(cdo,f,p)){ui_create_fail=4;return 0;}
 if(!object_valid(p[3])){ui_create_fail=5;return 0;}
 if(q(p[3]+0x10)!=cls){ui_create_fail=6;return 0;}
 return p[3];
}
/* W_Text_C wraps a native text widget. Find SetText by inheritance on the actual
   instance; Blueprint UFunctions are accepted only with the verified 16-byte ABI. */
static U ui_find_method(U cls,const char*fn){
 for(int j=0;cls&&j<32;j++){
  U f=0;
  if(!rd(cls+0x48,&f,8))return 0;
  for(int i=0;f&&i<512;i++){
   char n[256];U next=0;
   if(!object_valid(f)||!objname(f,n))return 0;
   if(eq(n,fn)){
    unsigned short params=0,ret=0;U entry=0;
    /* A named override with an unverified layout is not absence. */
    if(!rd(f+0xb6,&params,2)||!rd(f+0xb8,&ret,2)||!rd(f+0xd8,&entry,8)||
       params!=16||ret!=65535||!code_page(entry))return 0;
    return f;
   }
   if(!rd(f+0x28,&next,8)||next==f)return 0;
   f=next;
  }
  if(f)return 0;
  U next=0;
  if(!rd(cls+0x40,&next,8)||next==cls)return 0;
  cls=next;
 }
 return 0;
}
/* FText lifetime: exact property ABI and engine-owned init/destroy.
   Only successful synchronous calls may recycle a temporary. */
#include "text_storage.inc"
static int engine_locale=-1;
/* One retained temporary for ambiguous ownership. Do not retry an uncertain
   destructor or overwrite the value, even if discovery finds a new binding. */
static FString language_ret;
static int language_quarantined;
typedef struct {U prop,vt,fieldclass,init,destroy;} LanguageLife;
static int language_life(U f,LanguageLife *l){
 U p=findprop(f,"ReturnValue"),vt=0,fc=0,init=0,destroy=0,flags=0;D size=0,dim=0,off=0;
 if(!p||!rd(p,&vt,8)||!vt||!rd(p+8,&fc,8)||!fc||
    !rd(p+0x34,&size,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||!rd(p+0x38,&flags,8)||
    size!=16||dim!=1||off||!(flags&0x400)||!(flags&0x80)||
    !rd(vt+0x160,&init,8)||!rd(vt+0x148,&destroy,8)||
    !executable(init)||!code_page(init)||!executable(destroy)||!code_page(destroy))return 0;
 *l=(LanguageLife){p,vt,fc,init,destroy};return 1;
}
static int language_life_same(Binding f,LanguageLife l){
 LanguageLife now;
 return valid_binding(f)&&ui_fn_ok(UF_LANGUAGE)&&language_life(f.obj,&now)&&
        l.prop==now.prop&&l.vt==now.vt&&l.fieldclass==now.fieldclass&&l.init==now.init&&l.destroy==now.destroy&&valid_binding(f);
}
static void ui_engine_language(void){
 if(language_quarantined||!ui_fn_ok(UF_LANGUAGE))return;
 Binding f=uf[UF_LANGUAGE];LanguageLife l;U cdo=ui_cdo(UF_LANGUAGE);
 if(!cdo||!language_life(f.obj,&l)||!language_life_same(f,l))return;
 char lang[64]={0};int valid=0;
 language_quarantined=1; /* outer exception handler retains this slot */
 ((void(*)(U,U))l.init)(l.prop,(U)&language_ret);
 if(!language_life_same(f,l)){str("LANGUAGE_TEMP_QUARANTINED\r\n");return;}
 int called=ui_call(UF_LANGUAGE,cdo,&language_ret);
 FString ret=language_ret;
 if(ret.num<0||ret.cap<0||ret.num>ret.cap||ret.cap>=4096||
    (!ret.data&&(ret.num||ret.cap))||(ret.data&&!ret.cap)){
  str("LANGUAGE_TEMP_QUARANTINED\r\n");return;
 }
 if(ret.data){
  /* A readable header is not a readable allocation. Check the claimed
     range even if the returned language will not be used. This is a
     necessary condition for release, not proof of allocator ownership. */
  W buf[64];unsigned n=ret.num?(unsigned)ret.num:1;
  for(unsigned i=0;i<n;i+=64){
   unsigned chunk=n-i;if(chunk>64)chunk=64;
   if(!rd((U)ret.data+2ULL*i,buf,2ULL*chunk)){
    str("LANGUAGE_TEMP_QUARANTINED\r\n");return;
   }
   if(called&&ret.num>1&&ret.num<=64&&buf[ret.num-1]==0){
    valid=1;for(int j=0;j<ret.num;j++){if(buf[j]>127||(j<ret.num-1&&!buf[j])){valid=0;break;}lang[j]=(char)buf[j];}
   }
  }
 }
 if(!language_life_same(f,l)||language_ret.data!=ret.data||language_ret.num!=ret.num||language_ret.cap!=ret.cap){str("LANGUAGE_TEMP_QUARANTINED\r\n");return;}
 ((void(*)(U,U))l.destroy)(l.prop,(U)&language_ret);
 language_ret=(FString){0};language_quarantined=0;
 if(valid){D next=(D)locale_match(lang);if((int)next!=engine_locale||!ui_locale_generation){engine_locale=(int)next;ui_locale_index=next;ui_locale_generation++;str("LANGUAGE ");str(locales[next].code);str("\r\n");}}
}
static void ui_num(W*b,int*at,U n){W tmp[24];int i=0;do{tmp[i++]=(W)('0'+n%10);n/=10;}while(n);while(i)b[(*at)++]=tmp[--i];}
#include "text_lifecycle.inc"
static int ui_set(int index,U o,const W*s){
 U f=ui_find_method(q(o+0x10),"SetText");
 if(!f){metric("UI_TEXT_METHOD_FAIL_FIELD=",index);return 0;}
 TextLifecycle l={0};
 if(!text_lifecycle_prepare(o,f,&l)){static int logged;if(!logged){logged=1;str("UI_TEXT_LIFECYCLE_ABI_REJECT\r\n");}return 0;}
 int n=0;while(n<256&&s[n])n++;if(n==256)return 0;
 UIText*p=ui_text_reserve();if(!p){static int logged;if(!logged){logged=1;str("UI_TEXT_QUARANTINE_FULL\r\n");}return 0;}
 volatile int stage=1;int ok=0;
 __try {
  ((void(*)(U,U))l.init)(l.prop,(U)p->text);
  stage=2;int converted=0;
  /* Initialization may have exhausted the lease or changed a binding.
     Do not begin conversion on the old snapshot. Still release the
     initialized temporary if its original lifetime remains verified. */
  if(text_lifecycle_setter_ready(&l)){
   p->s=(FString){(W*)s,n+1,n+1};
   converted=ui_call(UF_TEXT,l.cdo,p);
   p->s=(FString){0};
  }
  if(converted&&p->text[0]){
   stage=3;U before[2]={p->text[0],p->text[1]};
   if(text_lifecycle_setter_ready(&l))ok=native_process_call(o,l.setter,p->text);
   if(p->text[0]!=before[0]||p->text[1]!=before[1]){str("UI_TEXT_INPUT_CHANGED; slot quarantined\r\n");return 0;}
  }
  stage=4;
  if(!text_lifecycle_release_ok(&l,p)){str("UI_TEXT_RELEASE_REJECT; slot quarantined\r\n");return 0;}
  ((void(*)(U,U))l.destroy)(l.prop,(U)p->text);
 } __except(1){
  p->s=(FString){0};metric("UI_TEXT_EXCEPTION_FIELD=",index);metric("UI_TEXT_EXCEPTION_STAGE=",stage);
  str("UI_TEXT_SLOT_QUARANTINED\r\n");return 0;
 }
 ui_text_recycle(p);
 return ok;
}
static int ui_bind_texts(U a,U b,int*changed){U c[4]={ui_ptr(a,"Text"),ui_ptr(a,"AdditionalText"),ui_ptr(b,"Text"),ui_ptr(b,"AdditionalText")};Binding next[4];*changed=0;for(int i=0;i<4;i++){next[i]=capture_binding(c[i]);if(!next[i].obj||!ui_find_method(next[i].cls,"SetText")){metric("UI_TEXT_REBIND_PENDING_FIELD=",i);return 0;}if(!valid_binding(utext[i])||utext[i].obj!=next[i].obj||utext[i].serial!=next[i].serial)*changed=1;}for(int i=0;i<4;i++)utext[i]=next[i];return 1;}
static int ui_update(U xp,int fresh){
 int ready=ui_job_ready;D tier=0;W buf[64];int n=0;
 if(ready){tier=1;while(tier<8&&xp>=ui_job_thresholds[tier])tier++;ui_num(buf,&n,xp);buf[n++]=' ';buf[n++]='/';buf[n++]=' ';if(tier<8)ui_num(buf,&n,ui_job_thresholds[tier]);else{buf[n++]='M';buf[n++]='A';buf[n++]='X';}}
 else buf[n++]=0x2014;
 buf[n]=0;fresh=fresh||ui_last_ready!=ready;
 for(int i=0;i<4;i++)if(!valid_binding(utext[i])){metric("UI_TEXT_BINDING_FAIL_FIELD=",i);return 0;}
 if((fresh||ui_lastlang!=ui_locale_generation)&&(!ui_set(0,utext[0].obj,locales[ui_locale_index].rank)||!ui_set(2,utext[2].obj,locales[ui_locale_index].xp)))return 0;
 static const W pending[]={0x2014,0};
 if((fresh||ui_lasttier!=tier||ui_lastlang!=ui_locale_generation)&&!ui_set(1,utext[1].obj,ready?locales[ui_locale_index].tier[tier-1]:pending))return 0;
 if((fresh||(ready&&(ui_lastxp!=xp||ui_lastgen!=ui_job_generation)))&&!ui_set(3,utext[3].obj,buf))return 0;
 if(ui_last_ready!=ready){str(ready?"UI_DATA_READY\r\n":"UI_DATA_PENDING\r\n");metric("UI_DATA_AT_MS=",GetTickCount64());}
 ui_last_ready=ready;ui_lastlang=ui_locale_generation;ui_lasttier=tier;ui_lastxp=xp;ui_lastgen=ui_job_generation;return 1;
}
/* Walk the native WidgetTree without scanning GUObjectArray for each card. */
/* Negative means incomplete, not an empty leaf. Do not select or paint
   from a partially traversed tree. */
static int ui_panel_class(U cls){
 if(!cls)return 0;
 unsigned slot=(unsigned)(((cls>>4)^(cls>>13))&(UI_PANEL_CACHE-1));
 UiPanelCacheEntry *e=&ui_panel_cache[slot];
 if(e->cls==cls&&e->panel>=0)return e->panel;
 U cur=cls;
 for(unsigned i=0;cur&&i<32;i++){
  char nm[256];U next=0;
  if(!objname(cur,nm)||!rd(cur+0x40,&next,8)||next==cur)return -1;
  if(eq(nm,"PanelWidget")){e->cls=cls;e->panel=1;return 1;}
  cur=next;
 }
 int result=cur?-1:0;
 if(result>=0){e->cls=cls;e->panel=(signed char)result;}
 return result;
}
static int ui_children(U o,U*out,int cap){
 Binding owner=capture_binding(o);if(!valid_binding(owner)||cap<0||cap>64)return -1;
 int panel=ui_panel_class(owner.cls);if(panel<0)return -1;
 if(!panel)return 0;
 U p=ui_prop_cached(owner.cls,"Slots",0);D sz=0,dim=0,off=0;
 if(!p||!rd(p+0x34,&sz,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||sz!=16||dim!=1||off>owner.size||owner.size-off<16)return -1;
 unsigned char a[16],b[16];U slots[64],verify[64];
 if(!rd(o+off,a,16))return -1;
 D n=u32(a+8),capacity=u32(a+12);U data=from(a);
 if(n>64||n>(D)cap||n>capacity||capacity>4096||(n&&(!data||!rd(data,slots,n*8))))return -1;
 for(D i=0;i<n;i++){
  Binding slot=capture_binding(slots[i]);if(!valid_binding(slot))return -1;
  U child=ui_ptr(slot.obj,"Content");Binding cb=capture_binding(child);
  if(!valid_binding(cb)||ui_parent(child)!=o||!valid_binding(slot))return -1;
  out[i]=child;
 }
 if(n&&(!rd(data,verify,n*8)||!samebytes((unsigned char*)slots,(unsigned char*)verify,n*8)))return -1;
 if(!rd(o+off,b,16)||!samebytes(a,b,16)||!valid_binding(owner))return -1;
 return (int)n;
}
static int ui_walk(U root,U*out,int cap){
 if(!root||cap<1||!object_valid(root))return -1;
 int n=1;out[0]=root;
 for(int i=0;i<n;i++){
  U kids[64];int k=ui_children(out[i],kids,64);if(k<0)return -1;
  for(int j=0;j<k;j++){
   for(int z=0;z<n;z++)if(out[z]==kids[j])return -1;
   if(n==cap)return -1;
   out[n++]=kids[j];
  }
 }
 return n;
}
static D style_brushes,style_colors,style_fallbacks;
static Binding pending_mount,pending_parent;
/* Keep the exact row/parent identities until removal is verified.
   A failed property read is not proof of detachment. Never remove a row
   from a different parent or overwrite a still-live stale row. */
static int ui_tracked_parent(Binding row,U*out){
 if(!valid_binding(row))return 0;
 U p=findprop(row.cls,"Slot"),slot=0,again=0,parent=0;D off=0,off2=0;
 if(!ui_pointer_layout(p,row.size,&off)||!rd(row.obj+off,&slot,8)||!valid_binding(row))return 0;
 Binding sb={0};
 if(slot){
  sb=capture_binding(slot);
  if(!valid_binding(sb))return 0;
  U pp=findprop(sb.cls,"Parent"),parent2=0;D po=0,po2=0;
  if(!ui_pointer_layout(pp,sb.size,&po)||!rd(slot+po,&parent,8)||
     !valid_binding(sb)||findprop(sb.cls,"Parent")!=pp||!ui_pointer_layout(pp,sb.size,&po2)||po2!=po||
     !rd(slot+po,&parent2,8)||parent2!=parent||!valid_binding(sb))return 0;
 }
 if(findprop(row.cls,"Slot")!=p||!ui_pointer_layout(p,row.size,&off2)||off2!=off||
    !rd(row.obj+off,&again,8)||again!=slot||!valid_binding(row)||(slot&&!valid_binding(sb)))return 0;
 *out=parent;return 1;
}
static int layout_identity_retired(Binding box);
static int ui_cleanup_tracked(Binding*row,Binding*parent){
 if(!row->obj){*row=(Binding){0};*parent=(Binding){0};return 1;}
 if(!valid_binding(*row)){
  if(!layout_identity_retired(*row))return 0;
  *row=(Binding){0};*parent=(Binding){0};return 1;
 }
 U actual=0;
 if(!ui_tracked_parent(*row,&actual))return 0;
 if(actual){
  if(actual!=parent->obj||!valid_binding(*parent))return 0;
  U rm[2]={row->obj,0};
  /* The return value alone cannot prove that the relationship changed. */
  ui_call(UF_REMOVE,parent->obj,rm);
  if(!valid_binding(*row)||!ui_tracked_parent(*row,&actual)||actual)return 0;
 }
 *row=(Binding){0};*parent=(Binding){0};return 1;
}
static int ui_remember_stale(void){
 if(!umounted.obj)return 1;
 if(!valid_binding(umounted))return layout_identity_retired(umounted);
 if(!valid_binding(upanel))return 0;
 if(ui_stale_row.obj&&(ui_stale_row.obj!=umounted.obj||ui_stale_row.item!=umounted.item||ui_stale_row.serial!=umounted.serial)&&
    (valid_binding(ui_stale_row)||!layout_identity_retired(ui_stale_row)))return 0;
 ui_stale_row=umounted;ui_stale_parent=upanel;return 1;
}
static int ui_cleanup_needed(void){return pending_mount.obj||ui_stale_row.obj;}

/* 2.1 copyVisuals: only fresh card children, never tint text or vanilla widgets.
   Do not byte-copy nontrivial SlateBrush structures. Border_0 is the rim;
   Background is the interior. Lower linear intensity for native ASI path. */
static void ui_paint(U card){U nodes[128];int n=ui_walk(ui_ptr(ui_ptr(card,"WidgetTree"),"RootWidget"),nodes,128);float black[4]={0.f,0.f,0.f,1.f},edge[4]={0.012f,0.012f,0.012f,1.f};for(int i=0;i<n;i++){U o=nodes[i],cls=q(o+0x10);int border=derives(cls,"Border"),im=derives(cls,"Image");if(!border&&!im)continue;char nm[256];if(!objname(o,nm)||contains(nm,"Icon")||contains(nm,"icon")||contains(nm,"Symbol"))continue;if(ui_call(border?UF_BRUSH:UF_IMAGE,o,eq(nm,"Border_0")?edge:black)){style_colors++;style_fallbacks++;str("UI_PAINT ");str(nm);str("\r\n");}}}
/* Port of 2.1 adjustOriginalPanels: only the unique SizeBox_85 inside
   StatsWeapon / StatsMutants; one baseline per live widget identity. */
static Binding layout_pair[2],layout_page;
static D layout_attempts,layout_cooldown;
static float layout_target[2];static unsigned char layout_written[2];
typedef struct {float height;unsigned enabled;} LayoutOverride;
static LayoutOverride layout_original[2];static unsigned char layout_known[2],layout_claimed[2],layout_conflict[2];
static int layout_done,layout_refresh;static unsigned layout_prepass_failed;
#include "ui_layout_policy.h"
static int ui_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static int layout_restore_pending(void){return layout_claimed[0]||layout_claimed[1];}
static int layout_pair_valid(void){return valid_binding(layout_pair[0])&&valid_binding(layout_pair[1]);}
static int layout_due(void){return ui_bound()&&ui_mounted()&&(!valid_binding(layout_page)||!ui_same_binding(layout_page,upage)||(layout_done&&!layout_pair_valid())||(!layout_done&&!layout_cooldown));}
/* A negative class match must distinguish confirmed absence from an
   incomplete observation; otherwise uniqueness cannot be established. */
static int ui_selection_class(U cls,const char*target){
 if(!cls)return -1;
 for(unsigned i=0;cls&&i<32;i++){
  char nm[256];U next=0;
  if(!objname(cls,nm))return -1;
  if(eq(nm,target))return 1;
  if(!rd(cls+0x40,&next,8)||next==cls)return -1;
  cls=next;
 }
 return cls?-1:0;
}
static U ui_named_child(U tree,const char*nm,const char*cls){
 U a[256],match=0;int n=ui_walk(ui_ptr(tree,"RootWidget"),a,256);
 if(n<0)return 0;
 for(int i=0;i<n;i++){
  char namebuf[256];
  if(!object_valid(a[i])||!objname(a[i],namebuf))return 0;
  if(!eq(namebuf,nm))continue;
  if(cls){
   U type=0;if(!rd(a[i]+0x10,&type,8))return 0;
   int found=ui_selection_class(type,cls);if(found<0)return 0;if(!found)continue;
  }
  if(match)return 0;
  match=a[i];
 }
 return match&&object_valid(match)?match:0;
}
/* Icon-only experiment: borrow existing UTexture2D resources, never copy
   SlateBrush ownership or edit original widgets. Discover struct metadata. */
static U icon_image(U card){
 U tree=ui_ptr(card,"WidgetTree"),nodes[128],found=0,other=0;
 int n=ui_walk(ui_ptr(tree,"RootWidget"),nodes,128),matches=0,others=0;
 if(n<0)return 0;
 for(int i=0;i<n;i++){
  U o=nodes[i],cls=0;char nm[256];
  if(!object_valid(o)||!rd(o+0x10,&cls,8))return 0;
  int image_class=ui_selection_class(cls,"Image");if(image_class<0)return 0;if(!image_class)continue;
  if(!objname(o,nm))return 0;
  str("UI_ICON_IMAGE ");str(nm);str("\r\n");
  if(contains(nm,"Icon")||contains(nm,"icon")||contains(nm,"Symbol")){found=o;matches++;}
  else if(!contains(nm,"Background")&&!contains(nm,"Border")&&!contains(nm,"Frame")){other=o;others++;}
 }
 U selected=matches==1?found:matches==0&&others==1?other:0;
 return selected&&object_valid(selected)?selected:0;
}
/* Import our own PNGs; never modify a vanilla texture. Weak cache checked against GUObjectArray. */
static Binding icon_cache[9];
static U icon_import(int index){U pc=ui_owner_controller();if(!pc||index<0||index>=9)return 0;if(valid_binding(icon_cache[index]))return icon_cache[index].obj;if(!ui_fn_ok(UF_IMPORT)){str("UI_ICON_IMPORT_UNAVAILABLE\r\n");return 0;}U f=uf[UF_IMPORT].obj,a=findprop(f,"WorldContextObject"),b=findprop(f,"Filename"),c=findprop(f,"ReturnValue");if(!a||!b||!c||d(a+0x44)!=0||d(a+0x34)!=8||d(b+0x44)!=8||d(b+0x34)!=16||d(c+0x44)!=24||d(c+0x34)!=8){str("UI_ICON_IMPORT_ABI_REJECT\r\n");return 0;}W filename[1024];int n=0,last=0;while(n<990&&path[n]){filename[n]=path[n];if(path[n]==L'\\')last=n+1;n++;}n=last;const W dir[]=L"ESRIcons\\";for(int j=0;dir[j];j++)filename[n++]=dir[j];filename[n++]=(W)('1'+index);const W ext[]=L".png";for(int j=0;j<5;j++)filename[n++]=ext[j];struct {U world;FString file;U result;} args={pc,{filename,n,n},0};if(ui_owner_controller()!=pc||!ui_call(UF_IMPORT,ui_cdo(UF_IMPORT),&args)||!object_valid(args.result)||!derives(q(args.result+0x10),"Texture2D")){str("UI_ICON_IMPORT_FAILED\r\n");return 0;}icon_cache[index]=capture_binding(args.result);metric("UI_ICON_IMPORTED_INDEX=",index+1);return args.result;}
static int icon_set(U card,int index){U dest=icon_image(card);if(!dest)return 0;U tex=icon_import(index);if(!tex){/* hide empty image, not its layout */float invisible[4]={1,1,1,0};ui_call(UF_IMAGE,dest,invisible);return 0;}if(!ui_fn_ok(UF_TEXTURE))return 0;U f=uf[UF_TEXTURE].obj,prop=findprop(f,"Texture"),match=findprop(f,"bMatchSize");if(!prop||!match||d(prop+0x44)!=0||d(prop+0x34)!=8||d(match+0x44)!=8||d(match+0x34)!=1)return 0;unsigned char args[16]={0};for(unsigned i=0;i<8;i++)args[i]=(unsigned char)(tex>>(i*8));if(!ui_call(UF_TEXTURE,dest,args))return 0;float tint[4]={1,1,1,1};ui_call(UF_IMAGE,dest,tint);metric("UI_ICON_CUSTOM_SET=",index+1);return 1;}
static D icon_tier;static Binding icon_row;static int icon_xp_done;static D icon_attempts,icon_requested_tier;static int icon_due(void){return ui_mounted()&&(icon_attempts<3||icon_requested_tier!=ui_lasttier)&&(icon_tier!=ui_lasttier||!icon_xp_done);}static void icon_apply(void){if(!ui_mounted())return;if(icon_row.obj!=umounted.obj||icon_row.serial!=umounted.serial){icon_row=umounted;icon_tier=~0u;icon_xp_done=0;icon_attempts=0;}if(icon_tier==ui_lasttier&&icon_xp_done)return;if(icon_requested_tier!=ui_lasttier){icon_requested_tier=ui_lasttier;icon_attempts=0;}if(icon_attempts>=3)return;icon_attempts++;if(!ui_lasttier&&icon_tier!=0){U dest=icon_image(urank.obj);float invisible[4]={1,1,1,0};if(dest&&ui_call(UF_IMAGE,dest,invisible))icon_tier=0;}if(ui_lasttier>=1&&ui_lasttier<=8&&icon_tier!=ui_lasttier){if(icon_set(urank.obj,ui_lasttier-1))icon_tier=ui_lasttier;else str("UI_ICON_RANK_PENDING\r\n");}if(!icon_xp_done){icon_xp_done=icon_set(uxp.obj,8);if(!icon_xp_done)str("UI_ICON_XP_PENDING\r\n");}if(icon_tier==ui_lasttier&&icon_xp_done)icon_attempts=0;}
/* 2.1-style native label detection. Each GetText and Conv_TextToString return
   is initialized and destroyed through its own reflected property. */
/* GetCurrentLanguage succeeded on the user's actual game (LANGUAGE ru).
   Do not read arbitrary native FText labels using the unverified property ABI. */
static Binding language_fault_binding;
static int ui_language_ready(void){
 Binding f=uf[UF_LANGUAGE];
 return !language_quarantined&&ui_fn_ok(UF_LANGUAGE)&&(!language_fault_binding.obj||f.obj!=language_fault_binding.obj||f.item!=language_fault_binding.item||f.serial!=language_fault_binding.serial);
}
static void ui_language(void){if(ui_language_ready()){__try {ui_engine_language();}__except(1){language_fault_binding=uf[UF_LANGUAGE];str("LANGUAGE_ENGINE_QUERY_EXCEPTION; disabled for this binding\r\n");}}}
static U layout_find(const char*nm){U card=ui_ptr(upage.obj,nm);if(!card)card=ui_named_child(utree.obj,nm,0);if(!card||q(card+0x20)!=utree.obj)return 0;U tree=ui_ptr(card,"WidgetTree"),box=ui_named_child(tree,"SizeBox_85","SizeBox");return box&&q(box+0x20)==tree?box:0;}
static int layout_xy(U o,float*x,float*y){union{float f[4];double d[2];}p={{0}};if(!ui_call(UF_DESIRED,o,&p))return 0;if(r16(uf[UF_DESIRED].obj+0xb6)==16){*x=(float)p.d[0];*y=(float)p.d[1];}else{*x=p.f[0];*y=p.f[1];}return *x==*x&&*y==*y;}
/* Only a reflected, unique, native zero-argument Widget::ForceLayoutPrepass
   can be invoked. Do not construct Slate manually or guess a vtable slot.
   Optional: preserve the old deferred path on unsupported builds. */
static int layout_prepass(U page){
 if(layout_prepass_failed||!ui_fn_ok(UF_PREPASS)||!ui_bound()||page!=upage.obj)return 0;
 int ok=0;__try {ok=ui_call(UF_PREPASS,page,0);} __except(1){layout_prepass_failed=1;str("UI_LAYOUT_PREPASS_EXCEPTION_DISABLED\r\n");}
 if(ok)metric("UI_LAYOUT_PREPASS_AT_MS=",GetTickCount64());return ok;
}
/* Read both reflected fields twice. An unavailable flag is not an
   unset override. No new layout mutation without a reversible baseline. */
static int layout_read_override(Binding box,LayoutOverride*out){
 if(!valid_binding(box)||!derives(box.cls,"SizeBox"))return 0;
 U h=findprop(box.cls,"HeightOverride"),f=findprop(box.cls,"bOverride_HeightOverride");
 D hs=0,hd=0,ho=0,fs=0,fd=0,fo=0;unsigned char meta[4],a=0,b=0;float x=0,y=0;
 if(!h||!f||!rd(h+0x34,&hs,4)||!rd(h+0x30,&hd,4)||!rd(h+0x44,&ho,4)||
    !rd(f+0x34,&fs,4)||!rd(f+0x30,&fd,4)||!rd(f+0x44,&fo,4)||!rd(f+0x70,meta,4)||
    hs!=4||hd!=1||fs!=1||fd!=1||ho>box.size||box.size-ho<4||fo>=box.size||
    (fo>=ho&&fo-ho<4)||meta[0]!=1||meta[1]!=0||!meta[3]||(meta[3]&(meta[3]-1))||meta[2]!=meta[3])return 0;
 if(!rd(box.obj+fo,&a,1)||!rd(box.obj+ho,&x,4)||!rd(box.obj+ho,&y,4)||
    !rd(box.obj+fo,&b,1)||((a^b)&meta[3])||!samebytes((unsigned char*)&x,(unsigned char*)&y,4)||!valid_binding(box))return 0;
 if((a&meta[3])&&!(x>=-100000.f&&x<=100000.f))return 0;
 *out=(LayoutOverride){x,(a&meta[3])!=0};return 1;
}
static int layout_write_override(Binding box,LayoutOverride value){
 if(!valid_binding(box))return 0;
 if(!value.enabled)return ui_call(UF_CLEAR_HEIGHT,box.obj,0);
 unsigned short size=0;
 if(!ui_fn_ok(UF_HEIGHT)||!rd(uf[UF_HEIGHT].obj+0xb6,&size,2)||(size!=4&&size!=8))return 0;
 union{float f;double d;}v={0};
 if(size==8)v.d=value.height;else v.f=value.height;
 return ui_call(UF_HEIGHT,box.obj,&v);
}
/* Only a stable, different current registry occupant proves the exact
   old identity retired. Unreadable identity remains a pending claim. */
static int layout_identity_retired(Binding box){
 if(!profile||!box.obj)return 0;
 U arr=image+profile->gobj+0x10,ch=0,ch2=0,obj=0,obj2=0;D serial=0,serial2=0;
 unsigned char hdr[32],hdr2[32];
 if(!rd(arr,hdr,32)||!object_registry_header(hdr,box.index))return 0;
 U chunks=from(hdr),loc=chunks+8ULL*(box.index/65536);
 if(!rd(loc,&ch,8)||!ch)return 0;
 U item=ch+24ULL*(box.index%65536);
 return rd(item,&obj,8)&&rd(item+0x10,&serial,4)&&rd(arr,hdr2,32)&&object_registry_header(hdr2,box.index)&&
        from(hdr2)==chunks&&rd(loc,&ch2,8)&&ch2==ch&&
        rd(item,&obj2,8)&&obj2==obj&&rd(item+0x10,&serial2,4)&&serial2==serial&&
        (obj!=box.obj||serial!=box.serial);
}
static int layout_same_override(LayoutOverride a,LayoutOverride b){return a.enabled==b.enabled&&(!a.enabled||a.height==b.height);}
static void layout_forget(int i){
 layout_pair[i]=(Binding){0};layout_target[i]=0;layout_written[i]=layout_known[i]=layout_claimed[i]=layout_conflict[i]=0;layout_original[i]=(LayoutOverride){0};
}
static int layout_restore_slot(int i){
 if(!layout_claimed[i]){layout_forget(i);return 1;}
 Binding box=layout_pair[i];
 if(!valid_binding(box)){
  if(!layout_identity_retired(box))return 0;
  str("UI_LAYOUT_RESTORE_RETIRED\r\n");layout_forget(i);return 1;
 }
 LayoutOverride now;
 if(!layout_read_override(box,&now))return 0;
 if(layout_same_override(now,layout_original[i])){layout_forget(i);return 1;}
 if(!layout_same_override(now,(LayoutOverride){layout_target[i],1})){
  str("UI_LAYOUT_RESTORE_EXTERNAL_CHANGE_PRESERVED\r\n");layout_forget(i);return 1;
 }
 /* A failed native return may have changed state. Verify the property. */
 layout_write_override(box,layout_original[i]);
 if(!layout_read_override(box,&now)||!layout_same_override(now,layout_original[i]))return 0;
 if(ui_fn_ok(UF_INVALIDATE))ui_call(UF_INVALIDATE,box.obj,0);
 str("UI_LAYOUT_OVERRIDE_RESTORED\r\n");layout_forget(i);return 1;
}
static int layout_restore_all(void){
 int a=layout_restore_slot(0),b=layout_restore_slot(1);layout_done=0;layout_refresh=1;
 if(a&&b){layout_page=(Binding){0};layout_attempts=layout_cooldown=0;}
 return a&&b;
}
static void layout_apply(int fresh){
 if(!ui_bound()||!ui_mounted())return;
 if(!valid_binding(layout_page)||!ui_same_binding(layout_page,upage)){
  layout_page=upage;layout_refresh=1;layout_done=0;layout_attempts=layout_cooldown=0;
 }else if(layout_done&&!layout_pair_valid()){layout_refresh=1;layout_done=0;layout_attempts=layout_cooldown=0;}
 if(layout_done||(!fresh&&layout_cooldown))return;
 if(layout_attempts<12)layout_attempts++;
 layout_cooldown=esr_layout_retry_ticks(layout_attempts);
 if(!ui_fn_ok(UF_DESIRED)||!ui_fn_ok(UF_HEIGHT)){str("UI_LAYOUT_PENDING missing reflected setters\r\n");return;}
 if(layout_refresh||!layout_pair_valid()){
  U a=layout_find("StatsWeapon"),b=layout_find("StatsMutants");
  if(!a||!b||a==b){str("UI_LAYOUT_PENDING SizeBox_85 pair\r\n");return;}
  Binding pair[2]={capture_binding(a),capture_binding(b)};
  if(!valid_binding(pair[0])||!valid_binding(pair[1]))return;
  /* Restore displaced live identities before forgetting their baselines. */
  for(int i=0;i<2;i++)if(!ui_same_binding(layout_pair[i],pair[i])&&!layout_restore_slot(i))return;
  for(int i=0;i<2;i++)layout_pair[i]=pair[i];
  layout_refresh=0;
 }
 /* First try to populate desired sizes now, in the same game-thread job
    which mounted the row. This is safe even if no view is open yet:
    the bound live WidgetTree must still pass all ownership checks. */
 if(!layout_target[0]||!layout_target[1])layout_prepass(upage.obj);
 float x[2],y[2];for(int i=0;i<2;i++)if(!layout_xy(layout_pair[i].obj,&x[i],&y[i]))return;
 /* Capture both original overrides before changing either box. */
 for(int i=0;i<2;i++)if(!layout_known[i]){
  if(!layout_read_override(layout_pair[i],&layout_original[i])||(!layout_original[i].enabled&&!ui_fn_ok(UF_CLEAR_HEIGHT)))return;
  layout_known[i]=1;
 }
 if(!esr_layout_targets(layout_target,x,y)){str("UI_LAYOUT_PENDING desired size\r\n");return;}
 int applied=0;
 for(int i=0;i<2;i++){
  LayoutOverride current,want={layout_target[i],1};
  if(layout_conflict[i]||!layout_read_override(layout_pair[i],&current))continue;
  if(layout_claimed[i]&&layout_same_override(current,want)){layout_written[i]=1;continue;}
  if(!layout_same_override(current,layout_original[i])){
   layout_conflict[i]=1;layout_written[i]=0;str("UI_LAYOUT_EXTERNAL_CHANGE_PRESERVED\r\n");continue;
  }
  /* Journal intent before the setter, including a false-return side effect. */
  layout_claimed[i]=1;
  layout_write_override(layout_pair[i],want);
  layout_written[i]=layout_read_override(layout_pair[i],&current)&&layout_same_override(current,want);
  if(layout_written[i]){
   applied=1;metric(i?"UI_LAYOUT_MUTANTS_TARGET=":"UI_LAYOUT_WEAPON_TARGET=",(D)layout_target[i]);
   if(ui_fn_ok(UF_INVALIDATE))ui_call(UF_INVALIDATE,layout_pair[i].obj,0);
  }
 }
 if(applied)layout_prepass(upage.obj);
 int ok=1;
 for(int i=0;i<2;i++){
  float nx,ny;if(!layout_written[i]||!layout_xy(layout_pair[i].obj,&nx,&ny)||!esr_layout_near(ny,layout_target[i]))ok=0;
 }
 if(ok){layout_done=1;str("UI_LAYOUT_21_OK\r\n");metric("UI_LAYOUT_READY_AT_MS=",GetTickCount64());metric("UI_LAYOUT_READY_ON_MOUNT=",fresh);}
 else if(fresh)str("UI_LAYOUT_DEFERRED_AFTER_MOUNT\r\n");
}
static void ui_execute(void){if(!ui_job)return;ui_result=1;U owner_pc=ui_owner_controller();if(!owner_pc)return;if(ui_cleanup_needed()){if(!ui_cleanup_tracked(&pending_mount,&pending_parent)||!ui_cleanup_tracked(&ui_stale_row,&ui_stale_parent)){ui_result=8;ui_attempted=30;str("UI_CLEANUP_PENDING\r\n");return;}str("UI_TRACKED_ROWS_CLEARED\r\n");}if(!ui_mounted()&&umounted.obj){Binding cleanup_parent=upanel;if(!ui_cleanup_tracked(&umounted,&cleanup_parent)){ui_result=8;ui_attempted=30;return;}urank=(Binding){0};uxp=(Binding){0};}if(!ui_mounted()&&!layout_restore_all())str("UI_LAYOUT_RESTORE_PENDING; retain claim, allow card mount\r\n");if(!ui_bound()||!dispatch_followup_ready())return;if(ui_mounted()){int changed=0;if(!ui_bind_texts(urank.obj,uxp.obj,&changed)){ui_result=7;ui_rebind_requested=1;ui_attempted=30;return;}if(changed)str("UI_TEXT_REBOUND\r\n");if(!dispatch_followup_ready())return;ui_result=!changed&&!ui_job_values_dirty(ui_job_ready)?0:ui_update(ui_jobxp,changed)?0:7;if(!ui_result){if(dispatch_followup_ready())layout_apply(0);if(dispatch_followup_ready())icon_apply();}else{ui_rebind_requested=1;ui_attempted=30;}return;}if(ui_attempted)return;ui_attempted=30;
 for(int i=0;i<UF_COUNT;i++){if(i>=UF_BORDER_STYLE||i==UF_SET||i==UF_PARENT||i==UF_BRUSH||i==UF_IMAGE)continue;if(!ui_fn_ok(i)){ui_result=10+i;return;}}
 if(!dispatch_followup_ready()){metric("UI_MOUNT_DEFERRED_LEASE_MS=",(D)dispatch_lease_left_ms());ui_result=9;ui_attempted=0;str("UI_MOUNT_DEFERRED_LEASE\r\n");return;}
 U pc=owner_pc,cls=usample.cls;
 unsigned fail_a=0,fail_b=0;int after_a=0;
 U a=ui_create(pc,cls);fail_a=ui_create_fail;
 U b=0;
 if(a){after_a=dispatch_followup_ready();if(after_a){b=ui_create(pc,cls);if(!b)fail_b=ui_create_fail;}}
 if(!a||!b){
  if(a&&!after_a){metric("UI_CREATE_LEASE_EXPIRED_OWNER=",owner_pc?1:0);metric("UI_CREATE_LEASE_LEFT_MS=",(D)dispatch_lease_left_ms());ui_result=9;ui_attempted=0;str("UI_MOUNT_LEASE_EXPIRED\r\n");return;}
  metric("UI_CREATE_FAIL_STAGE=",a?fail_b:fail_a);metric("UI_CREATE_HAD_FIRST=",a?1:0);metric("UI_CREATE_AFTER_A=",(D)after_a);
  ui_result=2;return;
 }int text_changed=0;if(!ui_bind_texts(a,b,&text_changed)){ui_result=3;return;}
 style_brushes=style_colors=style_fallbacks=0;ui_paint(a);ui_paint(b);if(!ui_update(ui_jobxp,1)){ui_result=7;return;}str("UI_TEXT_READY_BEFORE_ATTACH\r\n");
 U hcls=q(uf[UF_ADDH].obj+0x20),p[3]={hcls,utree.obj,0};if(!ui_call(UF_SPAWN,ui_cdo(UF_SPAWN),p)||!object_valid(p[2])||q(p[2]+0x10)!=hcls){ui_result=4;return;}U hb=p[2];U sa=ui_add(UF_ADDH,hb,a),sb=ui_add(UF_ADDH,hb,b);if(!sa||!sb){ui_result=5;return;}struct{float value;unsigned char rule,pad[3];}sz={1.f,1,{0}};unsigned char align=3;float gap[4]={-2,0,12,0},inset[4]={-10,10,0,-10};for(int i=0;i<2;i++){U slot=i?sb:sa;if(!ui_call(UF_SIZE,slot,&sz)||!ui_call(UF_HALIGN,slot,&align)||!ui_call(UF_VALIGN,slot,&align)){ui_result=5;return;}}if(!ui_call(UF_HPAD,sa,gap)){ui_result=5;return;}pending_mount=capture_binding(hb);pending_parent=upanel;if(!pending_mount.obj||!ui_bound()||ui_owner_controller()!=owner_pc||!valid_binding(pending_parent)||!dispatch_followup_ready()){ui_result=6;return;}U vs=ui_add(UF_ADDV,upanel.obj,hb);if(!vs){ui_result=6;return;}if(!dispatch_followup_ready()||!ui_call(UF_VPAD,vs,inset)||!dispatch_followup_ready()||!ui_call(UF_VHALIGN,vs,&align)){ui_cleanup_tracked(&pending_mount,&pending_parent);ui_result=6;return;}umounted=pending_mount;urank=capture_binding(a);uxp=capture_binding(b);
 ui_result=ui_mounted()?0:8;
 if(!ui_result){
  int post=0;
  if(!ui_bind_texts(a,b,&post)||(post&&!ui_update(ui_jobxp,1)))ui_result=7;
  else if(!ui_bound()||!ui_mounted()||ui_owner_controller()!=owner_pc||!dispatch_followup_ready())ui_result=8;
  else if(post)str("UI_TEXT_REBOUND_AFTER_ATTACH\r\n");
 }
 if(ui_result){
  ui_cleanup_tracked(&pending_mount,&pending_parent);
  umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};return;
 }
 pending_mount=(Binding){0};pending_parent=(Binding){0};ui_attempted=0;layout_cooldown=0;
 str("UI_NATIVE_21_ROW_OK\r\n");metric("UI_ROW_MOUNT_AT_MS=",GetTickCount64());metric("UI_ROW_MOUNT_DATA_READY=",ui_job_ready);
 if(dispatch_followup_ready())icon_apply();if(dispatch_followup_ready())layout_apply(1);metric("UI_MOUNT_LAYOUT_READY=",layout_done);
}
