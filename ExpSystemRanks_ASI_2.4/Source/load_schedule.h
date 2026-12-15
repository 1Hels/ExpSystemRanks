#ifndef ESR_LOAD_SCHEDULE_H
#define ESR_LOAD_SCHEDULE_H
/* A bounded, wall-clock-paced worker burst. No dependency on PDA or Tick.
   Fast confirmation requires a live player context and validated source binding.
   Allow at most 3s of confirmation grace after the 12s burst.
   A context observation may fluctuate within the same pending episode; it
   must not renew the burst or bypass the actual sampling cadence. */
typedef struct {unsigned long long next,burst_end,last_sample;int burst_used,sampled;} LoadSchedule;
static unsigned load_interval(LoadSchedule *s,unsigned long long now,int pending,int context,int candidate,unsigned mcm_ticks){
 if(!pending){s->burst_used=0;s->burst_end=0;}
 if(pending&&context&&!s->burst_used){s->burst_used=1;s->burst_end=now+12000;}
 if(pending&&context&&(now<s->burst_end||(candidate&&now<s->burst_end+3000)))return 500;
 return mcm_ticks==3?300:2000;
}
static int load_due(LoadSchedule *s,unsigned long long now,unsigned interval){
 if(s->next>now+interval)s->next=now+interval;
 /* Explicit wake requests may bring a distant deadline forward, but cannot
    repeatedly grant an attempt inside the current sampling interval. */
 if(s->sampled){
  if(now<s->last_sample)return 0;
  unsigned long long floor=s->last_sample+interval;
  if(s->next<floor)s->next=floor;
 }
 if(now<s->next)return 0;
 s->sampled=1;s->last_sample=now;s->next=now+interval;return 1;
}
static inline unsigned load_scan_interval(int missing,int pending,int context){
 return missing?(context?3000:5000):(pending&&context?5000:16000);
}
#endif
