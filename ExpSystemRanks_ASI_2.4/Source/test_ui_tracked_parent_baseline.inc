static int ui_tracked_parent(Binding row,U*out){
 if(!valid_binding(row))return 0;
 U prop=findprop(row.cls,"Slot"),slot=0;
 if(!prop||d(prop+0x34)!=8||d(prop+0x30)!=1||row.size<8||d(prop+0x44)>row.size-8||!rd(row.obj+d(prop+0x44),&slot,8)||!valid_binding(row))return 0;
 if(!slot){*out=0;return 1;}
 Binding sb=capture_binding(slot);
 if(!sb.obj||!valid_binding(sb))return 0;
 prop=findprop(sb.cls,"Parent");
 U parent=0;
 if(!prop||d(prop+0x34)!=8||d(prop+0x30)!=1||sb.size<8||d(prop+0x44)>sb.size-8||!rd(slot+d(prop+0x44),&parent,8)||!valid_binding(sb)||!valid_binding(row))return 0;
 U again=0;prop=findprop(row.cls,"Slot");
 if(!prop||d(prop+0x34)!=8||d(prop+0x30)!=1||d(prop+0x44)>row.size-8||!rd(row.obj+d(prop+0x44),&again,8)||again!=slot)return 0;
 *out=parent;return 1;
}
