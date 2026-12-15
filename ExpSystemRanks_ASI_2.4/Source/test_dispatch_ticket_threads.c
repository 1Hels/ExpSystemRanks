/* Real pthread contention on the production generation-tagged ticket.
   Host-only: no engine memory, no Tick invocation. The historical negative
   uses the untagged CAS from quality/fixtures/dispatch_alpha2_admission.c
   (exact historical admission is also replayed in the independent audit).
   Main thread plays publisher/canceller; two threads play callback claimants. */
#define _XOPEN_SOURCE 700
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
typedef unsigned long long U;
#include "dispatch_ticket.h"
#ifdef PRIOR
#define ROUNDS 1000
static volatile int request_state;
#else
#define ROUNDS 12000
static volatile U request_ticket;
#endif
static pthread_barrier_t phase;
static unsigned payload,claims[2],seen[2];
static void meet(void){int r=pthread_barrier_wait(&phase);assert(r==0||r==PTHREAD_BARRIER_SERIAL_THREAD);}
static U publish(void){
#ifdef PRIOR
 __atomic_store_n(&request_state,1,__ATOMIC_RELEASE);return 1;
#else
 U t=ticket_next(__atomic_load_n(&request_ticket,__ATOMIC_RELAXED));
 __atomic_store_n(&request_ticket,t,__ATOMIC_RELEASE);return t;
#endif
}
static U snapshot(void){
#ifdef PRIOR
 return (U)__atomic_load_n(&request_state,__ATOMIC_ACQUIRE);
#else
 return __atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE);
#endif
}
static int claim(U observed){
#ifdef PRIOR
 (void)observed;int expected=1;return __atomic_compare_exchange_n(&request_state,&expected,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
#else
 return ticket_claim(&request_ticket,observed);
#endif
}
static int cancel(U observed){
#ifdef PRIOR
 (void)observed;int expected=1;return __atomic_compare_exchange_n(&request_state,&expected,0,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
#else
 U expected=observed;return __atomic_compare_exchange_n(&request_ticket,&expected,ticket_phase(observed,TICKET_IDLE),0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
#endif
}
static void finish(U observed){
#ifdef PRIOR
 (void)observed;__atomic_store_n(&request_state,3,__ATOMIC_RELEASE);
#else
 __atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_DONE),__ATOMIC_RELEASE);
#endif
}
static void idle(void){
#ifdef PRIOR
 __atomic_store_n(&request_state,0,__ATOMIC_RELEASE);
#else
 U observed=snapshot();__atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_IDLE),__ATOMIC_RELEASE);
#endif
}
static void *callback(void *arg){
 unsigned id=*(unsigned*)arg;
 for(unsigned i=0;i<ROUNDS;i++){
  meet();U observed=snapshot();assert(ticket_state(observed)==TICKET_QUEUED);
  meet();meet();
  int won=claim(observed);claims[id]=(unsigned)won;
  if(won){seen[id]=payload;finish(observed);}
  else seen[id]=0;
  meet();
 }
 return 0;
}
int main(void){
 pthread_t threads[2];unsigned ids[2]={0,1};assert(!pthread_barrier_init(&phase,0,3));
 for(unsigned i=0;i<2;i++)assert(!pthread_create(&threads[i],0,callback,&ids[i]));
 unsigned cancelled=0,claimed=0,stale_rejected=0;
 for(unsigned i=0;i<ROUNDS;i++){
#ifdef PRIOR
  unsigned mode=1;
#else
  unsigned mode=i%3;
#endif
  unsigned first=2*i+1;payload=first;U old=publish(),current=old;
  meet();meet();
  if(mode==1){
   assert(cancel(old));payload=first+1;current=publish();
  }
  meet();int cancel_won=mode==2?cancel(old):0;
  meet();
  unsigned winners=claims[0]+claims[1];
  assert(winners<=1);
  if(mode==1){
#ifdef PRIOR
   assert(winners==1&&ticket_state(snapshot())==TICKET_DONE);
   assert(seen[0]+seen[1]==first+1); /* old callback admitted newer payload */
#else
   assert(!winners&&snapshot()==current&&ticket_state(current)==TICKET_QUEUED);
   assert(claim(current));assert(!claim(old));finish(current);stale_rejected++;
#endif
  }else if(cancel_won){assert(!winners&&ticket_state(snapshot())==TICKET_IDLE);cancelled++;}
  else{
   assert(winners==1&&ticket_state(snapshot())==TICKET_DONE);
   assert(seen[0]+seen[1]==first);claimed++;
  }
  idle();
 }
 for(unsigned i=0;i<2;i++)assert(!pthread_join(threads[i],0));
 assert(!pthread_barrier_destroy(&phase));
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: 1000 real-thread stale-generation races admit a newer job under untagged CAS");
#else
 assert(stale_rejected==4000&&claimed+cancelled==8000&&claimed>=4000);
 printf("PASS real-thread ticket contention: %u rounds, %u stale generations rejected, %u current claims, %u cancellation wins; one owner per job\n",ROUNDS,stale_rejected,claimed,cancelled);
#endif
 return 0;
}
