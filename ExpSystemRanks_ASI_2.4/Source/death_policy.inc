/* Selected campaign binding, independently testable. A new pawn/campaign,
   changed campaign count or rollback requires two consecutive successful
   reads (one for a single slot, like 2.1). Never apply a stale or unknown
   death count. */
#include "death_api.h"
typedef struct {DeathSample sample; U pawn; D serial; unsigned stable; int ready;} DeathBinding;
static int death_id_equal(const DeathSample*a,const DeathSample*b){if(a->active!=b->active)return 0;for(int i=0;i<16;i++)if(a->id[i]!=b->id[i])return 0;return 1;}
static void death_accept(DeathBinding*b,const DeathSample*s,U pawn,D serial){
 if(!s||!s->known||s->count<1||s->count>3||s->active>2||s->deaths>2147483647u||!pawn){b->ready=0;b->stable=0;return;}
 if(b->pawn!=pawn||b->serial!=serial||b->sample.count!=s->count||!death_id_equal(&b->sample,s)||s->deaths<b->sample.deaths||!b->stable)b->stable=1;
 else if(b->stable<2)b->stable++;
 b->sample=*s;b->pawn=pawn;b->serial=serial;b->ready=s->count==1||b->stable>=2;
}
static int death_calculate(const DeathBinding*b,U base,D rate,U*out,U*penalty){if(!rate){*out=base;*penalty=0;return 1;}if(!b->ready)return 0;*penalty=(U)b->sample.deaths*rate;*out=base>*penalty?base-*penalty:0;return 1;}
#ifndef ESR_POLICY_TEST
static DeathBinding death_binding;static U death_total,death_base;static int death_state=-1;
static void death_poll_worker(void);
static int death_adjust(U base,D rate,U*out){return death_calculate(&death_binding,base,rate,out,&death_total);}
#endif
