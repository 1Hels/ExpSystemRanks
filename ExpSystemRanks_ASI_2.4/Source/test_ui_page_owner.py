#!/usr/bin/env python3
"""Actual preceding/current PDA owner acceptance, including stable-null vs unreadable."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
body=ui[ui.index("static int ui_pointer_layout("):ui.index("static U ui_parent(")]+ui[ui.index("static int ui_page_owner_ok("):ui.index("static Binding ui_early_pc")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static D mode,ptr_reads;
static int ui_active_view_conflict;
static Binding ui_active_view;
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int object_valid(U o){return o==0x1000||o==0x2000||o==0x3000||o==0x6000;}
static int derives(U o,const char*s){return o==0x5000&&eq(s,"WidgetTree");}
static int objname(U o,char*s){if(o!=0x4000)return 0;strcpy(s,"W_PDABookView_C");return 1;}
static Binding capture_binding(U o){
 if(!object_valid(o))return (Binding){0};
 return (Binding){o,0x4000,o+0x100,1,(D)o,128};
}
static int valid_binding(Binding b){return b.obj&&!(mode==6&&b.obj==0x2000);}
static U findprop(U cls,const char*s){return cls==0x4000&&eq(s,"WidgetTree")&&mode!=7?0x7000:0;}
static int rd(U a,void*out,U n){
 U v=0;
 if(a==0x1020&&n==8)v=0x2000;
 else if(a==0x2020&&n==8)v=0x3000;
 else if(a==0x3010&&n==8)v=0x4000;
 else if(a==0x2010&&n==8)v=0x5000;
 else if(a==0x4110&&n==8)v=0x9999;
 else if((a==0x1008||a==0x3008)&&n==4)v=0;
 else if(a==0x7034&&n==4){if(mode==8)return 0;v=8;}
 else if(a==0x7030&&n==4)v=1;
 else if(a==0x7044&&n==4){if(mode==2)return 0;v=64;}
 else if(a==0x3040&&n==8){
  if(mode==5)return 0;
  ptr_reads++;v=mode==1?0:mode==4||(mode==3&&ptr_reads>1)?0x6000:0x2000;
 }else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static void reset(D m){mode=m;ptr_reads=0;ui_active_view=(Binding){0};ui_active_view_conflict=0;}
'''
checks=r'''
int main(void){
 reset(0);assert(ui_page_owner_ok(0x1000));
 reset(1);assert(ui_page_owner_ok(0x1000)); /* keep confirmed early null path */
 reset(4);assert(!ui_page_owner_ok(0x1000));
 reset(0);ui_active_view_conflict=1;assert(!ui_page_owner_ok(0x1000));
 reset(0);ui_active_view=capture_binding(0x6000);assert(!ui_page_owner_ok(0x1000));
 for(D m=2;m<=8;m++){
  if(m==4)continue;
  reset(m);
#ifdef PRIOR
  assert(ui_page_owner_ok(0x1000));
#else
  assert(!ui_page_owner_ok(0x1000));
  reset(0);assert(ui_page_owner_ok(0x1000));
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: failed WidgetTree observation admitted as early null by actual page owner gate");
#else
 puts("PASS actual PDA owner gate: stable early null retained; failed/torn/missing property and stale target rejected");
#endif
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("prior",(root/"test_ui_page_owner_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+code+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
