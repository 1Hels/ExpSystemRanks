#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t D; typedef uint64_t U;
#include "mcm_policy.inc"
static D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
/* T05: check each setting in isolation against the documented limits.
   Keep the production defaults intact; reject invalid batches without
   modifying the supplied settings array. */
static void check_batch(D *v,int expected){
 D before[47];for(int i=0;i<47;i++)before[i]=v[i];
 assert(mcm_policy(v)==expected);
 for(int i=0;i<47;i++)assert(v[i]==before[i]);
}
static void test_all_setting_boundaries(void){
 D v[47];for(int i=0;i<47;i++)v[i]=rates[i];
 unsigned checks=0;
 for(int i=0;i<39;i++){
  D saved=v[i];
  v[i]=0;check_batch(v,1);checks++;
  v[i]=100000;check_batch(v,1);checks++;
  v[i]=100001;check_batch(v,0);checks++;
  v[i]=saved;
 }
 v[39]=0;check_batch(v,1);checks++;
 v[39]=2147483647u;check_batch(v,1);checks++;
 v[39]=2147483648u;check_batch(v,0);checks++;
 v[39]=rates[39];
 for(int i=40;i<47;i++){
  D saved=v[i];
  v[i]=0;check_batch(v,0);checks++;
  v[i]=100000001;check_batch(v,0);checks++;
  v[i]=saved;
 }
 for(int i=41;i<47;i++){
  D saved=v[i];
  v[i]=v[i-1];check_batch(v,0);checks++;
  v[i]=v[i-1]-1;check_batch(v,0);checks++;
  v[i]=saved;
 }
 for(int i=40;i<47;i++)v[i]=(D)(i-39);
 check_batch(v,1);checks++;
 for(int i=40;i<47;i++)v[i]=100000000u-(D)(46-i);
 check_batch(v,1);checks++;
 for(int i=0;i<47;i++)v[i]=rates[i];
 check_batch(v,1);checks++;
 assert(checks==149);
 puts("PASS T05 all-setting boundaries: 149 valid/invalid batch cases; input unchanged");
}
int main(void){test_all_setting_boundaries();assert(sizeof(mcm_ids)/sizeof(*mcm_ids)==47);assert(sizeof(rates)/sizeof(*rates)==47);assert(mcm_policy(rates));assert(rank_for_xp(18022)==3);rates[46]=18000;rates[45]=16000;assert(mcm_policy(rates));for(int i=1;i<8;i++)thresholds[i]=rates[39+i];assert(rank_for_xp(18022)==3);rates[44]=19000;assert(!mcm_policy(rates));rates[44]=12000;rates[45]=19000;rates[46]=24000;assert(mcm_policy(rates));for(int i=1;i<8;i++)thresholds[i]=rates[39+i];assert(rank_for_xp(18022)==2);rates[24]=100001;assert(!mcm_policy(rates));rates[24]=0;assert(mcm_policy(rates));rates[21]=20;rates[22]=3;assert(mcm_policy(rates));rates[39]=0xffffffffu;assert(!mcm_policy(rates));rates[39]=0;assert(mcm_policy(rates));assert(rank_needs_command(3,2));puts("PASS MCM policy, 47 IDs, invalid thresholds/rates, rank decrease at constant XP");}
