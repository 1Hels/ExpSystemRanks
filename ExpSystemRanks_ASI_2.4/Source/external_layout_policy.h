#ifndef ESR_EXTERNAL_LAYOUT_POLICY_H
#define ESR_EXTERNAL_LAYOUT_POLICY_H
typedef struct {unsigned quest,map,confirmations,active;} ExternalLayout;
static inline void external_reset(ExternalLayout *p){*p=(ExternalLayout){0};}
/* Known ABI: candidate counts and values must agree with the reference.
   Dynamic experimental ABI: unique structurally valid candidates require two
   stable confirmations; no reference offsets are returned before activation. */
/* A fresh campaign can have no completed-quest candidate. Accept the
   structurally validated empty-completed reference array only when the map
   side is unique; this is runtime-validated and independent of a known
   executable profile. Otherwise remain fail-closed. */
static inline int external_empty_quest_accept(unsigned qc,unsigned mc,int quest_struct_valid,unsigned *out){
 if(qc||mc!=1||!quest_struct_valid||!out)return 0;
 *out=0x398;return 1;
}
static inline int external_observe_ex(ExternalLayout *p,unsigned qc,unsigned qo,unsigned mc,unsigned mo,int equal,int known){
 if(known){
  if(qc!=1||mc!=1||qo!=0x398||mo!=0x180||!equal){external_reset(p);return 0;}
 }else{
  if(qc!=1||mc!=1||qo<0x28||qo>0x680-80||(qo&7)||mo<0x28||(mo&7)){external_reset(p);return 0;}
 }
 if(p->quest!=qo||p->map!=mo){external_reset(p);p->quest=qo;p->map=mo;}
 if(p->confirmations<2)p->confirmations++;
 p->active=p->confirmations>=2;return p->active;
}
static inline int external_observe(ExternalLayout *p,unsigned qc,unsigned qo,unsigned mc,unsigned mo,int equal){
 return external_observe_ex(p,qc,qo,mc,mo,equal,1);
}
static inline unsigned external_offset_ex(const ExternalLayout *p,int map,int same_owner,int known,int dynamic){
 if(known){
  if(same_owner&&p->active)return map?p->map:p->quest;
  return map?0x180:0x398;
 }
 if(dynamic&&same_owner&&p->active)return map?p->map:p->quest;
 return 0;
}
static inline unsigned external_offset(const ExternalLayout *p,int map,int same_owner,int known){
 return external_offset_ex(p,map,same_owner,known,0);
}
#endif
