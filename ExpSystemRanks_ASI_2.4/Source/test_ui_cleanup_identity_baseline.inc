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
static int ui_cleanup_tracked(Binding*row,Binding*parent){
 if(!row->obj||!valid_binding(*row)){*row=(Binding){0};*parent=(Binding){0};return 1;}
 U actual=0;
 if(!ui_tracked_parent(*row,&actual))return 0;
 if(actual){
  if(actual!=parent->obj||!valid_binding(*parent))return 0;
  U rm[2]={row->obj,0};
  /* The return value alone cannot prove that the relationship changed. */
  ui_call(UF_REMOVE,parent->obj,rm);
  if(!valid_binding(*row)||!ui_tracked_parent(*row,&actual)||actual)return 0;
 }
 *row=(Binding){0};*parent=(Binding){0};return 1;
}
static int ui_remember_stale(void){
 if(!valid_binding(umounted))return 1;
 if(!valid_binding(upanel))return 0;
 if(valid_binding(ui_stale_row)&&(ui_stale_row.obj!=umounted.obj||ui_stale_row.item!=umounted.item||ui_stale_row.serial!=umounted.serial))return 0;
 ui_stale_row=umounted;ui_stale_parent=upanel;return 1;
}
