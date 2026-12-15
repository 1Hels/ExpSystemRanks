static Binding layout_pair[2],layout_page;
static D layout_attempts,layout_cooldown;
static float layout_target[2];static unsigned char layout_written[2];
static int layout_done,layout_refresh;static unsigned layout_prepass_failed;
#include "ui_layout_policy.h"
static int ui_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static int layout_pair_valid(void){return valid_binding(layout_pair[0])&&valid_binding(layout_pair[1]);}
static int layout_due(void){return ui_bound()&&ui_mounted()&&(!valid_binding(layout_page)||!ui_same_binding(layout_page,upage)||(layout_done&&!layout_pair_valid())||(!layout_done&&!layout_cooldown));}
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
  /* Preserve the baseline of a surviving box, even across a page rebind. */
  for(int i=0;i<2;i++){if(!ui_same_binding(layout_pair[i],pair[i])){layout_target[i]=0;layout_written[i]=0;}layout_pair[i]=pair[i];}
  layout_refresh=0;
 }
 /* First try to populate desired sizes now, in the same game-thread job
    which mounted the row. This is safe even if no view is open yet:
    the bound live WidgetTree must still pass all ownership checks. */
 if(!layout_target[0]||!layout_target[1])layout_prepass(upage.obj);
 float x[2],y[2];for(int i=0;i<2;i++)if(!layout_xy(layout_pair[i].obj,&x[i],&y[i]))return;
 if(!esr_layout_targets(layout_target,x,y)){str("UI_LAYOUT_PENDING desired size\r\n");return;}
 int applied=0;
 for(int i=0;i<2;i++){
  if(layout_written[i]&&esr_layout_near(y[i],layout_target[i]))continue;
  if(!valid_binding(layout_pair[i]))return;
  union{float f;double d;}v;if(r16(uf[UF_HEIGHT].obj+0xb6)==8)v.d=layout_target[i];else v.f=layout_target[i];
  if(ui_call(UF_HEIGHT,layout_pair[i].obj,&v)){
   layout_written[i]=1;applied=1;metric(i?"UI_LAYOUT_MUTANTS_TARGET=":"UI_LAYOUT_WEAPON_TARGET=",(D)layout_target[i]);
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
