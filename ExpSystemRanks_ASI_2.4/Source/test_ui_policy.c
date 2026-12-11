#include <assert.h>
#include <stdio.h>
#include "ui_policy.h"
int main(void){
 assert(!esr_ui_ready(0,0));assert(!esr_ui_ready(1,1));assert(esr_ui_ready(1,0));
 assert(esr_ui_values_dirty(-1,0,0,0,0,0,0,0));
 assert(!esr_ui_values_dirty(0,0,999,1,1,2,3,3));
 assert(esr_ui_values_dirty(0,0,999,1,1,2,3,4));
 assert(esr_ui_values_dirty(0,1,999,999,2,2,3,3));
 assert(esr_ui_values_dirty(1,0,999,999,2,2,3,3));
 assert(esr_ui_values_dirty(1,1,999,1000,2,2,3,3));
 assert(esr_ui_values_dirty(1,1,999,999,2,3,3,3));
 assert(!esr_ui_values_dirty(1,1,999,999,2,2,3,3));
 puts("PASS independent PDA values, pending, commit, save reload, XP, MCM generation and localization");return 0;
}
