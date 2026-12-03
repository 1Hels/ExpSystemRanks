/* No FText destruction until actual game ABI/ownership is verified. Allocation
   is only on a real text change, not per Tick. Each slot is used once, as in 0.6.1.
   Chunks and engine references are intentionally retained until process exit. */
void* malloc(__SIZE_TYPE__);
typedef struct {FString s; U text[2];} UIText;
typedef struct UITextBlock {struct UITextBlock*previous; unsigned used; UIText entries[128];} UITextBlock;
static UITextBlock ui_initial_texts;
static UITextBlock*ui_text_block=&ui_initial_texts;
static UIText*ui_text_reserve(void){
 if(ui_text_block->used==128){UITextBlock*b=malloc(sizeof(*b));if(!b)return 0;*b=(UITextBlock){0};b->previous=ui_text_block;ui_text_block=b;}
 return &ui_text_block->entries[ui_text_block->used++];
}
