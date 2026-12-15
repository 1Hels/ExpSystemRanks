#!/usr/bin/env python3
"""Actual MCM report and worker provenance policy. No runtime MCM ABI claim."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
mcm=(root/"mcm.inc").read_text()
body=next(l for l in mcm.splitlines() if l.startswith("static void mcm_report(void){"))
probe=(root/"probe.c").read_text()
state=probe[probe.index("#include \"settings_status.h\""):probe.index("static int dispatch_degraded;")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
#include "mcm_policy.inc"
typedef struct {U obj;} Binding;
static Binding mcm_manager={1};
static int mcm_job,mcm_result,exported=2;
static D mcm_candidate_values[47],settings_generation,sync_cooldown;
static U now=1000;
static int valid_binding(Binding b){return b.obj!=0;}
static U GetTickCount64(void){return now;}
static void str(const char*s){(void)s;}
static void dec(U x){(void)x;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void export_state(const U*f,int r){(void)f;(void)r;exported=1;}
'''
old=mock+(root/"test_mcm_status_baseline.inc").read_text()+r'''
int main(void){
 memcpy(mcm_candidate_values,rates,sizeof(rates));mcm_candidate_values[0]=91;
 mcm_job=mcm_result=1;mcm_manager.obj=0;mcm_report();
 assert(rates[0]==91&&settings_generation==1);
 puts("BASELINE NEGATIVE REPRO: MCM report applies completed result after its owner binding is lost");
}
'''
new=mock+state+body+r'''
static void complete(int ok){mcm_job=1;mcm_result=ok;mcm_report();}
int main(void){
 assert(!strcmp(settings_source_name(&settings_status),"defaults_unverified"));
 memcpy(mcm_candidate_values,rates,sizeof(rates));D original=rates[0];
 mcm_candidate_values[0]=91;mcm_manager.obj=0;complete(1);
 assert(rates[0]==original&&!settings_generation&&!settings_status.ever);
 mcm_manager.obj=1;complete(1);
 assert(rates[0]==91&&settings_generation==1&&settings_status.source==SETTINGS_VERIFIED_MCM);
 exported=2;complete(0);assert(exported==0&&rates[0]==91&&settings_status.source==SETTINGS_LAST_VERIFIED);
 exported=2;now=3000;complete(1);assert(exported==0&&settings_generation==1&&settings_status.verified_at==3000);
 exported=2;settings_status_tick(14999);assert(exported==2);settings_status_tick(15000);
 assert(exported==0&&settings_status.source==SETTINGS_LAST_VERIFIED&&rates[0]==91);
 now=16000;complete(1);assert(settings_status.source==SETTINGS_VERIFIED_MCM);
 settings_status_publish(0);assert(settings_status.source==SETTINGS_LAST_VERIFIED);
 puts("PASS actual MCM report: stale owner refused, default/verified/last-known provenance, unchanged verification, expiry, no rate loss");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
