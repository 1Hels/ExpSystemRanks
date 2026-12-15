#!/usr/bin/env python3
"""Actual tracked-row cleanup with injected reflected read and remove outcomes."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
body=ui[ui.index("static int ui_tracked_parent("):ui.index("static int ui_cleanup_needed(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding row={100,10,1,1,1,64},parent={200,20,2,2,2,64},slot={300,30,3,3,3,64},other={400,40,4,4,4,64};
static Binding ui_stale_row,ui_stale_parent,umounted,upanel;
static int remove_mode,read_fail,invalid_row,invalid_parent,removed,retired_row;
static int layout_identity_retired(Binding b){return b.obj==100&&retired_row;}
static U slot_ptr=300,parent_ptr=200;
static int valid_binding(Binding b){return b.obj&&!(b.obj==100&&invalid_row)&&!(b.obj==200&&invalid_parent);}
static Binding capture_binding(U o){return o==300?slot:(Binding){0};}
static U findprop(U cls,const char*nm){(void)nm;return cls==10?1000:cls==30?2000:0;}
static D d(U a){U off=a%1000;return off==0x34?8:off==0x30?1:off==0x44?16:0;}
static int rd(U a,void*out,U n){assert(n==8);if(read_fail)return 0;*(U*)out=a==116?slot_ptr:a==316?parent_ptr:0;return 1;}
enum{UF_REMOVE};
static int ui_call(int i,U o,void*p){assert(i==UF_REMOVE&&o==200&&*(U*)p==100);removed++;if(remove_mode==1)return 0;if(remove_mode==2)return 1;if(remove_mode==3){read_fail=1;return 1;}slot_ptr=0;parent_ptr=0;return 1;}
static U ui_parent(U o){(void)o;return slot_ptr?parent_ptr:0;}
static void str(const char*s){(void)s;}
'''
old=mock+r'''
int main(void){
 ui_stale_row=row;ui_stale_parent=parent;U hb=999;remove_mode=1;
'''+(root/"test_ui_cleanup_baseline.inc").read_text()+r'''
 assert(removed==1&&parent_ptr==200&&!ui_stale_row.obj);
 puts("BASELINE NEGATIVE REPRO: failed stale-row removal discards the tracked identity");
}
'''
new=mock+body+r'''
int main(void){
 Binding r=row,p=parent;
 remove_mode=1;assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&p.obj==200&&removed==1);
 remove_mode=2;assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&removed==2);
 read_fail=1;assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&removed==2);
 read_fail=0;parent_ptr=400;assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&removed==2);
 parent_ptr=200;invalid_parent=1;assert(!ui_cleanup_tracked(&r,&p)&&removed==2);
 invalid_parent=0;remove_mode=3;assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&removed==3);
 read_fail=0;remove_mode=0;assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&!p.obj&&removed==4);
 r=row;p=parent;assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&removed==4);
 r=row;p=parent;invalid_row=1;retired_row=1;assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&removed==4);invalid_row=retired_row=0;
 umounted=row;upanel=parent;assert(ui_remember_stale());
 umounted=other;assert(!ui_remember_stale()&&ui_stale_row.obj==100);
 assert(ui_cleanup_tracked(&ui_stale_row,&ui_stale_parent));
 assert(ui_remember_stale()&&ui_stale_row.obj==400);
 puts("PASS actual tracked-row cleanup: failure/read ambiguity/reparent retained, confirmed detach releases, stale reference never overwritten");
}
'''

identity_checks=r'''
int main(void){
 Binding r=row,p=parent;
 invalid_row=1;retired_row=0;
#ifdef PRIOR
 assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&!p.obj);
#else
 assert(!ui_cleanup_tracked(&r,&p)&&r.obj==100&&p.obj==200&&!removed);
 invalid_row=0;assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&!p.obj&&removed==1);
 r=row;p=parent;invalid_row=1;retired_row=1;assert(ui_cleanup_tracked(&r,&p)&&!r.obj&&!p.obj&&removed==1);
#endif
 retired_row=0;umounted=row;upanel=parent;ui_stale_row=(Binding){0};ui_stale_parent=(Binding){0};
#ifdef PRIOR
 assert(ui_remember_stale()&&!ui_stale_row.obj);
#else
 assert(!ui_remember_stale()&&!ui_stale_row.obj);
#endif
 ui_stale_row=row;ui_stale_parent=parent;umounted=other;
#ifdef PRIOR
 assert(ui_remember_stale()&&ui_stale_row.obj==400);
 puts("BASELINE NEGATIVE REPRO: uncertain row identity discarded or overwritten without retirement evidence");
#else
 assert(!ui_remember_stale()&&ui_stale_row.obj==100&&ui_stale_parent.obj==200);
 retired_row=1;assert(ui_remember_stale()&&ui_stale_row.obj==400);
 puts("PASS actual tracked row identity: uncertain observation retained; live recovery and proven retirement release");
#endif
 return 0;
}
'''
prior_identity="#define PRIOR 1\n"+mock+(root/"test_ui_cleanup_identity_baseline.inc").read_text()+identity_checks
new_identity=mock+body+identity_checks

with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new),("prior_identity",prior_identity),("new_identity",new_identity)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
