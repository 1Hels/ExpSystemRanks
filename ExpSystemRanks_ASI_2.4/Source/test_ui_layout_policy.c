#include <assert.h>
#include <stdio.h>
#include "ui_layout_policy.h"
int main(void){
 float t[2]={0,0},x[2]={600,600},y[2]={425,0};
 assert(!esr_layout_targets(t,x,y)&&!t[0]&&!t[1]);
 y[1]=389;assert(esr_layout_targets(t,x,y)&&t[0]==515&&t[1]==479);
 y[0]=515;y[1]=479;assert(esr_layout_targets(t,x,y)&&t[0]==515&&t[1]==479);
 assert(esr_layout_near(515.1f,515)&&!esr_layout_near(425,515));
 assert(esr_layout_retry_ticks(1)==1&&esr_layout_retry_ticks(3)==1&&esr_layout_retry_ticks(4)==5&&esr_layout_retry_ticks(12)==50);
 t[0]=t[1]=0;x[0]=0;assert(!esr_layout_targets(t,x,y));
 puts("PASS paired layout baseline validation, unchanged geometry, idempotent targets, bounded retry");
}
