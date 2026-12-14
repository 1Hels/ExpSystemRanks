/* Game-thread-only temporary FText slots. Never overwrite an initialized
   value until the verified property destructor returns successfully.
   An exception leaves the slot quarantined, with its bytes untouched.
   Ordinary conversions reuse one slot indefinitely, no 128-update cap.
   Bounded exceptional retention deliberately degrades UI, not XP. */
#define UI_TEXT_SLOTS 8u
typedef struct {FString s; U text[2];} UIText;
typedef struct {UIText value;unsigned occupied;} UITextSlot;
static UITextSlot ui_text_slots[UI_TEXT_SLOTS];
static UIText*ui_text_reserve(void){
 for(unsigned i=0;i<UI_TEXT_SLOTS;i++)if(!ui_text_slots[i].occupied){
  ui_text_slots[i].value=(UIText){0};ui_text_slots[i].occupied=1;return &ui_text_slots[i].value;
 }
 return 0;
}
static void ui_text_recycle(UIText*p){
 for(unsigned i=0;i<UI_TEXT_SLOTS;i++)if(p==&ui_text_slots[i].value&&ui_text_slots[i].occupied){
  ui_text_slots[i].value=(UIText){0};ui_text_slots[i].occupied=0;return;
 }
}
