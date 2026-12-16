#!/usr/bin/env python3
"""Actual old/current OpenViews reader. Header-stable payload change and
unreadable non-null entries cannot authorize an active PDA."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"reflection.inc").read_text()
body=s[s.index("static int ui_read_active_views("):s.index("static int ui_anchor_reject(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding ui_manager={100,200,1,1,1,128},ui_active_view,ui_view_class;
static D ui_manager_matches=1;
static U ui_view_prop,ui_view_prop_cls;
static int ui_view_diag,ui_active_view_conflict,ui_active_view_closed,ui_scan_active;
static D ui_scan_cursor;
static unsigned mode,payload_reads,binds,resets;
static U image=0x10000;
static struct{U gobj;}cfg={0x1000};
#define profile (&cfg)
static int valid_binding(Binding b){return b.obj&&!(mode==3&&b.obj==400);}
static int object_valid(U o){return o&&!(mode==3&&o==400);}
static Binding capture_binding(U o){return object_valid(o)?(Binding){o,o==300||o==400?500:600,o+1,1,1,128}:(Binding){0};}
static U q(U a){if(a==300+0x10||a==400+0x10)return 500;if(a==1000+0x78)return 1100;return 0;}
static D d(U a){if(a==1000+0x34)return 16;if(a==1000+0x30)return 1;if(a==1000+0x44)return 64;if(a==1100+0x34)return 8;return 0;}
static U findprop(U cls,const char*s){assert(cls==200&&!strcmp(s,"OpenViews"));return 1000;}
static int objname(U o,char*s){if(o!=500)return 0;strcpy(s,"W_PDABookView_C");return 1;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static void w32(void*p,D v){memcpy(p,&v,4);}static void w64(void*p,U v){memcpy(p,&v,8);}
static int rd(U a,void*out,U n){
 memset(out,0,n);
 if(a==164&&n==16){if(mode==4)return 0;w64(out,2000);w32((char*)out+8,mode==5?0:mode==3||mode==6?2:1);w32((char*)out+12,2);return 1;}
 if(a==2000&&(n==8||n==16)){payload_reads++;w64(out,(mode==2&&payload_reads>1)?400:300);if(n==16)w64((char*)out+8,400);return 1;}
 if(n==4){w32(out,d(a));return 1;}if(n==8){w64(out,q(a));return 1;}return 0;
}
static U GetTickCount64(void){return 1;}
static void str(const char*s){(void)s;}static void field(const char*s,U x){(void)s;(void)x;}static void metric(const char*s,U x){(void)s;(void)x;}
static void ui_pending_reset(void){resets++;}
static U ui_ptr(U o,const char*s){return o&&eq(s,"StatisticPage")?700:0;}
static int ui_page_owner_ok(U o){return o==700;}
static int ui_bind_page(U o,D n){(void)n;assert(o==700);binds++;return 1;}
static void reset(unsigned m){mode=m;payload_reads=binds=resets=0;ui_active_view=ui_view_class=(Binding){0};ui_active_view_conflict=ui_active_view_closed=ui_view_diag=0;ui_view_prop=ui_view_prop_cls=0;ui_manager_matches=1;}
'''
old=mock+(root/"test_active_view_baseline.inc").read_text()+r'''
int main(void){
 reset(2);ui_check_active_view();assert(ui_active_view.obj==300&&binds==1&&payload_reads==1);
 reset(3);ui_check_active_view();assert(ui_active_view.obj==300&&binds==1);
 puts("BASELINE NEGATIVE REPRO: OpenViews accepts changed payload and unreadable second view as unique");
}
'''
new=mock+body+r'''
int main(void){
 reset(0);ui_check_active_view();assert(ui_active_view.obj==300&&binds==1&&payload_reads==2&&!ui_active_view_conflict&&!ui_active_view_closed);
 mode=4;ui_check_active_view();assert(!ui_active_view.obj&&ui_active_view_conflict&&!ui_active_view_closed);
 mode=0;ui_check_active_view();assert(ui_active_view.obj==300&&!ui_active_view_conflict&&!ui_active_view_closed);
 reset(2);ui_check_active_view();assert(!ui_active_view.obj&&!binds&&ui_active_view_conflict);
 reset(3);ui_check_active_view();assert(!ui_active_view.obj&&!binds&&ui_active_view_conflict);
 reset(6);ui_check_active_view();assert(!ui_active_view.obj&&!binds&&ui_active_view_conflict);
 reset(5);ui_check_active_view();assert(!ui_active_view.obj&&!ui_active_view_conflict&&ui_active_view_closed);
 ui_check_active_view();assert(ui_active_view_closed&&!binds);
 reset(0);ui_manager_matches=0;ui_check_active_view();assert(!ui_active_view_conflict);
 reset(0);ui_check_active_view();ui_manager_matches=0;ui_check_active_view();assert(ui_active_view_conflict&&!ui_active_view.obj);
 puts("PASS actual active view: stable read, in-place change/unknown entry/duplicate rejection, stale owner and recovery");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
