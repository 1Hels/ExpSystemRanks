static Binding load_pawn,load_controller;
static D load_pawn_offset;
static Binding load_candidate(Binding pc,D off){
 if(!valid_binding(pc)||off>pc.size||pc.size-off<8)return (Binding){0};
 Binding b=capture_binding(q(pc.obj+off));return ui_controller_valid(pc,b,off)?b:(Binding){0};
}
static int load_player_ready(void){return ui_controller_valid(load_controller,load_pawn,load_pawn_offset);}
/* Recheck worker-selected context against all currently readable hints on
   the claimed callback. This is not a new local-player authority resolver. */
static int dispatch_same_owner(Binding a,Binding b){return a.obj==b.obj&&a.item==b.item&&a.serial==b.serial;}
static int dispatch_context_ready(void){
 if(!load_player_ready())return 0;
 Binding p=pc_matches==1?load_candidate(rank_pc,rank_pawn_offset):(Binding){0};
 if(p.obj&&(!dispatch_same_owner(rank_pc,load_controller)||!dispatch_same_owner(p,load_pawn)))return 0;
 p=load_candidate(load_pc_hint,load_pc_offset);
 if(p.obj&&(!dispatch_same_owner(load_pc_hint,load_controller)||!dispatch_same_owner(p,load_pawn)))return 0;
 p=load_candidate(ui_early_pc,ui_early_pawn_offset);
 if(p.obj&&(!dispatch_same_owner(ui_early_pc,load_controller)||!dispatch_same_owner(p,load_pawn)))return 0;
 return 1;
}
static int dispatch_rank_context_ready(void){return dispatch_context_ready()&&dispatch_same_owner(rank_pc,load_controller)&&dispatch_same_owner(rank_pawn,load_pawn);}
static void load_context_poll(void){
 Binding pc={0},pawn={0};D off=0;
 if(pc_matches==1){pawn=load_candidate(rank_pc,rank_pawn_offset);if(pawn.obj){pc=rank_pc;off=rank_pawn_offset;}}
 Binding alt=load_candidate(load_pc_hint,load_pc_offset);
 if(alt.obj&&(!pawn.obj||(pc.obj==load_pc_hint.obj&&pc.serial==load_pc_hint.serial))){pc=load_pc_hint;pawn=alt;off=load_pc_offset;}
 else if(alt.obj&&pawn.obj&&(pc.obj!=load_pc_hint.obj||pc.serial!=load_pc_hint.serial)){pc=(Binding){0};pawn=(Binding){0};off=0;}
 else if(!pawn.obj&&ui_controller_valid(ui_early_pc,ui_early_pawn,ui_early_pawn_offset)){pc=ui_early_pc;pawn=ui_early_pawn;off=ui_early_pawn_offset;}
 int old=load_pawn.obj!=0,changed=old&&(pawn.obj!=load_pawn.obj||pawn.serial!=load_pawn.serial);
 if(changed){hold_xp("player context changed or unavailable");death_binding=(DeathBinding){0};metric("XP_LOAD_CONTEXT_LOST_AT_MS=",GetTickCount64());}
 if(pawn.obj&&(!old||changed)){metric("XP_LOAD_CONTEXT_READY_AT_MS=",GetTickCount64());if(xp_have&&!hold)hold_xp("player context acquired");}
 load_controller=pc;load_pawn=pawn;load_pawn_offset=off;
 if(pawn.obj&&(!ui_controller_valid(ui_early_pc,ui_early_pawn,ui_early_pawn_offset))){ui_early_pc=pc;ui_early_pawn=pawn;ui_early_pawn_offset=off;}
}
