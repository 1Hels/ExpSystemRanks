#include "text_abi.h"
typedef struct {const TextAbi*abi;U prop,init,destroy,setter,cdo;} TextLifecycle;
static int text_lifecycle_prepare(U o,U f,TextLifecycle*out){
 const TextAbi*a=layout_profile==&game_profiles[0]?&text_abis[0]:layout_profile==&game_profiles[1]?&text_abis[1]:0;
 if(!a||!ui_fn_ok(UF_TEXT)||q(uf[UF_TEXT].obj+0xd8)!=image+a->convert||!text_abi_ok(a))return 0;
 U converter=uf[UF_TEXT].obj,cdo=ui_cdo(UF_TEXT),ret=findprop(converter,"ReturnValue"),in=findprop(converter,"InString");
 U return_flags=0;D in_dim=0,in_size=0,in_off=0;
 if(!cdo||!text_property_ok(a,ret,16)||!rd(ret+0x38,&return_flags,8)||!(return_flags&0x400)||!(return_flags&0x80)||
    !in||!rd(in+0x30,&in_dim,4)||in_dim!=1||!rd(in+0x34,&in_size,4)||in_size!=16||!rd(in+0x44,&in_off,4)||in_off)return 0;
 if(!valid_binding(capture_binding(o))||!valid_binding(capture_binding(f))||
    !owner_matches(q(o+0x10),q(f+0x20))||r16(f+0xb6)!=16||r16(f+0xb8)!=65535||
    !code_page(q(f+0xd8))||!native_entry_ready(1))return 0;
 U arg=0,flags=0,next=0;
 if(!rd(f+0x50,&arg,8)||!arg||!rd(arg+0x38,&flags,8)||!rd(arg+0x18,&next,8))return 0;
 /* Native and Blueprint setter both require exactly one FText input.
    Accept const references; refuse mutable output/return parameters. */
 if(!text_property_ok(a,arg,0)||next||!(flags&0x80)||(flags&0x400)||((flags&0x100)&&!(flags&2)))return 0;
 *out=(TextLifecycle){a,ret,image+a->init,image+a->destroy,f,cdo};return 1;
}
static int text_lifecycle_release_ok(TextLifecycle*l,UIText*p){
 if(!valid_binding(uf[UF_TEXT])||findprop(uf[UF_TEXT].obj,"ReturnValue")!=l->prop||
    !text_property_ok(l->abi,l->prop,16)||!text_abi_ok(l->abi))return 0;
 /* The property destructor performs the actual ref release. Verify the
    live FText data vtable target first; never manually adjust refcounts. */
 if(p->text[0]){
  U vt=q(p->text[0]),release=q(vt+0x10);
  if(!vt||!executable(release)||!code_page(release))return 0;
 }
 return 1;
}
