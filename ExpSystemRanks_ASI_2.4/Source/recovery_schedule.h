#ifndef ESR_RECOVERY_SCHEDULE_H
#define ESR_RECOVERY_SCHEDULE_H
/* Independent worker retry. A new context/failure class can expedite the
   next attempt, but repeated transitions must not defeat backoff.
   Preserve one early wake per 3s, including across transient cause=0. */
typedef struct {unsigned long long next,wake_after;unsigned delay,cause;int context,ever;} RecoverySchedule;
static int recovery_due(RecoverySchedule *s,unsigned long long now,unsigned cause,int context){
 if(!cause){s->next=0;s->delay=0;s->cause=0;s->context=0;return 0;}
 if(!s->cause||s->cause!=cause||s->context!=context){
  if(!s->ever||now>=s->wake_after){
   s->next=now;s->delay=0;
   if(s->ever)s->wake_after=now+3000;
  }else if(!s->cause){
   /* Reappearance during the early-wake window is delayed, not lost. */
   s->next=s->wake_after;s->delay=0;
  }
  s->cause=cause;s->context=context;
 }
 if(now<s->next)return 0;
 s->ever=1;
 s->delay=s->delay?s->delay*2:(context?3000u:5000u);
 if(s->delay>30000u)s->delay=30000u;
 s->next=now+s->delay;return 1;
}
/* External evidence of a new transition may request one early wake without
   resetting the anti-flap window. Persistent changes remain rate-limited. */
static int recovery_expedite(RecoverySchedule *s,unsigned long long now,unsigned cause,int context){
 if(!cause)return 0;
 if(s->wake_after&&now<s->wake_after)return 0;
 s->next=now;s->delay=0;s->cause=cause;s->context=context;s->wake_after=now+3000;
 return 1;
}
static unsigned manager_recovery_cause(int missing,unsigned rejects,unsigned source){
 return (missing?1u:0u)|(rejects>=3?2u:0u)|(source?4u:0u);
}
#endif
