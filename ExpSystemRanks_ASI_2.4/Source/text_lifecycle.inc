#include "text_abi.h"
typedef struct {const TextAbi*abi;U prop,init,destroy,setter,cdo;Binding target,method,converter;} TextLifecycle;
static int text_lifecycle_prepare(U o,U f,TextLifecycle*out){
 const TextAbi*a=layout_profile==&game_profiles[0]?&text_abis[0]:layout_profile==&game_profiles[1]?&text_abis[1]:layout_profile==&game_profiles[2]?&text_abis[2]:0;
 if(!a||!ui_fn_ok(UF_TEXT)||q(uf[UF_TEXT].obj+0xd8)!=image+a->convert||!text_abi_ok(a))return 0;
 Binding target=capture_binding(o),method=capture_binding(f),convert_binding=uf[UF_TEXT];
 U converter=convert_binding.obj,cdo=ui_cdo(UF_TEXT),ret=findprop(converter,"ReturnValue"),in=findprop(converter,"InString");
 U return_flags=0;D in_dim=0,in_size=0,in_off=0;
 if(!cdo||!text_property_ok(a,ret,16)||!rd(ret+0x38,&return_flags,8)||!(return_flags&0x400)||!(return_flags&0x80)||
    !in||!rd(in+0x30,&in_dim,4)||in_dim!=1||!rd(in+0x34,&in_size,4)||in_size!=16||!rd(in+0x44,&in_off,4)||in_off)return 0;
 if(!valid_binding(target)||!valid_binding(method)||!valid_binding(convert_binding)||
    !owner_matches(q(o+0x10),q(f+0x20))||r16(f+0xb6)!=16||r16(f+0xb8)!=65535||
    !code_page(q(f+0xd8))||!native_entry_ready(1))return 0;
 U arg=0,flags=0,next=0;
 if(!rd(f+0x50,&arg,8)||!arg||!rd(arg+0x38,&flags,8)||!rd(arg+0x18,&next,8))return 0;
 /* Native and Blueprint setter both require exactly one FText input.
    Accept const references; refuse mutable output/return parameters. */
 if(!text_property_ok(a,arg,0)||next||!(flags&0x80)||(flags&0x400)||((flags&0x100)&&!(flags&2)))return 0;
 if(!valid_binding(target)||!valid_binding(method)||!valid_binding(convert_binding))return 0;
 *out=(TextLifecycle){a,ret,image+a->init,image+a->destroy,f,cdo,target,method,convert_binding};return 1;
}
/* Recheck the same objects after conversion; a replacement at the same
   address is not authority to write to the new widget. */
static int text_lifecycle_setter_ready(TextLifecycle*l){
 if(!dispatch_followup_ready()||!valid_binding(l->target)||!valid_binding(l->method)||
    !valid_binding(l->converter)||ui_find_method(l->target.cls,"SetText")!=l->setter)return 0;
 TextLifecycle now;
 if(!text_lifecycle_prepare(l->target.obj,l->setter,&now))return 0;
 return now.abi==l->abi&&now.prop==l->prop&&now.init==l->init&&now.destroy==l->destroy&&
        now.cdo==l->cdo&&now.converter.obj==l->converter.obj&&
        valid_binding(l->target)&&valid_binding(l->method)&&valid_binding(l->converter)&&dispatch_followup_ready();
}
static int text_lifecycle_release_ok(TextLifecycle*l,UIText*p){
 if(!valid_binding(l->converter)||!valid_binding(uf[UF_TEXT])||uf[UF_TEXT].obj!=l->converter.obj||
    findprop(l->converter.obj,"ReturnValue")!=l->prop||
    !text_property_ok(l->abi,l->prop,16)||!text_abi_ok(l->abi))return 0;
 /* The property destructor performs the actual ref release. Verify the
    live FText data vtable target first; never manually adjust refcounts. */
 if(p->text[0]){
  U vt=q(p->text[0]),release=q(vt+0x10);
  if(!vt||!executable(release)||!code_page(release))return 0;
 }
 return 1;
}
