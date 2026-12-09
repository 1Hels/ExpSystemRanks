/* Conservative gate for partial relocation and empty reference tables. */
static unsigned esr_partial_mode(unsigned mode,int complete,int core_moved,int bp_moved,int valid){
 if(complete&&!valid)return 0;
 if(!complete&&(core_moved||bp_moved))return 0;
 return mode;
}
