#include <assert.h>
#include <stdio.h>
#include <stdint.h>
typedef uint16_t W;typedef uint64_t U;typedef struct {W* data; int num,cap;} FString;
#include "text_storage.inc"
int main(void){
 /* Same 4097+ successful updates, now recycle only after caller asserts
    engine destroy completed. Retained fault slots must never be reused. */
 UIText*quarantine=ui_text_reserve();assert(quarantine);quarantine->text[0]=0x12345678;
 UIText*first=0;
 for(unsigned i=0;i<8192;i++){
  UIText*p=ui_text_reserve();assert(p&&p!=quarantine);
  if(!first)first=p;assert(p==first);
  assert(!p->s.data&&!p->s.num&&!p->s.cap&&!p->text[0]&&!p->text[1]);
  p->text[0]=(U)i+1;ui_text_recycle(p);
  assert(quarantine->text[0]==0x12345678);
 }
 for(unsigned i=1;i<UI_TEXT_SLOTS;i++){UIText*p=ui_text_reserve();assert(p);p->text[0]=i;}
 assert(!ui_text_reserve());
 puts("PASS 8192 reusable zeroed FText slots, no 128 update cap; quarantined values preserved and exhaustion bounded");
 return 0;
}
