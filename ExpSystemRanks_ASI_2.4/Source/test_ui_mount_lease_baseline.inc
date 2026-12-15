static void ui_execute(void){if(!ui_job)return;ui_result=1;U owner_pc=ui_owner_controller();if(!owner_pc)return;if(ui_cleanup_needed()){if(!ui_cleanup_tracked(&pending_mount,&pending_parent)||!ui_cleanup_tracked(&ui_stale_row,&ui_stale_parent)){ui_result=8;ui_attempted=30;str("UI_CLEANUP_PENDING\r\n");return;}str("UI_TRACKED_ROWS_CLEARED\r\n");}if(!ui_mounted()&&umounted.obj){Binding cleanup_parent=upanel;if(!ui_cleanup_tracked(&umounted,&cleanup_parent)){ui_result=8;ui_attempted=30;return;}urank=(Binding){0};uxp=(Binding){0};}if(!ui_mounted()&&!layout_restore_all())str("UI_LAYOUT_RESTORE_PENDING; retain claim, allow card mount\r\n");if(!ui_bound())return;if(ui_mounted()){int changed=0;if(!ui_bind_texts(urank.obj,uxp.obj,&changed)){ui_result=7;ui_rebind_requested=1;ui_attempted=30;return;}if(changed)str("UI_TEXT_REBOUND\r\n");ui_result=!changed&&!ui_job_values_dirty(ui_job_ready)?0:ui_update(ui_jobxp,changed)?0:7;if(!ui_result){layout_apply(0);icon_apply();}else{ui_rebind_requested=1;ui_attempted=30;}return;}if(ui_attempted)return;ui_attempted=30;
 for(int i=0;i<UF_COUNT;i++){if(i>=UF_BORDER_STYLE||i==UF_SET||i==UF_PARENT||i==UF_BRUSH||i==UF_IMAGE)continue;if(!ui_fn_ok(i)){ui_result=10+i;return;}}U pc=owner_pc,cls=usample.cls;
 U a=ui_create(pc,cls),b=ui_create(pc,cls);if(!a||!b){ui_result=2;return;}int text_changed=0;if(!ui_bind_texts(a,b,&text_changed)){ui_result=3;return;}
 style_brushes=style_colors=style_fallbacks=0;ui_paint(a);ui_paint(b);if(!ui_update(ui_jobxp,1)){ui_result=7;return;}str("UI_TEXT_READY_BEFORE_ATTACH\r\n");
 U hcls=q(uf[UF_ADDH].obj+0x20),p[3]={hcls,utree.obj,0};if(!ui_call(UF_SPAWN,ui_cdo(UF_SPAWN),p)||!object_valid(p[2])||q(p[2]+0x10)!=hcls){ui_result=4;return;}U hb=p[2];U sa=ui_add(UF_ADDH,hb,a),sb=ui_add(UF_ADDH,hb,b);if(!sa||!sb){ui_result=5;return;}struct{float value;unsigned char rule,pad[3];}sz={1.f,1,{0}};unsigned char align=3;float gap[4]={-2,0,12,0},inset[4]={-10,10,0,-10};for(int i=0;i<2;i++){U slot=i?sb:sa;if(!ui_call(UF_SIZE,slot,&sz)||!ui_call(UF_HALIGN,slot,&align)||!ui_call(UF_VALIGN,slot,&align)){ui_result=5;return;}}if(!ui_call(UF_HPAD,sa,gap)){ui_result=5;return;}pending_mount=capture_binding(hb);pending_parent=upanel;if(!pending_mount.obj||!ui_bound()||ui_owner_controller()!=owner_pc||!valid_binding(pending_parent)){ui_result=6;return;}U vs=ui_add(UF_ADDV,upanel.obj,hb);if(!vs){ui_result=6;return;}if(!ui_call(UF_VPAD,vs,inset)||!ui_call(UF_VHALIGN,vs,&align)){ui_cleanup_tracked(&pending_mount,&pending_parent);ui_result=6;return;}umounted=pending_mount;urank=capture_binding(a);uxp=capture_binding(b);
 ui_result=ui_mounted()?0:8;
 if(!ui_result){
  int post=0;
  if(!ui_bind_texts(a,b,&post)||(post&&!ui_update(ui_jobxp,1)))ui_result=7;
  else if(!ui_bound()||!ui_mounted()||ui_owner_controller()!=owner_pc)ui_result=8;
  else if(post)str("UI_TEXT_REBOUND_AFTER_ATTACH\r\n");
 }
 if(ui_result){
  ui_cleanup_tracked(&pending_mount,&pending_parent);
  umounted=(Binding){0};urank=(Binding){0};uxp=(Binding){0};return;
 }
 pending_mount=(Binding){0};pending_parent=(Binding){0};ui_attempted=0;layout_cooldown=0;
 str("UI_NATIVE_21_ROW_OK\r\n");metric("UI_ROW_MOUNT_AT_MS=",GetTickCount64());metric("UI_ROW_MOUNT_DATA_READY=",ui_job_ready);
 icon_apply();layout_apply(1);metric("UI_MOUNT_LAYOUT_READY=",layout_done);
}
