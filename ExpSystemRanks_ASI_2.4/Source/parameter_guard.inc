/* Native UFunction parameter admission. Distinguish zero from failed reads,
   reject extra/duplicate/overlapping spans and wrong return identity.
   This validates the reflected stack layout, not arbitrary property ABI. */
typedef struct {D off,size;U flags;} ParamSpan;
static int function_params(U f,D expected_flags,unsigned short *size,unsigned short *ret,U *first){
 D flags=0;U entry=0;
 return f&&rd(f+0xb0,&flags,4)&&(flags&expected_flags)==expected_flags&&
        rd(f+0xb6,size,2)&&rd(f+0xb8,ret,2)&&rd(f+0x50,first,8)&&
        rd(f+0xd8,&entry,8)&&code_page(entry);
}
static int param_spans(U p,D size,D ret,ParamSpan spans[8],unsigned *count){
 unsigned n=0,returns=0;
 while(p){
  D dim=0,off=0,sz=0;U flags=0,next=0;
  if(n==8||!rd(p+0x30,&dim,4)||!rd(p+0x34,&sz,4)||!rd(p+0x38,&flags,8)||
     !rd(p+0x44,&off,4)||!rd(p+0x18,&next,8)||dim!=1||!sz||
     off>size||sz>size-off||!(flags&0x80)||next==p)return 0;
  for(unsigned i=0;i<n;i++)if(off<spans[i].off+spans[i].size&&spans[i].off<off+sz)return 0;
  if(flags&0x400){if(ret==65535||off!=ret||++returns!=1)return 0;}
  spans[n++]=(ParamSpan){off,sz,flags};p=next;
 }
 if(returns!=(ret!=65535))return 0;
 *count=n;return 1;
}
