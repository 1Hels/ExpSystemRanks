static int text_property_ok(const TextAbi*a,U p,D off){
 return p&&q(p)==image+a->vt&&q(p+8)==image+a->fieldclass&&
        d(p+0x30)==1&&d(p+0x34)==16&&d(p+0x44)==off;
}
