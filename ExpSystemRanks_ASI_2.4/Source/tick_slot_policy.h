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

/* Exact image-backed slots only. A changed pointer anywhere in the validated
   prefix invalidates the cache, including insertion of a second Tick slot. */
typedef struct {
 unsigned long long engine,cls,item,vt,entry,expires;
 unsigned serial,count,index;
 unsigned long long slots[256];
} TickCache;
static int tick_cache_identity(const TickCache *c,unsigned long long engine,unsigned long long cls,
 unsigned long long item,unsigned serial,unsigned long long vt,unsigned long long entry,unsigned long long now){
 return c->count&&c->count<=256&&c->index<c->count&&c->engine==engine&&c->cls==cls&&c->item==item&&
  c->serial==serial&&c->vt==vt&&c->entry==entry&&now<c->expires;
}
static int tick_cache_values(const TickCache *c,const unsigned long long *current,unsigned count){
 return count==c->count&&count&&count<=256&&c->index<count&&c->slots[c->index]==c->entry&&
  tick_clone_matches(c->slots,current,count,c->index);
}
