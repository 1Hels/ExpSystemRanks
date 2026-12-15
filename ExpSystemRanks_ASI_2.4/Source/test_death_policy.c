#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint64_t U;typedef uint32_t D;
#define ESR_POLICY_TEST
#include "death_policy.inc"
#define DeathBinding PriorDeathBinding
#define death_id_equal prior_death_id_equal
#define death_accept prior_death_accept
#define death_calculate prior_death_calculate
#include "test_death_policy_count_baseline.inc"
#undef death_calculate
#undef death_accept
#undef death_id_equal
#undef DeathBinding
static void test_prior_campaign_count(void){
 PriorDeathBinding b={0};DeathSample s={0,1,3,1,{1}};U x=0,p=0;
 prior_death_accept(&b,&s,10,1);prior_death_accept(&b,&s,10,1);
 s.count=2;prior_death_accept(&b,&s,10,1);
 assert(b.ready&&b.stable==2&&prior_death_calculate(&b,1000,25,&x,&p)&&x==925&&p==75);
 puts("BASELINE NEGATIVE REPRO ESR-058: old confirmation carried into a new campaign count");
}
static void test_campaign_count(void){
 DeathBinding b={0};DeathSample s={0,1,3,1,{1}};U x=999,p=999;
 death_accept(&b,&s,10,1);assert(b.ready);
 death_accept(&b,&s,10,1);assert(b.ready);
 s.count=2;death_accept(&b,&s,10,1);
 assert(!b.ready);assert(!death_calculate(&b,1000,25,&x,&p));
 assert(death_calculate(&b,1000,0,&x,&p)&&x==1000&&!p);
 death_accept(&b,&s,10,1);assert(b.ready);
 assert(death_calculate(&b,1000,25,&x,&p)&&x==925&&p==75);
 s.deaths=4;death_accept(&b,&s,10,1);assert(b.ready);
 assert(death_calculate(&b,1000,25,&x,&p)&&x==900&&p==100);
 s.count=3;death_accept(&b,&s,10,1);assert(!b.ready);
 death_accept(&b,&s,10,1);assert(b.ready);
 s.count=2;death_accept(&b,&s,10,1);assert(!b.ready);
 death_accept(&b,&s,10,1);assert(b.ready);
 s.count=1;death_accept(&b,&s,10,1);assert(b.ready);
 s.count=2;death_accept(&b,&s,10,1);assert(!b.ready);
 death_accept(&b,0,0,0);assert(!b.ready);
 death_accept(&b,&s,10,1);assert(!b.ready);
 death_accept(&b,&s,10,1);assert(b.ready);
 puts("PASS ESR-058 campaign count changes re-confirmed; normal death and single-slot behavior retained");
}
int main(void){test_prior_campaign_count();test_campaign_count();DeathBinding b={0};DeathSample a={0,2,3,1,{1}},c={1,2,5,1,{2}};U x,p;
assert(death_calculate(&b,18022,0,&x,&p)&&x==18022&&p==0);assert(!death_calculate(&b,18022,25,&x,&p));death_accept(&b,&a,10,1);assert(!b.ready);death_accept(&b,&a,10,1);assert(b.ready);assert(death_calculate(&b,18022,25,&x,&p)&&x==17947&&p==75);a.deaths=4;death_accept(&b,&a,10,1);assert(b.ready&&death_calculate(&b,18022,25,&x,&p)&&x==17922);death_accept(&b,&c,11,2);assert(!b.ready);death_accept(&b,&c,11,2);assert(b.ready&&death_calculate(&b,100,25,&x,&p)&&x==0&&p==125);c.deaths=1;death_accept(&b,&c,11,2);assert(!b.ready);death_accept(&b,&c,11,2);assert(b.ready);death_accept(&b,0,0,0);assert(!b.ready);c.count=1;c.deaths=2147483647;death_accept(&b,&c,11,2);assert(b.ready&&death_calculate(&b,100,2147483647u,&x,&p)&&x==0&&p==4611686014132420609ULL);puts("PASS death policy: off/on, stable multi-slot, gain, rollback, pawn change, missing read, clamp, 64-bit penalty");}
