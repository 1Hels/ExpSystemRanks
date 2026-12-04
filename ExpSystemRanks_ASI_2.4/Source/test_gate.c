#include <assert.h>
#include <stdio.h>
typedef unsigned long long U; typedef unsigned long D;
static U lastxp,lastkills,pending_xp,pending_kills;static int xp_have,hold;static D pending_count;
static void str(const char*s){(void)s;}
static void hold_xp(const char*why){if(!hold){str("XP_HOLD ");str(why);str("\r\n");}hold=1;pending_count=0;}
static int new_context;static int new_player_context(void){return new_context;}
#include "xp_gate.inc"
static int sample(U xp,U k){if(!confirm_xp(xp,k))return 0;lastxp=xp;lastkills=k;xp_have=1;return 1;}
int main(void){for(int i=0;i<3;i++)assert(!sample(11056,1077));assert(sample(11056,1077));assert(sample(11060,1078));for(int i=0;i<50;i++)assert(!sample(0,0));assert(lastxp==11060);hold_xp("invalid");for(int i=0;i<3;i++)assert(!sample(10000,1000));assert(sample(10000,1000));assert(lastxp==10000);assert(!sample(9999,999));assert(!sample(9998,998));assert(!sample(9998,998));hold_xp("invalid");for(int i=0;i<3;i++)assert(!sample(9998,998));assert(sample(9998,998));assert(sample(10005,999));for(int i=0;i<3;i++)assert(!sample(0,999));assert(sample(0,999));new_context=1;for(int i=0;i<3;i++)assert(!sample(0,0));assert(sample(0,0));puts("PASS: startup, gain, 50 zero samples on same pawn, rollback, recovery, new campaign with zero kills");}
