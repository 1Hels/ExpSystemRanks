static int ui_set(int index,U o,const W*s){
 U f=ui_find_method(q(o+0x10),"SetText");
 if(!f){metric("UI_TEXT_METHOD_FAIL_FIELD=",index);return 0;}
 TextLifecycle l={0};
 if(!text_lifecycle_prepare(o,f,&l)){static int logged;if(!logged){logged=1;str("UI_TEXT_LIFECYCLE_ABI_REJECT\r\n");}return 0;}
 int n=0;while(n<256&&s[n])n++;if(n==256)return 0;
 UIText*p=ui_text_reserve();if(!p){static int logged;if(!logged){logged=1;str("UI_TEXT_QUARANTINE_FULL\r\n");}return 0;}
 volatile int stage=1;int ok=0;
 __try {
  ((void(*)(U,U))l.init)(l.prop,(U)p->text);
  stage=2;p->s=(FString){(W*)s,n+1,n+1};
  int converted=ui_call(UF_TEXT,l.cdo,p);
  p->s=(FString){0};
  if(converted&&p->text[0]){
   stage=3;U before[2]={p->text[0],p->text[1]};
   if(text_lifecycle_setter_ready(&l))ok=native_process_call(o,l.setter,p->text);
   if(p->text[0]!=before[0]||p->text[1]!=before[1]){str("UI_TEXT_INPUT_CHANGED; slot quarantined\r\n");return 0;}
  }
  stage=4;
  if(!text_lifecycle_release_ok(&l,p)){str("UI_TEXT_RELEASE_REJECT; slot quarantined\r\n");return 0;}
  ((void(*)(U,U))l.destroy)(l.prop,(U)p->text);
 } __except(1){
  p->s=(FString){0};metric("UI_TEXT_EXCEPTION_FIELD=",index);metric("UI_TEXT_EXCEPTION_STAGE=",stage);
  str("UI_TEXT_SLOT_QUARANTINED\r\n");return 0;
 }
 ui_text_recycle(p);
 return ok;
}
