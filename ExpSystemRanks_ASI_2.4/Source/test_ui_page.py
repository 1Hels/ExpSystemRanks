#!/usr/bin/env python3
"""Actual candidate publication and anchor selection, synthetic object boundary."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
refl=(root/"reflection.inc").read_text()
helper=ui[ui.index("static int ui_bindings_valid("):ui.index("static void ui_capture_job_data(")]
body=refl[refl.index("static Binding ui_pending_page"):refl.index("static int ui_bind_page(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding upage,utree,usample,upanel,uartifact,umounted,urank,uxp;
static int ui_attempted,owner_ok=1,remember_calls,remember_fail,report_calls;
static Binding capture_binding(U o){return (Binding){o,1,o+100,1,(D)o,128};}
static int valid_binding(Binding b){return b.obj!=0;}
static int object_valid(U o){return o!=0;}
static int ui_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static U q(U a){if(a==1100+0x20||a==1200+0x20||a==1300+0x20||a==1400+0x20)return 1000;return 0;}
static D d(U a){(void)a;return 0;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int objname(U w,char*n){strcpy(n,w==1100||w==1400?"StatsMoneyEarned":w==1200?"StatsArtifactsFound":"VerticalBox_556");return 1;}
static int derives(U c,const char*s){(void)c;(void)s;return 1;}
static int ui_page_owner_ok(U o){return o&&owner_ok;}
static U ui_ptr(U o,const char*s){return !strcmp(s,"WidgetTree")?1000:o;}
static int ui_ancestor(U o,U parent){return o&&parent;}
static int ui_bound(void){return owner_ok;}
static int ui_remember_stale(void){remember_calls++;return !remember_fail;}
static void ui_report_page(void){report_calls++;}
static void str(const char*s){(void)s;}
'''
setup=r'''
static void setup(void){
 ui_pending_reset();upage=capture_binding(1);utree=capture_binding(2);upanel=capture_binding(3);usample=capture_binding(4);uartifact=capture_binding(5);umounted=capture_binding(6);urank=capture_binding(7);uxp=capture_binding(8);
 ui_pending_page=capture_binding(900);ui_pending_tree=capture_binding(1000);
 owner_ok=1;remember_calls=remember_fail=report_calls=0;
 ui_anchor(1100);ui_anchor(1200);ui_anchor(1300);
}
'''
old=mock+(root/"test_ui_page_baseline.inc").read_text()+setup+r'''
int main(void){
 setup();owner_ok=0;assert(!ui_commit_page()&&upage.obj==900&&!umounted.obj&&remember_calls==1);
 setup();ui_anchor(1400);assert(ui_commit_page()&&usample.obj==1400);
 puts("BASELINE NEGATIVE REPRO: rejected candidate replaces live state; duplicate anchor silently wins");
}
'''
new=mock+helper+body+setup+r'''
int main(void){
 setup();owner_ok=0;assert(!ui_commit_page()&&upage.obj==1&&upanel.obj==3&&umounted.obj==6&&!remember_calls);
 setup();ui_anchor(1100);assert(!ui_anchor_conflict&&ui_commit_page()&&upage.obj==900&&usample.obj==1100&&!umounted.obj&&report_calls==1);
 setup();ui_anchor(1400);assert(ui_anchor_conflict&&!ui_commit_page()&&upage.obj==1&&umounted.obj==6&&!remember_calls);
 setup();ui_pending_artifact=capture_binding(1500);assert(!ui_commit_page()&&upage.obj==1&&!remember_calls);
 setup();remember_fail=1;assert(!ui_commit_page()&&upage.obj==1&&umounted.obj==6&&remember_calls==1);
 puts("PASS actual candidate admission: owner/tree validation before publication, repeated identity accepted, distinct anchor rejected, cleanup refusal preserves live state");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
