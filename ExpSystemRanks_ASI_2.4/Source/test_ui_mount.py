#!/usr/bin/env python3
"""Actual ui_execute old/new with deterministic injected failures at the
engine boundary. No claim about UE GC or Slate behavior."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static void ui_execute(void){"):]
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
enum{UF_CREATE,UF_SPAWN,UF_TEXT,UF_ADDH,UF_ADDV,UF_SIZE,UF_HALIGN,UF_VALIGN,UF_HPAD,UF_VPAD,UF_VHALIGN,UF_REMOVE,UF_PARENT,UF_SET,UF_BRUSH,UF_IMAGE,UF_BORDER_STYLE,UF_COUNT};
static Binding uf[UF_COUNT],upanel={50},utree={51},usample={52,53},umounted,urank,uxp,pending_mount,pending_parent,ui_stale_row,ui_stale_parent;
static int ui_job=1,ui_result,ui_attempted,ui_job_ready=1,ui_rebind_requested,layout_done;
static D style_brushes,style_colors,style_fallbacks,layout_cooldown;
static U ui_jobxp=123;
static unsigned ui_create_fail;
static U next=100,attached[64];
static unsigned count,creates,step,fail,binds,layouts,icons,cleanup_block,after_attach_failure,side_effect_failure,owner_lost,update_fail;
static unsigned lease_lost,lease_expire_at,expire_on_attach,expire_on_icon;
static int dispatch_followup_ready(void){return !lease_lost;}
static int dispatch_lease_left_ms(void){return lease_lost?0:3000;}
static int pass(void){++step;if(lease_expire_at==step)lease_lost=1;return step!=fail;}
static Binding capture_binding(U o){return (Binding){o,53,o+1000,1,1,128};}
static int valid_binding(Binding b){return b.obj!=0;}
static int object_valid(U o){return o!=0;}
static U q(U a){(void)a;return 53;}
static U ui_owner_controller(void){return owner_lost?0:1;}
static int ui_bound(void){return 1;}
static int ui_mounted(void){if(!umounted.obj||!urank.obj||!uxp.obj)return 0;for(unsigned i=0;i<count;i++)if(attached[i]==umounted.obj)return 1;return 0;}
static int ui_cleanup_needed(void){return pending_mount.obj||ui_stale_row.obj;}
static int ui_cleanup_tracked(Binding*r,Binding*p){
 if(!r->obj)return 1;
 if(cleanup_block)return 0;
 for(unsigned i=0;i<count;i++)if(attached[i]==r->obj){attached[i]=attached[--count];break;}
 *r=(Binding){0};*p=(Binding){0};return 1;
}
static int ui_bind_texts(U a,U b,int*changed){
 assert(a&&b);binds++;*changed=1;
 if(after_attach_failure&&count)return 0;
 return pass();
}
static int ui_job_values_dirty(int r){(void)r;return 1;}
static int ui_update(U xp,int fresh){(void)xp;(void)fresh;if(update_fail&&count)return 0;return pass();}
static void ui_paint(U o){(void)o;}
static unsigned restore_fail,restore_calls;
static int layout_restore_all(void){restore_calls++;return !restore_fail;}
static void layout_apply(int fresh){(void)fresh;layouts++;}
static void icon_apply(void){icons++;if(expire_on_icon)lease_lost=1;}
static int ui_fn_ok(int i){(void)i;return 1;}
static U ui_create(U pc,U cls){assert(pc&&cls);if(!pass())return 0;creates++;return ++next;}
static U ui_cdo(int i){(void)i;return 1;}
static int ui_call(int i,U o,void*p){
 assert(o);
 if(!pass())return 0;
 if(i==UF_SPAWN)((U*)p)[2]=++next;
 return 1;
}
static U ui_add(int i,U parent,U child){
 assert(parent&&child);int ok=pass();
 if(i==UF_ADDV&&(ok||side_effect_failure)){assert(count<64);attached[count++]=child;if(expire_on_attach)lease_lost=1;}
 return ok?++next:0;
}
static void str(const char*s){(void)s;}static void metric(const char*s,U x){(void)s;(void)x;}
static U GetTickCount64(void){return 1;}
static void reset(void){
 umounted=urank=uxp=pending_mount=pending_parent=ui_stale_row=ui_stale_parent=(Binding){0};
 ui_job=1;ui_result=ui_attempted=ui_rebind_requested=0;next=100;restore_fail=restore_calls=0;
 count=creates=step=fail=binds=layouts=icons=cleanup_block=after_attach_failure=side_effect_failure=owner_lost=update_fail=lease_lost=lease_expire_at=expire_on_attach=expire_on_icon=0;
}
'''
old=mock+(root/"test_ui_mount_baseline.inc").read_text()+r'''
int main(void){
 reset();ui_execute();assert(!ui_result&&count==1);urank=(Binding){0};ui_execute();
 assert(count==2&&!ui_result);
 reset();after_attach_failure=1;ui_execute();assert(!ui_result&&count==1&&layouts==1);
 puts("BASELINE NEGATIVE REPRO: partial mounted row duplicates; failed post-attach binding still reports success");
}
'''
new=mock+body+r'''
int main(void){
 reset();ui_execute();assert(!ui_result&&count==1&&layouts==1&&icons==1&&!pending_mount.obj);
 unsigned steps=step;
 for(unsigned i=1;i<=steps;i++){
  reset();fail=i;ui_execute();assert(ui_result!=0&&count<=1&&!layouts&&!icons);
  fail=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1&&!pending_mount.obj&&layouts==1);
 }
 reset();ui_execute();assert(!ui_result&&count==1);U first=umounted.obj;urank=(Binding){0};ui_execute();
 assert(!ui_result&&count==1&&umounted.obj!=first);
 reset();ui_execute();urank=(Binding){0};cleanup_block=1;unsigned c=creates;
 ui_execute();assert(ui_result==8&&count==1&&creates==c&&umounted.obj);
 cleanup_block=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1);
 reset();after_attach_failure=1;ui_execute();assert(ui_result==7&&!count&&!layouts&&!icons);
 after_attach_failure=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1);
 reset();update_fail=1;ui_execute();assert(ui_result==7&&!count&&!layouts);
 reset();after_attach_failure=cleanup_block=1;ui_execute();assert(ui_result==7&&count==1&&pending_mount.obj&&!umounted.obj);
 c=creates;ui_attempted=0;ui_execute();assert(ui_result==8&&count==1&&creates==c);
 cleanup_block=after_attach_failure=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1&&!pending_mount.obj);
 /* Vertical add may have changed the parent before failing to return a slot. */
 for(unsigned i=1;i<=steps;i++){
  reset();fail=i;side_effect_failure=1;ui_execute();
  if(pending_mount.obj&&count){fail=side_effect_failure=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1&&!pending_mount.obj);}
 }
 reset();restore_fail=1;ui_execute();assert(!ui_result&&count==1&&restore_calls==1);
 puts("PASS actual mount preserves cards while unresolved layout restoration is pending");
 printf("PASS actual ui_execute: %u single-stage failures/retries, partial mount cleanup, failed post-attach binding/update, retained rollback, ambiguous add result\n",steps);
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

lease_checks=r'''
int main(void){
 reset();lease_expire_at=1;ui_execute();
#ifdef PRIOR_LEASE
 assert(!ui_result&&count==1&&creates==2&&layouts==1);
#else
 assert(ui_result&&count==0&&creates==1&&!layouts&&!icons);
#endif
 reset();expire_on_attach=1;ui_execute();
#ifdef PRIOR_LEASE
 assert(!ui_result&&count==1&&layouts==1&&icons==1);
#else
 assert(ui_result&&count==0&&!layouts&&!icons&&!pending_mount.obj);
 expire_on_attach=lease_lost=0;ui_attempted=0;ui_execute();assert(!ui_result&&count==1);
#endif
 reset();expire_on_icon=1;ui_execute();
#ifdef PRIOR_LEASE
 assert(!ui_result&&count==1&&icons==1&&layouts==1);
 puts("BASELINE NEGATIVE REPRO: PDA mount and optional work continue after expired lease");
#else
 assert(!ui_result&&count==1&&icons==1&&!layouts);
 lease_lost=expire_on_icon=0;ui_execute();assert(!ui_result&&count==1&&layouts==1);
 puts("PASS actual PDA lease boundaries: stop new mount after expiry, cleanup attached row, preserve successful mount and defer optional layout");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_lease",(root/"test_ui_mount_lease_baseline.inc").read_text()),("lease_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+lease_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR_LEASE"] if label=="prior_lease" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

# Actual ui_create admission stages: each engine-level guard is exercised
# separately, and the success path must return the created widget.
create_source=s[s.index("static U ui_create(U pc,U cls){"):s.index("/* W_Text_C wraps")]
create_mock=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
enum{UF_CREATE};
static Binding uf[1]={{77,88,99,1,2,3}};static unsigned ui_create_fail,stage;
static int ui_fn_ok(int i){assert(i==0);return stage!=1;}
static int valid_binding(Binding b){assert(b.obj==77);return stage!=2;}
static U ui_cdo(int i){assert(i==0);return stage==3?0:50;}
static int owner_matches(U a,U b){return stage!=4&&a==b;}
static int native_process_call(U o,U f,void*p){
 if(stage==5)return 0;
 ((U*)p)[3]=60;return 1;
}
static int object_valid(U o){return o!=0&&stage!=6;}
static U q(U a){
 if(a==60+0x10)return stage==7?61:88;
 if(a==50+0x10)return 88;
 if(a==77+0x20)return 88;
 return 0;
}
'''
create_checks=r'''
int main(void){
 stage=1;assert(!ui_create(50,88)&&ui_create_fail==1);
 stage=2;assert(!ui_create(50,88)&&ui_create_fail==1);
 stage=3;assert(!ui_create(50,88)&&ui_create_fail==2);
 stage=4;assert(!ui_create(50,88)&&ui_create_fail==3);
 stage=5;assert(!ui_create(50,88)&&ui_create_fail==4);
 stage=6;assert(!ui_create(50,88)&&ui_create_fail==5);
 stage=7;assert(!ui_create(50,88)&&ui_create_fail==6);
 stage=0;assert(ui_create(50,88)==60&&ui_create_fail==0);
 puts("PASS actual ui_create admission: signature/binding, CDO, owner, native entry, returned object and class guard plus success");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"create.c";exe=Path(tmp)/"create"
 c.write_text(create_mock+create_source+create_checks)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
