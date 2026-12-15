static int ui_page_owner_ok(U page){
 U tree=q(page+0x20),view=q(tree+0x20),cls=q(view+0x10);char cn[256];
 if(!object_valid(page)||!object_valid(tree)||!object_valid(view)||!cls||
    (d(page+8)&0x30)||(d(view+8)&0x30)||q(cls+0x110)==view||
    !derives(q(tree+0x10),"WidgetTree")||!objname(cls,cn)||!eq(cn,"W_PDABookView_C"))return 0;
 U actual=0;if(!ui_pointer_observe(view,"WidgetTree",&actual)||(actual&&actual!=tree))return 0;
 return !ui_active_view_conflict&&(!valid_binding(ui_active_view)||view==ui_active_view.obj);
}
