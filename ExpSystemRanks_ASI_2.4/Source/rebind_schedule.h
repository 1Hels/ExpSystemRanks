#ifndef ESR_REBIND_SCHEDULE_H
#define ESR_REBIND_SCHEDULE_H
/* Worker-only scheduling: keep the XP gate intact. Lost bindings or a
   completed XP recovery wake the existing rediscovery path immediately.
   Three fast failures are allowed before normal 30s backoff. */
typedef struct {unsigned attempts;int was_cached;} RebindSchedule;
static inline int rebind_wake(RebindSchedule *s,int cached,int recovered){
 int lost=s->was_cached&&!cached;
 s->was_cached=cached;
 if(lost||recovered){s->attempts=0;return 1;}
 return 0;
}
static inline unsigned rebind_delay(RebindSchedule *s,int queued,int holding){
 if(queued){s->attempts=0;return 300;}
 if(holding||s->attempts>=3)return 300;
 s->attempts++;return 20;
}
#endif
