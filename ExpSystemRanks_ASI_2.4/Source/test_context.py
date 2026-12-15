#!/usr/bin/env python3
"""Replay actual context selection and admission with mocked UObject boundaries."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
s=(root/"reflection.inc").read_text()
body=s[s.index("static Binding load_pawn,load_controller;"):s.index("static Binding load_metadata_owner;")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
typedef unsigned D;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {int ready;} DeathBinding;
static DeathBinding death_binding;
static Binding rank_pc,rank_pawn,load_pc_hint,ui_early_pc,ui_early_pawn;
static D pc_matches,rank_pawn_offset,load_pc_offset,ui_early_pawn_offset;
static int load_early_conflict,xp_have,hold;
static unsigned holds,settings_invalidations;
static int last_actual_rank;
void settings_status_publish(int v){assert(!v);settings_invalidations++;}
static U links[4];
static Binding current[8];
static unsigned fault,competing_reads;
static U q(U a){
 for(unsigned i=1;i<=3;i++)if(a==i*100+16){
  if(i==2){competing_reads++;if(fault==1||(fault==2&&competing_reads==1))return 0;}
  return links[i];
 }
 return 0;
}
int rd(U a,void*out,U n){
 assert(n==8);if(a==216&&fault==1)return 0;*(U*)out=q(a);return 1;
}
int layout_identity_retired(Binding b){return b.obj==200&&fault==5;}
static Binding capture_binding(U o){if(o==600&&fault==3)return (Binding){0};for(unsigned i=0;i<8;i++)if(current[i].obj==o)return current[i];return (Binding){0};}
static int valid_binding(Binding b){Binding c=capture_binding(b.obj);return b.obj&&c.obj==b.obj&&c.item==b.item&&c.serial==b.serial;}
static int ui_controller_valid(Binding pc,Binding pawn,D off){
 return valid_binding(pc)&&valid_binding(pawn)&&off<=pc.size&&pc.size-off>=8&&q(pc.obj+off)==pawn.obj;
}
static void hold_xp(const char*s){(void)s;hold=1;holds++;}
static void metric(const char*s,U v){(void)s;(void)v;}
static U GetTickCount64(void){return 1;}
'''
check=r'''
static void reset(void){
 for(unsigned i=0;i<8;i++)current[i]=(Binding){(i+1)*100,1,(i+1)*1000,1,i,64};
 links[1]=500;links[2]=600;links[3]=700;
 rank_pc=current[0];rank_pawn=current[4];rank_pawn_offset=16;pc_matches=1;
 load_pc_hint=rank_pc;load_pc_offset=16;
 ui_early_pc=rank_pc;ui_early_pawn=rank_pawn;ui_early_pawn_offset=16;
 load_pawn=load_controller=(Binding){0};load_pawn_offset=0;
 load_early_conflict=xp_have=hold=holds=settings_invalidations=0;fault=competing_reads=0;last_actual_rank=3;death_binding.ready=1;
}
int main(void){
 reset();load_context_poll();
 assert(load_player_ready()&&dispatch_rank_context_ready()&&load_pawn.obj==500);
 xp_have=1;ui_early_pc=current[1];ui_early_pawn=current[5];
 load_context_poll();
#ifdef BASELINE
 assert(load_player_ready()&&!dispatch_context_ready());
 puts("BASELINE NEGATIVE REPRO: XP accepts controller context rejected by callback");
#else
 assert(!load_player_ready()&&!dispatch_context_ready()&&!load_pawn.obj&&holds==1&&!death_binding.ready);
 assert(!load_ui_owner());
 ui_early_pc=rank_pc;ui_early_pawn=rank_pawn;
 load_context_poll();assert(load_player_ready()&&dispatch_rank_context_ready()&&load_ui_owner()==rank_pc.obj);
 reset();load_context_poll();
 load_pc_hint=current[1];assert(!load_player_ready());
 load_context_poll();assert(!load_pawn.obj);
 reset();pc_matches=2;load_context_poll();assert(!load_player_ready());
 reset();load_early_conflict=1;load_context_poll();assert(!load_player_ready());
 reset();pc_matches=0;load_pc_hint=(Binding){0};ui_early_pawn=current[5];
 load_context_poll();assert(load_player_ready()&&load_pawn.obj==500);
 reset();load_context_poll();xp_have=1;
 links[1]=600;load_context_poll();
 assert(load_player_ready()&&load_pawn.obj==600&&holds==1&&!death_binding.ready);
 assert(!dispatch_rank_context_ready()); /* cached rank pawn not yet rebound */
 reset();load_context_poll();current[0].serial=2;
 assert(!load_player_ready());
 puts("PASS consensus across hints, conflict hold, ambiguity, recovery, stale pawn/serial and rank rejection");
#endif
 return 0;
}
'''

rank_checks=r'''
int main(void){
 reset();load_context_poll();
 assert(load_player_ready()&&last_actual_rank==3&&!settings_invalidations);
 assert(load_ui_owner()==100&&dispatch_rank_context_ready());
 xp_have=1;links[1]=600;load_context_poll();
 assert(load_player_ready()&&holds==1&&!death_binding.ready);
#ifdef PRIOR_RANK
 assert(last_actual_rank==3&&!settings_invalidations);
#else
 assert(last_actual_rank==-1&&settings_invalidations==1);
#endif
 reset();load_context_poll();xp_have=1;links[1]=0;load_context_poll();
 assert(!load_player_ready()&&holds==1);
#ifdef PRIOR_RANK
 assert(last_actual_rank==3&&!settings_invalidations);
 puts("BASELINE NEGATIVE REPRO: prior observed rank and settings verification survive direct player change/loss");
#else
 assert(last_actual_rank==-1&&settings_invalidations==1);
 links[1]=500;load_context_poll();assert(load_player_ready()&&last_actual_rank==-1);
 load_context_poll();assert(settings_invalidations==1);
 puts("PASS actual context transition: invalidate prior observed rank/settings provenance, preserve healthy and recovered context");
#endif
 return 0;
}
'''
rank_setup=check[:check.index("int main(void){")]

with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("baseline",(root/"test_context_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c")
        exe=Path(tmp)/label
        c.write_text(mock+src+check)
        flags=["-DBASELINE"] if label=="baseline" else []
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",*flags,str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    for label, src in (("prior_rank",(root/"test_context_rank_baseline.inc").read_text()),("rank_candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+src+rank_setup+rank_checks)
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",*(["-DPRIOR_RANK"] if label=="prior_rank" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

uncertainty_checks=r'''
int main(void){
 reset();load_context_poll();
 assert(load_player_ready()&&load_ui_owner()==100&&dispatch_rank_context_ready());
 for(unsigned m=1;m<=4;m++){
  reset();load_context_poll();xp_have=1;load_pc_hint=current[1];fault=m;
  if(m==4)current[1].serial++;
#ifdef PRIOR_UNCERTAINTY
  assert(load_player_ready());
#else
  assert(!load_player_ready());
  load_context_poll();assert(!load_pawn.obj&&hold&&!death_binding.ready);
  fault=0;load_pc_hint=rank_pc;load_context_poll();assert(load_player_ready());
#endif
 }
 reset();load_context_poll();load_pc_hint=current[1];load_pc_offset=65;
#ifdef PRIOR_UNCERTAINTY
 assert(load_player_ready());
#else
 assert(!load_player_ready());
#endif
 reset();load_context_poll();load_pc_hint=current[1];links[2]=0;
 assert(load_player_ready()); /* a confirmed empty Pawn is not a competing live context */
 reset();load_context_poll();load_pc_hint=current[1];current[1].serial++;fault=5;
 assert(load_player_ready()); /* confirmed retired controller permits fallback */
#ifdef PRIOR_UNCERTAINTY
 puts("BASELINE NEGATIVE REPRO: uncertain competing controller treated as absent");
#else
 puts("PASS actual context consensus: unreadable/torn/uncaptured/uncertain-retired/invalid-offset hints reject, stable null and proven retirement recover");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("prior_uncertainty",(root/"test_context_uncertainty_baseline.inc").read_text()),("uncertainty_candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+src+rank_setup+uncertainty_checks)
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",*(["-DPRIOR_UNCERTAINTY"] if label=="prior_uncertainty" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
