static int layout_identity_retired(Binding box){
 if(!profile||!box.obj)return 0;
 U arr=image+profile->gobj+0x10,chunks=0,ch=0,again=0,ch2=0,obj=0,obj2=0;D num=0,nc=0,serial=0,serial2=0;
 if(!rd(arr,&chunks,8)||!chunks||!rd(arr+0x14,&num,4)||box.index>=num||
    !rd(arr+0x1c,&nc,4)||nc>1024||box.index/65536>=nc)return 0;
 U loc=chunks+8ULL*(box.index/65536);
 if(!rd(loc,&ch,8)||!ch)return 0;
 U item=ch+24ULL*(box.index%65536);
 return rd(item,&obj,8)&&rd(item+0x10,&serial,4)&&rd(arr,&again,8)&&again==chunks&&
        rd(loc,&ch2,8)&&ch2==ch&&rd(item,&obj2,8)&&obj2==obj&&rd(item+0x10,&serial2,4)&&serial2==serial&&
        (obj!=box.obj||serial!=box.serial);
}
