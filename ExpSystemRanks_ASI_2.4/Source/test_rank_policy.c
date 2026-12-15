#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t D;typedef uint64_t U;
static const D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
#include "settings_status.h"
static void test_settings_rank_policy(void){
 SettingsStatus s={0};
 assert(!settings_rank_sync_ready(&s,10000));
 assert(settings_note(&s,1,10000));
 assert(settings_rank_sync_ready(&s,10000));
 assert(settings_rank_sync_ready(&s,21999));
 assert(!settings_rank_sync_ready(&s,22000));
 assert(!settings_rank_sync_ready(&s,9999));
 assert(settings_expire(&s,22000));
 assert(s.source==SETTINGS_LAST_VERIFIED&&!settings_rank_sync_ready(&s,22000));
 assert(settings_note(&s,1,23000)&&settings_rank_sync_ready(&s,23000));
 assert(settings_note(&s,0,23001)&&!settings_rank_sync_ready(&s,23001));
 assert(settings_note(&s,1,24000)&&settings_rank_sync_ready(&s,24000));
 puts("PASS MCM rank policy: default, fresh, expired, lost, restored; XP tier thresholds unchanged");
}
int main(void){test_settings_rank_policy();assert(rank_for_xp(0)==0);assert(rank_for_xp(2999)==0);assert(rank_for_xp(3000)==1);assert(rank_for_xp(7999)==1);assert(rank_for_xp(8000)==2);assert(rank_for_xp(16999)==2);assert(rank_for_xp(17000)==3);assert(rank_for_xp(18022)==3);assert(rank_for_xp(24000)==3);assert(rank_for_xp(UINT64_MAX)==3);for(int i=0;i<4;i++)for(D j=0;j<4;j++)assert(rank_needs_command(i,j)==((D)i!=j));assert(!rank_needs_command(255,3));assert(!rank_needs_command(-1,3));assert(!rank_needs_command(0,4));puts("PASS rank mapping and command gating");}
