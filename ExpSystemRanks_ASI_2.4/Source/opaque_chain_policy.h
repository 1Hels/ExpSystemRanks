typedef struct {unsigned off,token,target,call,rva;} OpaqueRef;
/* Correlation, not proof of semantic ownership. Reject ambiguous references. */
static int opaque_chain(const OpaqueRef*r,unsigned n,unsigned a,unsigned rare,unsigned b,unsigned bp){
 if(n>128||a<0x28||a>0x830-80||rare>0x830-80||b>0x830-80||bp>0x830-80)return 0;
 if((a|rare|b|bp)&7)return 0;
 if(rare<a||rare-a!=80||b<rare||b-rare!=88||bp<b||bp-b!=80)return 0;
 const OpaqueRef*x=0,*y=0;
 for(unsigned i=0;i<n;i++){
  if(r[i].off==a){if(x)return 0;x=r+i;}
  if(r[i].off==b){if(y)return 0;y=r+i;}
 }
 if(!x||!y||!x->call||x->call!=y->call||!x->token||y->token<=x->token||y->target<=x->target)return 0;
 unsigned delta=y->target-x->target,cd=x->rva>y->rva?x->rva-y->rva:y->rva-x->rva;
 return delta%20==0&&delta<=1024&&cd<=4096;
}
