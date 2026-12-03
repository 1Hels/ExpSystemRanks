#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t D; typedef uint64_t U;
#include "mcm_policy.inc"
static D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
int main(void){assert(sizeof(mcm_ids)/sizeof(*mcm_ids)==47);assert(sizeof(rates)/sizeof(*rates)==47);assert(mcm_policy(rates));assert(rank_for_xp(18022)==3);rates[46]=18000;rates[45]=16000;assert(mcm_policy(rates));for(int i=1;i<8;i++)thresholds[i]=rates[39+i];assert(rank_for_xp(18022)==3);rates[44]=19000;assert(!mcm_policy(rates));rates[44]=12000;rates[45]=19000;rates[46]=24000;assert(mcm_policy(rates));for(int i=1;i<8;i++)thresholds[i]=rates[39+i];assert(rank_for_xp(18022)==2);rates[24]=100001;assert(!mcm_policy(rates));rates[24]=0;assert(mcm_policy(rates));rates[21]=20;rates[22]=3;assert(mcm_policy(rates));rates[39]=0xffffffffu;assert(!mcm_policy(rates));rates[39]=0;assert(mcm_policy(rates));assert(rank_needs_command(3,2));puts("PASS MCM policy, 47 IDs, invalid thresholds/rates, rank decrease at constant XP");}
