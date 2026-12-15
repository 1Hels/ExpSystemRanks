#ifndef ESR_DISPATCH_RECOVERY_H
#define ESR_DISPATCH_RECOVERY_H
enum {DISPATCH_IDLE=0,DISPATCH_IN_FLIGHT=1,DISPATCH_QUARANTINED=2};
enum {SLOT_PROTECTION_UNCERTAIN=-1,SLOT_SWAP_REJECT=0,SLOT_SWAP_OK=1};
static inline int dispatch_worker_idle(int phase){return phase!=DISPATCH_IN_FLIGHT;}
static inline int dispatch_can_install(int phase){return phase==DISPATCH_IDLE;}
static inline int dispatch_original_compatible(unsigned long long pinned,unsigned long long next){return next&&(!pinned||pinned==next);}
enum {JOB_WAIT=0,JOB_CANCEL=1,JOB_RUNNING=2,JOB_FINISHED=3};
static inline int dispatch_poll_action(int state,unsigned long long now,unsigned long long deadline){
 if(state==3)return JOB_FINISHED;
 if(state==4)return JOB_CANCEL;
 if(state==2)return JOB_RUNNING;
 if(state==1&&now>=deadline)return JOB_CANCEL;
 return JOB_WAIT;
}
#endif
