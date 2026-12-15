#!/usr/bin/env python3
"""Actual layout_apply and ui_commit_page, with mocked widget identities.
No live Slate sizing or UObject ownership claim."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
refl=(root/"reflection.inc").read_text()
newstate=ui[ui.index("static Binding layout_pair[2]"):ui.index("static int ui_selection_class(")]
newlayout=ui[ui.index("static int layout_same_override("):ui.index("static void ui_execute")]
newpage=refl[refl.index("static int ui_commit_page(void)"):refl.index("static int ui_bind_page(")]
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
enum{UF_DESIRED,UF_HEIGHT,UF_INVALIDATE,UF_CLEAR_HEIGHT,UF_COUNT};
static Binding uf[UF_COUNT],upage,utree,upanel,usample,uartifact,umounted,urank,uxp;
static Binding ui_pending_page,ui_pending_tree,ui_pending_sample,ui_pending_panel,ui_pending_artifact;
static int ui_attempted;
static U box[2]={10,20};
static U dead;
static float heights[64],original_desired[64],overrides[64];static unsigned active[64];static int clear_available=1,retired=1,read_override_fail;
static int writes[64],fail_write,fail_read,prepasses,remember_calls,remember_fail;
static Binding capture_binding(U o){return (Binding){o,1,o+100,1,(D)o,128};}
static int valid_binding(Binding b){return b.obj&&b.obj!=dead;}
static int ui_bound(void){return 1;}
static int ui_anchor_conflict;
static int ui_bindings_valid(Binding a,Binding b,Binding c,Binding d,Binding e){return a.obj&&b.obj&&c.obj&&d.obj&&e.obj;}
static int ui_mounted(void){return umounted.obj!=0;}
static int ui_fn_ok(int i){return i!=UF_CLEAR_HEIGHT||clear_available;}
static unsigned short r16(U a){(void)a;return 4;}
static U layout_find(const char*s){return !strcmp(s,"StatsWeapon")?box[0]:box[1];}
static int layout_prepass(U p){assert(p==upage.obj);prepasses++;return 1;}
static int layout_xy(U o,float*x,float*y){if(o==dead||fail_read==(int)o)return 0;*x=600;*y=heights[o];return 1;}
static int ui_call(int i,U o,void*p){if(i==UF_HEIGHT){writes[o]++;if(fail_write==(int)o)return 0;heights[o]=overrides[o]=*(float*)p;active[o]=1;}return 1;}
static void str(const char*s){(void)s;}static void metric(const char*s,U x){(void)s;(void)x;}
static U GetTickCount64(void){return 1;}
static int ui_ancestor(U o,U parent){return o&&parent;}
static U ui_ptr(U o,const char*s){(void)s;return o;}
static int ui_remember_stale(void){remember_calls++;return !remember_fail;}
static void ui_report_page(void){}
static void ui_pending_reset(void){}
static void reset(void){
 upage=capture_binding(1);utree=capture_binding(2);upanel=capture_binding(3);usample=capture_binding(4);uartifact=capture_binding(5);umounted=capture_binding(6);urank=capture_binding(7);uxp=capture_binding(8);
 box[0]=10;box[1]=20;dead=0;memset(writes,0,sizeof(writes));memset(heights,0,sizeof(heights));heights[10]=400;heights[20]=420;heights[30]=410;memcpy(original_desired,heights,sizeof(heights));memset(overrides,0,sizeof(overrides));memset(active,0,sizeof(active));clear_available=retired=1;read_override_fail=0;
 fail_write=fail_read=prepasses=remember_calls=remember_fail=ui_attempted=0;
 ui_pending_page=upage;ui_pending_tree=utree;ui_pending_sample=usample;ui_pending_artifact=uartifact;ui_pending_panel=capture_binding(9);
}
'''
old=mock+(root/"test_ui_layout_baseline.inc").read_text()+r'''
int main(void){
 reset();layout_apply(1);assert(layout_done&&heights[10]==490&&heights[20]==510);
 dead=20;box[1]=30;assert(!layout_due());layout_apply(1);assert(!writes[30]);
 dead=0;box[1]=20;upage=capture_binding(11);layout_apply(1);assert(heights[10]==580&&heights[20]==600);
 reset();assert(ui_commit_page()&&upanel.obj==9&&umounted.obj==6&&!remember_calls);
 puts("BASELINE NEGATIVE REPRO: completed layout misses replaced box, adds height twice on surviving boxes, panel replacement loses old parent identity");
}
'''
detach_old=mock+(root/"test_ui_restore_baseline.inc").read_text()+r'''
int main(void){
 reset();layout_apply(1);assert(layout_done&&active[10]&&active[20]&&heights[10]==490&&heights[20]==510);
 umounted=(Binding){0};layout_apply(0);
 assert(!layout_due()&&active[10]&&active[20]&&heights[10]==490&&heights[20]==510);
 puts("BASELINE NEGATIVE REPRO: prior production layout leaves both native overrides enabled after ESR row disappears");
}
'''
new=mock+newstate+r'''
static int layout_read_override(Binding b,LayoutOverride*out){if(!valid_binding(b)||read_override_fail==(int)b.obj)return 0;*out=(LayoutOverride){overrides[b.obj],active[b.obj]};return 1;}
static int layout_write_override(Binding b,LayoutOverride v){
 if(!valid_binding(b))return 0;
 if(v.enabled)return ui_call(UF_HEIGHT,b.obj,&v.height);
 writes[b.obj]++;if(!clear_available||fail_write==(int)b.obj)return 0;
 active[b.obj]=0;heights[b.obj]=original_desired[b.obj];return 1;
}
static int layout_identity_retired(Binding b){return retired&&b.obj==dead;}
'''+newlayout+newpage+r'''
static void clear(void){layout_forget(0);layout_forget(1);layout_page=(Binding){0};layout_attempts=layout_cooldown=0;layout_done=layout_refresh=0;reset();}
int main(void){
 clear();layout_apply(1);assert(layout_done&&heights[10]==490&&heights[20]==510&&!layout_due());
 dead=20;box[1]=30;assert(layout_due());layout_apply(0);
 assert(layout_done&&heights[10]==490&&heights[30]==500&&writes[10]==1&&writes[30]==1);
 upage=capture_binding(11);layout_apply(1);
 assert(layout_done&&heights[10]==490&&heights[30]==500&&writes[10]==1&&writes[30]==1);
 clear();fail_write=20;layout_apply(1);assert(!layout_done&&heights[10]==490&&heights[20]==420);
 fail_write=0;layout_cooldown=0;layout_apply(0);assert(layout_done&&heights[10]==490&&heights[20]==510&&writes[10]==1);
 clear();heights[20]=50;layout_apply(1);assert(!layout_done&&!writes[10]&&!writes[20]);
 heights[20]=420;layout_cooldown=0;layout_apply(0);assert(layout_done);
 clear();layout_apply(1);dead=20;box[1]=0;layout_apply(0);assert(!layout_done&&!layout_due());
 layout_cooldown=0;assert(layout_due());box[1]=30;layout_apply(0);assert(layout_done&&heights[30]==500);
 clear();remember_fail=1;assert(!ui_commit_page()&&upanel.obj==3&&umounted.obj==6&&remember_calls==1);
 remember_fail=0;assert(ui_commit_page()&&upanel.obj==9&&!umounted.obj&&!urank.obj&&!uxp.obj&&remember_calls==2);
 clear();layout_apply(1);assert(layout_done&&layout_restore_pending());umounted=(Binding){0};
 assert(layout_restore_all()&&!layout_restore_pending()&&!active[10]&&!active[20]&&heights[10]==400&&heights[20]==420);
 umounted=capture_binding(6);layout_apply(1);assert(layout_done&&heights[10]==490&&heights[20]==510);
 clear();active[10]=1;overrides[10]=370;heights[10]=370;layout_apply(1);assert(layout_done&&heights[10]==460);
 assert(layout_restore_all()&&active[10]&&overrides[10]==370&&!active[20]);
 clear();layout_apply(1);overrides[10]=heights[10]=555;active[10]=1;
 assert(layout_restore_all()&&heights[10]==555&&active[10]&&!active[20]);
 clear();read_override_fail=20;layout_apply(1);assert(!writes[10]&&!writes[20]);
 read_override_fail=0;clear_available=0;layout_cooldown=0;layout_apply(0);assert(!writes[10]&&!writes[20]);
 clear();layout_apply(1);fail_write=10;assert(!layout_restore_all()&&layout_claimed[0]&&!layout_claimed[1]);
 fail_write=0;assert(layout_restore_all()&&!layout_restore_pending());
 clear();layout_apply(1);dead=10;retired=0;assert(!layout_restore_all()&&layout_claimed[0]);
 retired=1;assert(layout_restore_all()&&!layout_restore_pending());
 puts("PASS actual reversible override lifecycle: clear vs original set, repeated mount, external change, baseline rejection, restoration retry and retired identity");
 puts("PASS actual layout lifecycle: replaced box, surviving baseline, partial setter failure, invalid size, paced recovery; same-page panel replacement retains cleanup gate");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("detach-baseline",detach_old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
