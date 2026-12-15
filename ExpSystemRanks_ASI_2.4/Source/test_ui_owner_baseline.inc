static U ui_owner_controller(void){
 if(pc_matches==1&&ui_controller_valid(rank_pc,rank_pawn,rank_pawn_offset))return rank_pc.obj;
 return ui_controller_valid(ui_early_pc,ui_early_pawn,ui_early_pawn_offset)?ui_early_pc.obj:0;
}
