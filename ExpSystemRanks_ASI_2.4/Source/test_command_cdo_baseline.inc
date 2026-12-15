#include "parameter_guard.inc"
static int rank_function_ok(void){
 U f=rank_fn.obj,owner=0,p=0;unsigned short ps=0,ro=0;ParamSpan spans[8];unsigned count=0;
 return fn_matches==1&&valid_binding(rank_fn)&&rd(f+0x20,&owner,8)&&owner&&owner_matches(rank_pawn.cls,owner)&&
        function_params(f,0x400,&ps,&ro,&p)&&ps==1&&ro==0&&param_spans(p,ps,ro,spans,&count)&&
        count==1&&spans[0].off==0&&spans[0].size==1&&valid_binding(rank_fn);
}
/* Use the same console route as production 2.1, rather than unverified SetRank semantics. */
static int command_ok(void){
 U f=command_fn.obj,owner=0,cdo=0,cls=0,p=0;unsigned short ps=0,ro=0;ParamSpan spans[8];unsigned count=0;
 if(command_matches!=1||!valid_binding(command_fn)||!command_cdo||!rd(f+0x20,&owner,8)||!owner||
    !rd(owner+0x110,&cdo,8)||cdo!=command_cdo||!rd(cdo+0x10,&cls,8)||cls!=owner||
    !function_params(f,0x2400,&ps,&ro,&p)||ps!=32||ro!=65535||
    !param_spans(p,ps,ro,spans,&count)||count!=3)return 0;
 D seen=0;
 for(unsigned i=0;i<count;i++){
  D off=spans[i].off,sz=spans[i].size;
  if(off==0&&sz==8)seen|=1;else if(off==8&&sz==16)seen|=2;else if(off==24&&sz==8)seen|=4;else return 0;
 }
 return seen==7&&valid_binding(command_fn);
}
