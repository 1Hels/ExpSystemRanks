#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
typedef uint16_t W;typedef uint64_t U;typedef struct {W* data; int num,cap;} FString;
#include "text_storage.inc"
int main(void){
 UIText* slots[4097];
 for(unsigned i=0;i<4097;i++){slots[i]=ui_text_reserve();assert(slots[i]);assert(!slots[i]->s.data&&!slots[i]->s.num&&!slots[i]->s.cap&&!slots[i]->text[0]&&!slots[i]->text[1]);slots[i]->text[0]=(U)i+1;slots[i]->text[1]=0x12345678;}
 for(unsigned i=0;i<4097;i++){assert(slots[i]->text[0]==(U)i+1);assert(slots[i]->text[1]==0x12345678);}
 while(ui_text_block!=&ui_initial_texts){UITextBlock*b=ui_text_block;ui_text_block=b->previous;free(b);}
 puts("PASS 4097 unique zeroed stable text slots, no 128 update cap");return 0;
}
