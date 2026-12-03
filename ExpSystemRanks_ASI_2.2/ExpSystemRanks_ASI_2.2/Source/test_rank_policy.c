#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t D;typedef uint64_t U;
static const D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
int main(void){assert(rank_for_xp(0)==0);assert(rank_for_xp(2999)==0);assert(rank_for_xp(3000)==1);assert(rank_for_xp(7999)==1);assert(rank_for_xp(8000)==2);assert(rank_for_xp(16999)==2);assert(rank_for_xp(17000)==3);assert(rank_for_xp(18022)==3);assert(rank_for_xp(24000)==3);assert(rank_for_xp(UINT64_MAX)==3);for(int i=0;i<4;i++)for(D j=0;j<4;j++)assert(rank_needs_command(i,j)==((D)i!=j));assert(!rank_needs_command(255,3));assert(!rank_needs_command(-1,3));assert(!rank_needs_command(0,4));puts("PASS rank mapping and command gating");}
