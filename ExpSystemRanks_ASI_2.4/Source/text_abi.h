#ifndef ESR_TEXT_ABI_H
#define ESR_TEXT_ABI_H
/* Runtime FText ABI description. The production core has no known-profile
   binary bodies: dynamic discovery derives the tuple from live FProperty and
   vtable objects; tests may attach exact reference bodies explicitly. */
typedef struct {D fieldclass,vt,init,destroy,convert;const unsigned char*init_bytes,*destroy_bytes,*convert_bytes;} TextAbi;
static int text_body_equal(U a,const unsigned char*bytes,D n){
 unsigned char actual[270];if(!a||n>sizeof(actual)||!rd(a,actual,n))return 0;
 for(D i=0;i<n;i++)if(actual[i]!=bytes[i])return 0;
 return 1;
}
static int text_property_ok(const TextAbi*a,U p,D off){
 U vt=0,fc=0;D dim=0,size=0,actual_off=0;
 return p&&rd(p,&vt,8)&&vt==image+a->vt&&rd(p+8,&fc,8)&&fc==image+a->fieldclass&&
        rd(p+0x30,&dim,4)&&dim==1&&rd(p+0x34,&size,4)&&size==16&&
        rd(p+0x44,&actual_off,4)&&actual_off==off;
}
static int text_abi_ok(const TextAbi*a){
 if(!a||!code_page(image+a->init)||!code_page(image+a->destroy)||!code_page(image+a->convert))return 0;
 if(!a->init_bytes||!a->destroy_bytes||!a->convert_bytes){
  /* Universal path: lifecycle tuple was derived from live FProperty/vtable;
     confirm executable targets and stable vtable slots without version data. */
  U got_init=0,got_destroy=0;
  return rd(image+a->vt+0x160,&got_init,8)&&got_init==image+a->init&&
         rd(image+a->vt+0x148,&got_destroy,8)&&got_destroy==image+a->destroy;
 }
 return q(image+a->vt+0x148)==image+a->destroy&&q(image+a->vt+0x160)==image+a->init&&
  text_body_equal(image+a->init,a->init_bytes,270)&&text_body_equal(image+a->destroy,a->destroy_bytes,67)&&
  text_body_equal(image+a->convert,a->convert_bytes,192);
}
#endif
