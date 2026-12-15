#!/usr/bin/env python3
"""Replay actual worker pending publication admission, with synthetic clock
and writer result. Actual writer failure/retry is covered separately by audit_runtime."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("  int context=load_player_ready();if(!context)settings_status_publish(0);"):s.index("  int force_dispatch=0;")]
helper=s[s.index("static void pending_export_retry("):s.index("static int new_player_context(void);")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
static U pending_export_next,now;
static unsigned attempts,fail,invalidations;
static int xp_have,hold,exported,player;
static unsigned settings_generation,committed_generation;
static unsigned short statepath[2]={1};
static int load_player_ready(void){return player;}
static void settings_status_publish(int v){assert(!v);invalidations++;}
static void export_state(const U*f,int ready){assert(!f&&!ready);attempts++;exported=fail?0:1;}
static void reset(void){pending_export_next=now=attempts=invalidations=fail=0;xp_have=hold=player=0;exported=0;statepath[0]=1;}
'''
checks=r'''
int main(void){
 reset();xp_have=hold=1;fail=1;export_state(0,0); /* failed pending write on context loss */
 fail=0;now=100;step();
#ifdef PRIOR
 assert(attempts==1&&exported==0); /* old ready file may remain indefinitely */
 puts("BASELINE NEGATIVE REPRO: failed pending publication never retried while XP sampling is idle");
#else
 assert(attempts==2&&exported==1);
 now=200;step();assert(attempts==2);
 reset();fail=1;
 for(unsigned i=0;i<36000;i++){now=100ULL*i;step();}
 assert(attempts==1800&&exported==0);
 fail=0;now=3600000;step();assert(attempts==1801&&exported==1);
 reset();xp_have=1;player=1;hold=0;exported=0;step();assert(!attempts); /* no pending overwrite of ready data */
 hold=1;statepath[0]=0;step();assert(!attempts);
 statepath[0]=1;step();assert(attempts==1&&exported==1);
 puts("PASS actual pending export retry: no-context recovery, 1800 attempts per 36000 persistent-failure polls, no ready overwrite");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,block in (("prior",(root/"test_pending_export_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+(helper if label=="candidate" else "")+"\nstatic void step(void){\n"+block+"\n}\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# A new settings generation requires pending publication even when XP has
# a last confirmed value and the rebase hold flag has not been raised.
generation_checks=r'''
int main(void){
 reset();xp_have=player=1;exported=2;settings_generation=1;committed_generation=0;
 fail=1;export_state(0,0);now=100;step();
#ifdef PRIOR_GENERATION
 assert(attempts==1&&exported==0);
 now=2100;step();assert(attempts==1);
 puts("BASELINE NEGATIVE REPRO: failed MCM pending write not retried until XP recalculates");
#else
 assert(attempts==2&&exported==0);
 now=200;step();assert(attempts==2);
 fail=0;now=2100;step();assert(attempts==3&&exported==1);
 now=4100;step();assert(attempts==3);
 committed_generation=settings_generation;exported=2;now=4200;step();
 assert(attempts==3&&exported==2&&!pending_export_next);
 /* A fresh dirty generation must retry independently of the rebase flag. */
 settings_generation++;exported=0;now=4300;step();
 assert(attempts==4&&exported==1);
 puts("PASS actual pending export retry for uncommitted settings generation, bounded retry and ready recovery");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_generation",(root/"test_pending_generation_baseline.inc").read_text()),("generation_candidate",helper)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+"\nstatic void step(void){\n"+body+"\n}\n"+generation_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR_GENERATION"] if label=="prior_generation" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
