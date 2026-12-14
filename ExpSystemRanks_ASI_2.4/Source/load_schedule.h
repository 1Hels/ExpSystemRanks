#ifndef ESR_LOAD_SCHEDULE_H
#define ESR_LOAD_SCHEDULE_H
/* A bounded, wall-clock-paced worker burst. No dependency on PDA or Tick.
   Fast confirmation requires a live player context and validated source binding.
   Allow at most 3s of confirmation grace after the 12s burst. */
typedef struct {unsigned long long next,burst_end;int previous_pending,previous_context;} LoadSchedule;
static unsigned load_interval(LoadSchedule *s,unsigned long long now,int pending,int context,int candidate,unsigned mcm_ticks){
 if(pending&&context&&(!s->previous_pending||!s->previous_context))s->burst_end=now+12000;
 s->previous_pending=pending;s->previous_context=context;
 if(pending&&context&&(now<s->burst_end||(candidate&&now<s->burst_end+3000)))return 500;
 return mcm_ticks==3?300:2000;
}
static int load_due(LoadSchedule *s,unsigned long long now,unsigned interval){
 if(s->next>now+interval)s->next=now+interval;
 if(now<s->next)return 0;
 s->next=now+interval;return 1;
}
static inline unsigned load_scan_interval(int missing,int pending,int context){
 return missing?(context?3000:5000):(pending&&context?5000:16000);
}
#endif
