#ifndef ESR_EXTERNAL_LAYOUT_POLICY_H
#define ESR_EXTERNAL_LAYOUT_POLICY_H
typedef struct {unsigned quest,map,confirmations,active;} ExternalLayout;
static inline void external_reset(ExternalLayout *p){*p=(ExternalLayout){0};}
/* Known ABI only: candidate counts and values must agree with the reference.
   A changed offset is not accepted solely because a table looks plausible. */
static inline int external_observe(ExternalLayout *p,unsigned qc,unsigned qo,unsigned mc,unsigned mo,int equal){
 if(qc!=1||mc!=1||qo!=0x398||mo!=0x180||!equal){external_reset(p);return 0;}
 if(p->quest!=qo||p->map!=mo){external_reset(p);p->quest=qo;p->map=mo;}
 if(p->confirmations<2)p->confirmations++;
 p->active=p->confirmations>=2;return p->active;
}
static inline unsigned external_offset(const ExternalLayout *p,int map,int same_owner,int known){
 if(!known)return 0;
 if(same_owner&&p->active)return map?p->map:p->quest;
 return map?0x180:0x398;
}
#endif
