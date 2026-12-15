static U committed_pawn;static D committed_pawn_serial;
static int new_player_context(void){return committed_pawn&&load_player_ready()&&(load_pawn.obj!=committed_pawn||load_pawn.serial!=committed_pawn_serial);}
static void commit_player_context(void){if(load_player_ready()){committed_pawn=load_pawn.obj;committed_pawn_serial=load_pawn.serial;}}
