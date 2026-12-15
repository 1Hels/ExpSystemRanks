static int valid_binding(Binding b){
 /* A cached item can remain readable after registry storage is replaced.
    Re-resolve the current chunk and reject failed reads (including zero
    serial/index fields). Do not require nonzero serial without ABI evidence. */
 if(!profile||!b.obj||!b.cls||!b.item||!b.size)return 0;
 U arr=image+profile->gobj+0x10,chunks=0,ch=0,obj=0,cls=0,chunks2=0,ch2=0;
 D num=0,nc=0,serial=0,index=0,size=0,flags=0;
 if(!rd(arr,&chunks,8)||!chunks||!rd(arr+0x14,&num,4)||b.index>=num||!rd(arr+0x1c,&nc,4)||nc>1024||b.index/65536>=nc)return 0;
 U loc=chunks+8ULL*(b.index/65536);
 if(!rd(loc,&ch,8)||!ch||ch+24ULL*(b.index%65536)!=b.item)return 0;
 if(!rd(b.item,&obj,8)||obj!=b.obj||!rd(b.item+0x10,&serial,4)||serial!=b.serial||
    !rd(b.obj+0xc,&index,4)||index!=b.index||!rd(b.obj+0x10,&cls,8)||cls!=b.cls||
    !rd(b.cls+0x58,&size,4)||size!=b.size||!rd(b.obj+8,&flags,4)||(flags&0x30))return 0;
 return rd(arr,&chunks2,8)&&chunks2==chunks&&rd(loc,&ch2,8)&&ch2==ch&&
        rd(b.item,&obj,8)&&obj==b.obj&&rd(b.item+0x10,&serial,4)&&serial==b.serial;
}
