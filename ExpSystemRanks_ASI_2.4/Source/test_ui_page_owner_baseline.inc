static int ui_pointer_layout(U p,D size,D *off){
 D width=0,dim=0,o=0;
 if(!p||!rd(p+0x34,&width,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&o,4)||
    width!=8||dim!=1||o>size||size-o<8)return 0;
 *off=o;return 1;
}
static U ui_ptr(U o,const char*pn){
 Binding owner=capture_binding(o);
 if(!owner.obj)return 0;
 U p=findprop(owner.cls,pn),v=0,v2=0;D off=0,off2=0;
 if(!ui_pointer_layout(p,owner.size,&off)||!rd(o+off,&v,8)||!v)return 0;
 Binding child=capture_binding(v);
 if(!child.obj||!valid_binding(owner)||findprop(owner.cls,pn)!=p||
    !ui_pointer_layout(p,owner.size,&off2)||off2!=off||!rd(o+off,&v2,8)||v2!=v||
    !valid_binding(owner)||!valid_binding(child))return 0;
 return v;
}
static int ui_page_owner_ok(U page){
 U tree=q(page+0x20),view=q(tree+0x20),cls=q(view+0x10);char cn[256];
 if(!object_valid(page)||!object_valid(tree)||!object_valid(view)||!cls||
    (d(page+8)&0x30)||(d(view+8)&0x30)||q(cls+0x110)==view||
    !derives(q(tree+0x10),"WidgetTree")||!objname(cls,cn)||!eq(cn,"W_PDABookView_C"))return 0;
 U actual=ui_ptr(view,"WidgetTree");if(actual&&actual!=tree)return 0;
 return !ui_active_view_conflict&&(!valid_binding(ui_active_view)||view==ui_active_view.obj);
}
