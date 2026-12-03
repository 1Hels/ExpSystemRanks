static int confirm_xp(U xp,U kills){
 if(xp_have&&kills==0&&lastkills>0&&!new_player_context()){hold_xp("empty world");return 0;}
 if(!xp_have||hold||xp<lastxp||kills<lastkills){if(!hold){hold_xp("stable rebase");}if(pending_count&&pending_xp==xp&&pending_kills==kills)pending_count++;else {pending_xp=xp;pending_kills=kills;pending_count=1;}if(pending_count<4)return 0;str("XP_STABLE_COMMIT\r\n");hold=0;pending_count=0;}return 1;
}
