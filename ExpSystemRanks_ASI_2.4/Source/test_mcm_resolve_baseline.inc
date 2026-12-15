static int mcm_field(U st,const char*key,D size,D stride,D*out){U p=findprop(st,key);if(!p||stride<size||d(p+0x34)!=size||d(p+0x30)!=1||d(p+0x44)>stride-size)return 0;*out=d(p+0x44);return 1;}
/* UStruct::PropertiesSize need not include final alignment padding. */
static int mcm_struct_size(U st,D stride){D sz=d(st+0x58),align=d(st+0x5c);return sz&&sz<=stride&&align&&align<=128&&!(align&(align-1))&&((sz+align-1)&~(align-1))==stride;}
static int mcm_resolve(U owner,U addr,D owner_size,const char*key,McmArray*out,int diag){
 U p=findprop(owner,key);if(!p||d(p+0x34)!=16||d(p+0x30)!=1||owner_size<16||d(p+0x44)>owner_size-16){if(diag){str("MCM_ARRAY_PROPERTY_REJECT ");str(key);str("\r\n");prop_list(owner,1,0);}return 0;}
 /* FArrayProperty::Inner=0x78, FStructProperty::Struct=0x70. */
 U inner=q(p+0x78),st=q(inner+0x70);D stride=d(inner+0x34),mo=0,io=0,vo=0;
 if(diag){str("MCM_ARRAY_METADATA ");str(key);str("\r\n");field("MCM_ARRAY_PROPERTY=",p);field("MCM_ARRAY_INNER=",inner);field("MCM_ARRAY_STRUCT=",st);metric("MCM_ARRAY_STRIDE=",stride);metric("MCM_ARRAY_STRUCT_SIZE=",d(st+0x58));metric("MCM_ARRAY_STRUCT_ALIGNMENT=",d(st+0x5c));if(object_valid(st))describe_obj(st);}
 if(!inner||stride<64||stride>2048||d(inner+0x30)!=1||!object_valid(st)||!derives(q(st+0x10),"ScriptStruct")||!mcm_struct_size(st,stride)){if(diag)str("MCM_ARRAY_INNER_LAYOUT_REJECT\r\n");return 0;}
 D offsets[3];const D sizes[3]={16,16,4};for(int i=0;i<3;i++){if(!mcm_field(st,mcm_fields[i],sizes[i],stride,&offsets[i])){if(diag){str("MCM_FIELD_REJECT ");str(mcm_fields[i]);str("\r\n");prop_list(st,1,0);}return 0;}}mo=offsets[0];io=offsets[1];vo=offsets[2];
 if((mo<io+16&&io<mo+16)||(mo<vo+4&&vo<mo+16)||(io<vo+4&&vo<io+16))return 0;
 *out=(McmArray){addr+d(p+0x44),p,inner,st,stride,mo,io,vo};if(diag){metric("MCM_MOD_OFFSET=",mo);metric("MCM_ID_OFFSET=",io);metric("MCM_VALUE_OFFSET=",vo);}return 1;
}
