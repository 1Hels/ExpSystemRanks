/* Select a unique exact Tick entry in a bounded, validated vtable range.
   Do not match arbitrary shared jump destinations. */
static int tick_unique_index(const unsigned long long *slots,unsigned count,unsigned long long entry){
 int found=-1;
 if(!entry)return -1;
 for(unsigned i=0;i<count;i++)if(slots[i]==entry){if(found>=0)return -2;found=(int)i;}
 return found;
}
