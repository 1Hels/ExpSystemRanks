#ifndef ESR_DISPATCH_SCHEDULE_H
#define ESR_DISPATCH_SCHEDULE_H
/* Worker-only scheduling: changed owner/serial/target/settings wake immediately.
   A failed or skipped game-thread job cannot be recorded as confirmed. */
typedef struct {
 unsigned long long owner,item,deadline;
 unsigned serial,target,generation,failures;
 int initialized;
} DispatchRankSchedule;
static inline int dispatch_rank_same(const DispatchRankSchedule *s,unsigned long long owner,
 unsigned long long item,unsigned serial,unsigned target,unsigned generation){
 return s->initialized&&s->owner==owner&&s->item==item&&s->serial==serial&&s->target==target&&s->generation==generation;
}
static inline int dispatch_rank_due(const DispatchRankSchedule *s,unsigned long long now,
 unsigned long long owner,unsigned long long item,unsigned serial,unsigned target,unsigned generation,int force){
 return owner&&(force||!dispatch_rank_same(s,owner,item,serial,target,generation)||now>=s->deadline);
}
static inline void dispatch_rank_note(DispatchRankSchedule *s,unsigned long long now,
 unsigned long long owner,unsigned long long item,unsigned serial,unsigned target,unsigned generation,int success){
 if(!dispatch_rank_same(s,owner,item,serial,target,generation))s->failures=0;
 s->owner=owner;s->item=item;s->serial=serial;s->target=target;s->generation=generation;s->initialized=1;
 if(success){s->failures=0;s->deadline=now+30000;}
 else{if(s->failures<4)s->failures++;s->deadline=now+(s->failures<=3?2000:30000);}
}
static inline unsigned long long dispatch_language_delay(int known){return known?10000:2000;}
#endif
