#!/usr/bin/env python3
"""Actual old/current UI controller selection against the same production
context consensus. Synthetic binding boundary; not a LocalPlayer ABI test."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
refl=(root/"reflection.inc").read_text()
context=refl[refl.index("static Binding load_pawn,load_controller;"):refl.index("static Binding load_metadata_owner;")]
mock=(root/"test_context.py").read_text().split("mock=r'''",1)[1].split("'''",1)[0]
setup=(root/"test_context.py").read_text().split("static void reset(void){",1)[1].split("int main(void){",1)[0]
setup="static void reset(void){"+setup
old=(root/"test_ui_owner_baseline.inc").read_text()
new=ui[ui.index("static U load_ui_owner(void);"):ui.index("static int ui_creation_ready")]
checks=r'''
int main(void){
 reset();load_context_poll();
 assert(load_player_ready()&&dispatch_rank_context_ready()&&ui_owner_controller()==100);
 ui_early_pc=current[1];ui_early_pawn=current[5];
 load_context_poll();assert(!load_player_ready()&&!dispatch_rank_context_ready());
#ifdef BASELINE
 assert(ui_owner_controller()==100);
 puts("BASELINE NEGATIVE REPRO: PDA independently admits rejected controller");
#else
 assert(!ui_owner_controller());
 ui_early_pc=rank_pc;ui_early_pawn=rank_pawn;load_context_poll();assert(ui_owner_controller()==100);
 pc_matches=2;assert(!ui_owner_controller());
 reset();load_context_poll();load_early_conflict=1;assert(!ui_owner_controller());
 reset();load_context_poll();current[0].serial++;assert(!ui_owner_controller());
 reset();load_context_poll();links[1]=600;assert(!ui_owner_controller());
 load_context_poll();assert(load_player_ready()&&!dispatch_rank_context_ready()&&ui_owner_controller()==100);
 reset();pc_matches=0;load_pc_hint=(Binding){0};load_context_poll();assert(load_player_ready()&&ui_owner_controller()==100);
 puts("PASS actual PDA owner selection shares XP context, conflicts and stale bindings rejected, valid early and rebound context retained");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,owner in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+context+owner+setup+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
