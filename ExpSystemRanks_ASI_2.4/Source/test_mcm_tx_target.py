#!/usr/bin/env python3
"""Exercise actual prior/current migration and rollback orchestration.
Native copy/identity and reflection resolution boundaries are synthetic."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static Binding mcm_tx_save_owner;"):s.index("/* Validate each temporary\u0027s reflected owner")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {U data;D num,cap;} McmHeader;
typedef struct {U addr,prop,inner,st;D stride,mo,io,vo;} McmArray;
typedef struct {D old;} McmSample;
typedef struct {McmArray a;McmSample before;McmHeader backup,clean,probe;int have_backup,have_clean,have_probe,attempted;} McmTx;
#define __try if(1)
#define __except(x) else
static McmTx mcm_tx[3];
static McmHeader mcm_defaults_backup;
static McmArray mcm_defaults,current[4];
static int mcm_defaults_ready;
static Binding mcm_manager,mcm_subsystem,mcm_actor,mcm_clean_manager,mcm_clean_sub,mcm_clean_actor,storage;
static unsigned mcm_matches=1,mcm_sub_matches=1,mcm_actor_matches=1;
static unsigned mode,visible,actor_lost,live_writes,rollback_writes,order[3],clones,lease_lost;
static int dispatch_followup_ready(void){return !lease_lost;}
static U next_data;
static int valid_binding(Binding b){return b.obj&&!(actor_lost&&b.obj==300);}
static int mcm_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static int mcm_same_layout(McmArray a,McmArray b){return a.st==b.st&&a.stride==b.stride&&a.mo==b.mo&&a.io==b.io&&a.vo==b.vo;}
static int mcm_resolve(U cls,U addr,D size,const char*k,McmArray*out,int diag){
 (void)cls;(void)addr;(void)size;(void)diag;
 *out=current[!strcmp(k,"AllSettings")?0:!strcmp(k,"PendingSettings")?1:3];return 1;
}
static int mcm_save_array(McmArray*out,int diag,Binding*owner){(void)diag;*out=current[2];*owner=storage;return 1;}
static int mcm_hidden(void){return !visible;}
static int mcm_scan(McmArray a,McmSample*s,int diag){(void)a;(void)diag;s->old=1;return 1;}
static int mcm_legacy_safe(const McmSample*s){return s->old==1;}
static McmArray mcm_at(McmArray a,U addr){a.addr=addr;return a;}
static int mcm_clone(McmArray a,McmHeader*out,int*ready){(void)a;clones++;*out=(McmHeader){++next_data,1,1};*ready=1;if(mode==12)lease_lost=1;return 1;}
static int mcm_compact(McmTx*t){(void)t;return 1;}
static int mcm_verify_retained(McmTx*t){(void)t;return 1;}
static int mcm_ident(U p,U a,U b){(void)p;(void)a;(void)b;return 1;}
static int mcm_independent_strings(McmArray a,McmHeader b,McmHeader c){(void)a;(void)b;(void)c;return 1;}
static int mcm_copy(U p,U dst,U src){
 (void)p;
 for(int i=0;i<3;i++)if(dst==mcm_tx[i].a.addr){
  if(src==(U)&mcm_tx[i].clean){
   live_writes++;
   if(live_writes==1){
    if(mode==1)visible=1;
    if(mode==2)mcm_manager.serial++;
    if(mode==3)storage.serial++;
    if(mode==4)current[1].addr++;
    if(mode==5)actor_lost=1;
    if(mode==6)current[0].prop++;
    if(mode==7)return 0;
    if(mode==13)lease_lost=1;
   }
   if(live_writes==3&&mode==9)current[0].prop++;
   if(live_writes==3&&mode==10)visible=1;
   if(live_writes==3&&mode==14)lease_lost=1;
   return 1;
  }
  assert(src==(U)&mcm_tx[i].backup);
  assert(rollback_writes<3);order[rollback_writes++]=i;
  if(mode==8)current[i].prop++;
  if(mode==11&&rollback_writes==3)current[2].prop++;
  return 1;
 }
 return 1;
}
static void metric(const char*s,U v){(void)s;(void)v;}
'''
setup=r'''
static void reset(void){
 memset(mcm_tx,0,sizeof(mcm_tx));mcm_defaults_ready=0;
 mcm_manager=(Binding){100,1,1000,1,1,128};mcm_subsystem=(Binding){200,2,2000,1,2,128};mcm_actor=(Binding){300,3,3000,1,3,128};
 mcm_clean_manager=mcm_manager;mcm_clean_sub=mcm_subsystem;mcm_clean_actor=mcm_actor;
 storage=(Binding){400,4,4000,1,4,128};
 #ifndef BASELINE
 mcm_tx_save_owner=storage;
 #endif
 for(int i=0;i<4;i++){current[i]=(McmArray){10000+1000*i,100+i,200+i,300,64,0,16,32};if(i<3){mcm_tx[i].a=current[i];mcm_tx[i].before.old=1;}}
 mcm_defaults=current[3];
 mcm_matches=mcm_sub_matches=mcm_actor_matches=1;
 mode=visible=actor_lost=live_writes=rollback_writes=clones=lease_lost=0;next_data=100000;
}
int main(void){
 reset();assert(mcm_tx_apply()&&live_writes==3);assert(mcm_rollback()&&rollback_writes==3&&order[0]==2&&order[1]==1&&order[2]==0);
#ifdef VISIBILITY_BASELINE
 reset();mode=1;assert(mcm_tx_apply()&&live_writes==3&&visible);
 puts("BASELINE NEGATIVE REPRO: opening MCM during first live copy does not stop remaining copies");
#elif defined(BASELINE)
 reset();mode=2;assert(mcm_tx_apply()&&live_writes==3);assert(mcm_rollback()&&rollback_writes==3);
 puts("BASELINE NEGATIVE REPRO: previous migration and rollback accept changed owner identity");
#else
 reset();mode=1;assert(!mcm_tx_apply()&&live_writes==1);assert(mcm_rollback()&&rollback_writes==1&&order[0]==0&&mcm_tx_releasable());
 reset();mode=2;assert(!mcm_tx_apply()&&live_writes==1);assert(!mcm_rollback()&&!rollback_writes&&!mcm_tx_releasable());
 reset();mode=3;assert(!mcm_tx_apply()&&live_writes==2);assert(mcm_rollback()&&rollback_writes==2&&order[0]==1&&order[1]==0&&!mcm_tx_releasable());
 reset();mode=4;assert(!mcm_tx_apply()&&live_writes==1);assert(mcm_rollback()&&rollback_writes==1&&!mcm_tx_releasable());
 reset();mode=5;assert(!mcm_tx_apply()&&live_writes==1);assert(mcm_rollback()&&rollback_writes==1&&mcm_tx_releasable());
 reset();mode=6;assert(!mcm_tx_apply()&&live_writes==1);assert(!mcm_rollback()&&!rollback_writes&&!mcm_tx_releasable());
 reset();mode=7;assert(!mcm_tx_apply()&&live_writes==1);assert(mcm_rollback()&&rollback_writes==1);
 reset();assert(mcm_tx_apply());mode=8;assert(!mcm_rollback()&&rollback_writes==3&&!mcm_tx_releasable());
 reset();mode=9;assert(!mcm_tx_apply()&&live_writes==3);assert(!mcm_rollback()&&rollback_writes==2&&!mcm_tx_releasable());
 reset();mode=10;assert(!mcm_tx_apply()&&live_writes==3);assert(mcm_rollback()&&rollback_writes==3);
 reset();assert(mcm_tx_apply());mode=11;assert(!mcm_rollback()&&rollback_writes==3&&!mcm_tx_releasable());
 reset();current[2].inner++;assert(!mcm_tx_apply()&&!live_writes&&!clones);
 reset();assert(mcm_tx_target_valid(2));storage.serial++;assert(!mcm_tx_target_valid(2));
 reset();current[3].vo++;assert(!mcm_tx_apply()&&!live_writes&&!clones);
 reset();assert(!mcm_tx_target_valid(-1)&&!mcm_tx_target_valid(3));
 puts("PASS actual migration/rollback orchestration: visibility and identity changes, exact target re-resolution, reverse rollback, partial copy and scratch quarantine");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source,flags in (
        ("visibility-baseline",(root/"test_mcm_tx_visibility_baseline.inc").read_text(),["-DBASELINE","-DVISIBILITY_BASELINE"]),
        ("target-baseline",(root/"test_mcm_tx_target_baseline.inc").read_text(),["-DBASELINE"]),
        ("candidate",body,[]),
    ):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+setup)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*flags,str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

lease_checks=setup[:setup.index("int main(void){")]+r'''
int main(void){
 for(unsigned m=12;m<=14;m++){
  reset();mode=m;
#ifdef PRIOR_LEASE
  assert(mcm_tx_apply()&&live_writes==3&&lease_lost);
  assert(mcm_rollback()&&rollback_writes==3);
#else
  assert(!mcm_tx_apply()&&lease_lost&&live_writes==(m==12?0:m==13?1:3));
  assert(mcm_rollback()&&rollback_writes==live_writes&&mcm_tx_releasable());
  for(unsigned i=0;i<rollback_writes;i++)assert(order[i]==live_writes-i-1);
#endif
 }
 reset();assert(mcm_tx_apply()&&live_writes==3);
#ifdef PRIOR_LEASE
 puts("BASELINE NEGATIVE REPRO: MCM live copies continue after expired lease during preparation or mutation");
#else
 puts("PASS actual MCM lease boundary: no new live mutation after expiry, verified reverse rollback remains allowed, healthy transaction preserved");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("prior_lease",(root/"test_mcm_tx_lease_baseline.inc").read_text()),("lease_candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+lease_checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR_LEASE"] if label=="prior_lease" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
