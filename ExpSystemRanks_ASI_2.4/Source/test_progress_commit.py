#!/usr/bin/env python3
"""Actual old/current progression and player-commit helper with simulated
context loss at the final validation. Reuse the independent writer mock;
no atomic snapshot or actual engine lifetime claim."""
import ast,re
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
repo=root.parent.parent
s=(root/"probe.c").read_text()
refl=(root/"reflection.inc").read_text()
audit=ast.parse((repo/"quality"/"audit_runtime.py").read_text())
def literal(name):
 for node in audit.body:
  if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id==name for t in node.targets) and isinstance(node.value,ast.Constant):
   return ast.literal_eval(node.value)
 raise RuntimeError(name)
def section(a,b):
 i=s.index(a);return s[i:s.index(b,i)]
def line(a):
 rows=[m.start() for m in re.finditer(r"^"+re.escape(a)+r"[^\n]*\{",s,re.M)]
 if len(rows)!=1: raise RuntimeError(f"anchor {a}: {len(rows)}")
 i=rows[0];start=s.index("{",i);depth=1
 for j in range(start+1,len(s)):
  if s[j]=="{":depth+=1
  elif s[j]=="}":
   depth-=1
   if not depth:return s[i:j+1]
 raise RuntimeError(a)
mock=literal("base")+literal("progression_mock")
mock=mock.replace("/* ACTUAL_EXPORT_INSERT */",'#include "rank_policy.inc"\n'+section("typedef struct {H file;int failed;} StateWriter;","static const char* xp_wait_reason;"))
mock=mock.replace("static int load_player_ready(void){return valid_context;}","static unsigned context_reads,fail_final_context;static Binding load_pawn={500,1,2,7,0,64};static int load_player_ready(void){context_reads++;return valid_context&&!(fail_final_context&&context_reads>=3);}")
mock=mock.replace("static int new_player_context(void){return new_context;}\nstatic int commit_player_context(void){return 1;}","/* CONTEXT_INSERT */")
assert "/* CONTEXT_INSERT */" in mock
mock=mock.replace('static void str(const char*s){(void)s;if(logf!=(H)1)log_isolation=1;}','static unsigned stable_logs;static void str(const char*s){if(!strcmp(s,"XP_STABLE_COMMIT\\r\\n"))stable_logs++;if(logf!=(H)1)log_isolation=1;}')
assert "static unsigned stable_logs;" in mock
policy="\n".join([line("static int eq("),line("static int prefix("),line("static int suffix("),line("static D mutant_reward("),'#include "named_catalog.inc"',line("static D npc_reward("),'#include "xp_gate.inc"'])
checks=r'''
static void sample(void){
 U g[14]={0},counts[18]={0};g[1]=2;g[10]=2;g[8]=1;g[9]=1;g[12]=1;g[11]=2;g[3]=5000;
 for(D i=0;i<18;i++)ids[i]=100+i;counts[3]=1;keys[0]=ids[3];keys[1]=999;vals[0]=vals[1]=1;
 context_reads=0;progression(bound,g,counts,2);
}
int main(void){
 for(int i=0;i<3;i++)sample();assert(!xp_have&&pending_count==3);
 fail_final_context=1;sample();
#ifdef PRIOR
 assert(xp_have&&!hold&&lastxp==615&&exported==2&&!committed_pawn&&stable_logs==1);
 puts("BASELINE NEGATIVE REPRO: XP published before final context check fails");
#else
 assert(!xp_have&&hold&&!lastxp&&exported==1&&!committed_pawn&&!pending_count&&!stable_logs);
 fail_final_context=0;
 for(int i=0;i<3;i++)sample();assert(!xp_have&&pending_count==3);
 sample();assert(xp_have&&!hold&&lastxp==615&&exported==2&&committed_pawn==500&&committed_pawn_serial==7&&stable_logs==1);
 artifact_count=3;fail_final_context=1;sample();
 assert(hold&&lastxp==615&&exported==1&&committed_pawn==500);
 fail_final_context=0;for(int i=0;i<4;i++)sample();
 assert(!hold&&lastxp==675&&exported==2&&stable_logs==2);
 puts("PASS actual XP commit final context gate: reject before publication, retain old XP, four-frame recovery");
#endif
 return 0;
}
'''
current=section("static void progression(U o,",'#include "analytics_layout_policy.h"')
context=refl[refl.index("static U committed_pawn;"):]
with tempfile.TemporaryDirectory() as tmp:
 for label,progress,ctx in (("prior",(root/"test_progress_commit_baseline.inc").read_text(),(root/"test_player_commit_baseline.inc").read_text()),("candidate",current,context)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  actual_policy=policy.replace('#include "xp_gate.inc"', (root/"test_progress_gate_baseline.inc").read_text()) if label=="prior" else policy
  c.write_text(mock.replace("/* CONTEXT_INSERT */",ctx)+actual_policy+"\n"+progress+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

continuity_checks=checks[:checks.index("int main(void){")]+r'''
static void three(void){for(int i=0;i<3;i++)sample();assert(pending_count==3);}
static void verify_reset(void){
 sample();
#ifdef PRIOR_CONTINUITY
 assert(!hold&&!pending_count&&exported==2);
#else
 assert(hold&&pending_count==1&&exported==1);
 for(int i=0;i<3;i++)sample();
 assert(!hold&&!pending_count&&exported==2);
#endif
}
int main(void){
 /* Identical XP but a new settings generation. */
 hold_xp("test pending");three();settings_generation++;verify_reset();
 assert(lastxp==615);
 /* A changed campaign ID with identical deaths and XP. */
 rates[39]=100;settings_generation++;deaths=1;death_binding.sample.id[0]=1;
 hold_xp("test campaign");three();death_binding.sample.id[0]=2;verify_reset();
 assert(lastxp==515&&last_death_id[0]==2);
 /* Two different penalties are both clamped to zero XP. */
 rates[39]=1000;settings_generation++;hold_xp("test clamp");three();
 deaths=2;verify_reset();assert(lastxp==0&&last_death_total==2000);
 /* Death penalty disabled: changing unused identity does not restart. */
 rates[39]=0;settings_generation++;hold_xp("test disabled");three();
 death_binding.sample.id[0]=3;sample();assert(!hold&&lastxp==615);
#ifdef PRIOR_CONTINUITY
 puts("BASELINE NEGATIVE REPRO: four-frame confirmation spans settings/campaign/penalty changes with equal XP");
#else
 puts("PASS actual XP confirmation provenance: settings/campaign/clamped penalty restart four frames, disabled death identity ignored");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,progress in (("prior_continuity",(root/"test_progress_continuity_baseline.inc").read_text()),("continuity",current)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock.replace("/* CONTEXT_INSERT */",context)+policy+"\n"+progress+continuity_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_CONTINUITY"] if label=="prior_continuity" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

campaign_checks=checks[:checks.index("int main(void){")]+r'''
int main(void){
 rates[39]=100;deaths=1;death_binding.sample.id[0]=1;
 for(int i=0;i<4;i++)sample();
 assert(xp_have&&!hold&&lastxp==515&&last_death_id[0]==1);
 death_binding.sample.id[0]=2;sample();
#ifdef PRIOR_CAMPAIGN
 assert(!hold&&last_death_id[0]==2&&exported==2);
#else
 assert(hold&&pending_count==1&&lastxp==515&&last_death_id[0]==1&&exported==1);
 for(int i=0;i<2;i++)sample();assert(hold&&pending_count==3);
 sample();assert(!hold&&last_death_id[0]==2&&exported==2);
#endif
 /* Normal gain on the same selected campaign is still immediate. */
 artifact_count=3;sample();assert(!hold&&lastxp==575&&exported==2);
 /* A lower death count in a different campaign may increase XP. */
 death_binding.sample.id[0]=3;deaths=0;sample();
#ifdef PRIOR_CAMPAIGN
 assert(!hold&&lastxp==675&&last_death_id[0]==3);
 puts("BASELINE NEGATIVE REPRO: selected campaign change commits immediately at equal or increasing XP");
#else
 assert(hold&&lastxp==575&&last_death_id[0]==2&&pending_count==1);
 for(int i=0;i<3;i++)sample();
 assert(!hold&&lastxp==675&&last_death_id[0]==3);
 puts("PASS actual selected campaign transition: equal/increasing XP requires fresh confirmation; same campaign gain immediate");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,progress in (("prior_campaign",(root/"test_progress_campaign_baseline.inc").read_text()),("campaign",current)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock.replace("/* CONTEXT_INSERT */",context)+policy+"\n"+progress+campaign_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_CAMPAIGN"] if label=="prior_campaign" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
