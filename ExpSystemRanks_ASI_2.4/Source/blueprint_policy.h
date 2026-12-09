/* Strict set containment, not size alone, identifies the acquired blueprint
   candidate relative to its catalog. Equal and empty sets are ambiguous. */
static int bp_subset(const unsigned *small,unsigned n,const unsigned *large,unsigned m){
 if(!n||n>=m||m>4096)return 0;
 for(unsigned i=0;i<n;i++){
  unsigned found=0;
  for(unsigned j=0;j<m;j++)if(small[i]==large[j])found++;
  if(found!=1)return 0;
  for(unsigned j=0;j<i;j++)if(small[i]==small[j])return 0;
 }
 return 1;
}
static int bp_offset_valid(unsigned off,unsigned size){
 return off>=0x28&&!(off&7)&&off<=size&&size-off>=80;
}
