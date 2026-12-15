static Binding load_pawn,load_controller;
static D load_pawn_offset;
static Binding load_candidate(Binding pc,D off){
 if(!valid_binding(pc)||off>pc.size||pc.size-off<8)return (Binding){0};
 Binding b=capture_binding(q(pc.obj+off));return ui_controller_valid(pc,b,off)?b:(Binding){0};
}
static int dispatch_same_owner(Binding a,Binding b){return a.obj==b.obj&&a.item==b.item&&a.serial==b.serial;}
/* A conflict is sticky for this selection, not a reason to fall back to a
   third hint. Check current pawn backlinks, not the cached early pawn. */
static int load_select_context(Binding *pc,Binding *pawn,D *off){
 *pc=(Binding){0};*pawn=(Binding){0};*off=0;
 if(pc_matches>1||load_early_conflict)return 0;
 Binding candidates[3]={pc_matches==1?rank_pc:(Binding){0},load_pc_hint,ui_early_pc};
 D offsets[3]={rank_pawn_offset,load_pc_offset,ui_early_pawn_offset};
 for(unsigned i=0;i<3;i++){
  Binding current=load_candidate(candidates[i],offsets[i]);
  if(!current.obj)continue;
  if(pawn->obj&&(!dispatch_same_owner(*pc,candidates[i])||!dispatch_same_owner(*pawn,current)||*off!=offsets[i])){
   *pc=(Binding){0};*pawn=(Binding){0};*off=0;return 0;
  }
  *pc=candidates[i];*pawn=current;*off=offsets[i];
 }
 return pawn->obj&&ui_controller_valid(*pc,*pawn,*off);
}
/* Both the worker's XP commit and the game-thread admission must reject
   contradictory readable hints. This is not a local-player authority proof. */
static int load_player_ready(void){
 Binding pc,pawn;D off;
 return ui_controller_valid(load_controller,load_pawn,load_pawn_offset)&&load_select_context(&pc,&pawn,&off)&&
        dispatch_same_owner(pc,load_controller)&&dispatch_same_owner(pawn,load_pawn)&&off==load_pawn_offset;
}
static U load_ui_owner(void){return load_player_ready()?load_controller.obj:0;}
static int dispatch_context_ready(void){return load_player_ready();}
static int dispatch_rank_context_ready(void){return dispatch_context_ready()&&dispatch_same_owner(rank_pc,load_controller)&&dispatch_same_owner(rank_pawn,load_pawn);}
static void load_context_poll(void){
 Binding pc,pawn;D off;
 if(!load_select_context(&pc,&pawn,&off)){pc=(Binding){0};pawn=(Binding){0};off=0;}
 int old=load_pawn.obj!=0,changed=old&&(!dispatch_same_owner(pawn,load_pawn)||!dispatch_same_owner(pc,load_controller)||off!=load_pawn_offset);
 if(changed){
  /* A previous player's observed rank and verified settings provenance
     cannot accompany a newly committed context. Keep the configured rates. */
  last_actual_rank=-1;settings_status_publish(0);
  hold_xp("player context changed or unavailable");death_binding=(DeathBinding){0};metric("XP_LOAD_CONTEXT_LOST_AT_MS=",GetTickCount64());
 }
 if(pawn.obj&&(!old||changed)){metric("XP_LOAD_CONTEXT_READY_AT_MS=",GetTickCount64());if(xp_have&&!hold)hold_xp("player context acquired");}
 load_controller=pc;load_pawn=pawn;load_pawn_offset=off;
 if(pawn.obj&&(!ui_controller_valid(ui_early_pc,ui_early_pawn,ui_early_pawn_offset))){ui_early_pc=pc;ui_early_pawn=pawn;ui_early_pawn_offset=off;}
}

