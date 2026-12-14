#ifndef ESR_DISPATCH_TICKET_H
#define ESR_DISPATCH_TICKET_H
/* Three low bits are the phase; high bits are a publication generation.
   Never claim a job published during an older call to the original Tick. */
enum {TICKET_IDLE=0,TICKET_QUEUED=1,TICKET_RUNNING=2,TICKET_DONE=3,TICKET_ABORTED=4};
static inline unsigned ticket_state(unsigned long long v){return (unsigned)(v&7);}
static inline unsigned long long ticket_phase(unsigned long long v,unsigned phase){return (v&~7ULL)|phase;}
static inline unsigned long long ticket_next(unsigned long long v){return ((v&~7ULL)+8)|TICKET_QUEUED;}
static inline int ticket_claim(volatile unsigned long long*slot,unsigned long long snapshot){
 if(ticket_state(snapshot)!=TICKET_QUEUED)return 0;
 return __atomic_compare_exchange_n(slot,&snapshot,ticket_phase(snapshot,TICKET_RUNNING),0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
#endif
