#ifndef ESR_RECOVERY_SCHEDULE_H
#define ESR_RECOVERY_SCHEDULE_H
/* Independent worker retry. A new context or failure class wakes the next
   attempt. Persistent failures back off; no dependence on XP commit. */
typedef struct {unsigned long long next;unsigned delay,cause;int context;} RecoverySchedule;
static int recovery_due(RecoverySchedule *s,unsigned long long now,unsigned cause,int context){
 if(!cause){*s=(RecoverySchedule){0};return 0;}
 if(!s->cause||s->cause!=cause||s->context!=context){
  s->next=now;s->delay=0;s->cause=cause;s->context=context;
 }
 if(now<s->next)return 0;
 s->delay=s->delay?s->delay*2:(context?3000u:5000u);
 if(s->delay>30000u)s->delay=30000u;
 s->next=now+s->delay;return 1;
}
static unsigned manager_recovery_cause(int missing,unsigned rejects,unsigned source){
 return (missing?1u:0u)|(rejects>=3?2u:0u)|(source?4u:0u);
}
#endif
