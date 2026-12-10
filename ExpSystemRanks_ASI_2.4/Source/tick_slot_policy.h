/* Select a unique exact Tick entry in a bounded, validated vtable range.
   Do not match arbitrary shared jump destinations. */
static int tick_unique_index(const unsigned long long *slots,unsigned count,unsigned long long entry){
 int found=-1;
 if(!entry)return -1;
 for(unsigned i=0;i<count;i++)if(slots[i]==entry){if(found>=0)return -2;found=(int)i;}
 return found;
}

/* A heap copy is trusted only if every slot in the canonical range matches. */
static int tick_clone_matches(const unsigned long long *reference,const unsigned long long *copy,unsigned count,unsigned tick){
 if(!count||tick>=count||!reference[tick])return 0;
 for(unsigned i=0;i<count;i++)if(reference[i]!=copy[i])return 0;
 return 1;
}
