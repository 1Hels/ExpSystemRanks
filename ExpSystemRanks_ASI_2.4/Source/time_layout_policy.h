#ifndef ESR_TIME_LAYOUT_POLICY_H
#define ESR_TIME_LAYOUT_POLICY_H
/* Exact known ABI reference only. Size alone or a plausible float is not proof of meaning. */
typedef struct {unsigned off,confirmations,active;} TimeLayout;
static inline int time_field_bounds(unsigned size,unsigned off){
 return size>=4&&off>=0x28&&off%4==0&&off<=size-4;
}
static inline int time_float_valid(float v){return v>=0.0f&&v<1e9f;}
static inline int time_observe(TimeLayout*p,unsigned ref,unsigned count,unsigned off,int equal){
 if(count!=1||off!=ref||!equal){*p=(TimeLayout){0};return 0;}
 if(p->off!=off){*p=(TimeLayout){0};p->off=off;}
 if(p->confirmations<2)p->confirmations++;
 return (p->active=p->confirmations>=2);
}
static inline unsigned time_offset_ex(const TimeLayout*p,unsigned ref,int known,int same,int dynamic){
 if(known)return same&&p->active?p->off:ref;
 if(dynamic)return same&&p->active?p->off:0;
 return 0;
}
static inline unsigned time_offset(const TimeLayout*p,unsigned ref,int known,int same){
 return time_offset_ex(p,ref,known,same,0);
}
#endif
