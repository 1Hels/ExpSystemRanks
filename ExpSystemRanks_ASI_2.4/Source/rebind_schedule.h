#ifndef ESR_REBIND_SCHEDULE_H
#define ESR_REBIND_SCHEDULE_H
/* Worker-only: tick units are nominally 100ms. Recovery must not depend
   on XP becoming ready: death reading itself needs the new pawn.
   A queued job keeps the normal interval only outside recovery.
   Bound full scans to 2s for the first three misses, then 5s during hold.
   A cheap validated readiness hint can wake the next scan earlier. */
typedef struct {unsigned attempts;int was_cached,was_holding;} RebindSchedule;
static inline int rebind_wake(RebindSchedule *s,int cached,int holding,int recovered){
 int lost=s->was_cached&&!cached,entered=holding&&!s->was_holding;
 s->was_cached=cached;s->was_holding=holding;
 if(lost||entered||recovered){s->attempts=0;return 1;}
 return 0;
}
static inline unsigned rebind_delay(RebindSchedule *s,int queued,int holding){
 if(queued){s->attempts=0;return holding?50:300;}
 if(s->attempts<3){s->attempts++;return 20;}
 return holding?50:300;
}
#endif
