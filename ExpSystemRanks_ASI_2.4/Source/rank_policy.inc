/* Eight ESR tiers mapped to the four vanilla engine tiers. */
static D rank_for_xp(U xp){D t=1;while(t<8&&xp>=thresholds[t])t++;return (t-1)/2;}
static int rank_needs_command(int current,D target){return current>=0&&current<=3&&target<=3&&(D)current!=target;}
