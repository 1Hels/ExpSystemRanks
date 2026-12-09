#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game_profiles.h"
#include "platform_profile.h"
#include "steam_tick_policy.h"
int main(void){
 for(unsigned i=0;i<2;i++){const GameProfile*p=&game_profiles[i];assert(select_profile(p->size,p->stamp,p->checksum)==p);assert(dcr_profile(p->size,p->stamp,p->checksum)==(int)i+1);assert(!select_profile(p->size,p->stamp,p->checksum+1));}
 for(unsigned i=0;i<2;i++){GameProfile p=game_profiles[i];assert(ed_known_layout(&p)==&game_profiles[i]);p.checksum++;p.stamp++;assert(!select_profile(p.size,p.stamp,p.checksum));assert(ed_known_layout(&p)==&game_profiles[i]);p.gobj+=8;assert(!ed_known_layout(&p));}
 unsigned long long base=0x140000000ULL, entry=base+game_profiles[1].tick;
 unsigned char b[32]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0,0xf,0x29,0xbc,0x24,0xd0,0,0,0,0xf,0x29,0xb4,0x24,0xc0};
 assert(steam_tick_kind(base,entry,entry,b,1)==1);assert(!steam_tick_kind(base,entry,entry+1,b,1));
 for(unsigned i=0;i<2;i++){unsigned rel=(unsigned)(base-(i?0xf06c:0xf02c)-entry-5);b[0]=0xe9;for(unsigned j=0;j<4;j++)b[j+1]=(unsigned char)(rel>>(8*j));assert(steam_tick_kind(base,entry,entry,b,1)==2);assert(!steam_tick_kind(base,entry,entry,b,0));assert(!steam_tick_kind(base,entry,entry+1,b,1));b[31]^=1;assert(!steam_tick_kind(base,entry,entry,b,1));b[31]^=1;}
 b[1]++;assert(!steam_tick_kind(base,entry,entry,b,1));puts("PASS exact PE profiles, DCR profile agreement, Steam direct/two observed jump targets and rejection cases");
}
