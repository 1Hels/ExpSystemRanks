#!/usr/bin/env python3
"""Replay actual external source readers on stable headers and changing data.
Mocked memory boundaries; no game timing or multi-manager atomicity claim."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
q=s[s.index("static int quests_at("):s.index("/* Map candidate counters")]
m=s[s.index("static int map_probe_at("):s.index('#include "external_layout_policy.h"')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding managers[3]={{0},{0},{0x60000,1,1,1,1,0x2a8}};
static struct {U quest,quest_ins;} profile_data={0x1000,0x100};
static const void *unused;
#define profile (&profile_data)
static U image=0x10000;
static unsigned char quest_records[128*1024],quest_bits[128],maprows[4096*64],mapstates[4096];
static D mapkeys[4096];
static unsigned mode,qr,br,mr,marker_reads;
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static void w64(unsigned char*p,U x){memcpy(p,&x,8);}
static U q(U a){if(a==0x11000)return 0x30000;if(a==0x30010)return 0x31000;return 0;}
static D d(U a){return a==0x31058?0x680:0;}
static int valid_binding(Binding b){return b.obj==0x60000&&mode!=9;}
static int executable(U a){return a==0x20000;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int prefix(const char*a,const char*b){return !strncmp(a,b,strlen(b));}
static int mainquest(const char*s){return !strcmp(s,"main");}
static int region_name(const char*s){return !strcmp(s,"region");}
static int sid(U base,D id,char*s){assert(base==image);if(id==1)strcpy(s,"main");else strcpy(s,"sid_locations_loc_fixture");return id!=0;}
static int rd(U a,void*out,U n){
 unsigned char *b=out;memset(b,0,n);
 if(n==7&&a>=0x10100&&a<=0x10214){b[0]=0x48;b[1]=0x8b;b[2]=0x0d;w32(b+3,(D)(0x11000-a-7));return 1;}
 if(a==0x30398&&n==80){w64(b,0x40000);w32(b+16,2);w32(b+20,2);w32(b+48,2);if(mode==2)w64(b+40,0x50000);else b[24]=3;return 1;}
 if(a==0x40000&&n==256){w32(b,1);b[16]=(mode==10)?1:2;w32(b+128,2);b[144]=(mode==10)?1:((mode==1&&qr)?2:0);if(mode==3&&qr)b[40]=99;qr++;return 1;}
 if(a==0x50000&&n==4){b[0]=br++?1:3;return 1;}
 if(a==0x60180&&n==16){w64(b,0x70000);w32(b+8,100);w32(b+12,100);return 1;}
 if(a==0x70000&&n==6400){for(D i=0;i<100;i++){w64(b+i*64,0x20000);w64(b+i*64+8,0x80000+256*i);}
  if(mr&&mode==4)w64(b+8,0x80100);if(mr&&mode==6)b[30]=42;mr++;return 1;}
 if(a>=0x80000&&a<0x86400){
  D i=(D)((a-0x80000)/256);D off=(D)((a-0x80000)%256);
  if(off==0&&n==152){w64(b+0x68,0x20000);b[0x80]=3;b[0x81]=13;w32(b+0x90,i+2);marker_reads++;return 1;}
  if(off==0x68&&n==44){w64(b,0x20000);b[0x18]=(mode==5&&i==0)?2:3;b[0x19]=13;w32(b+0x28,i+2);return 1;}
 }
 return 0;
}
static void reset(unsigned x){mode=x;qr=br=mr=marker_reads=0;}
'''
baseline=mock+(root/"test_external_snapshot_baseline.inc").read_text()+r'''
int main(void){
 U out[3];reset(1);assert(quests_at(out,0x398,0)&&out[0]==1);
 reset(2);assert(quests_at(out,0x398,0));
 reset(4);assert(map_probe_at(out,0x180)&&out[1]==100);
 reset(5);assert(map_probe_at(out,0x180)&&out[1]==100);
 puts("BASELINE NEGATIVE REPRO: unchanged source headers accepted changed quest payload/bitmap and map pointer/state");
}
'''
candidate=mock+q+m+r'''
int main(void){
 U out[3];reset(0);assert(quests_at(out,0x398,0)&&out[0]==1&&out[1]==0);
 reset(1);assert(!quests_at(out,0x398,0));reset(2);assert(!quests_at(out,0x398,0));
 reset(3);assert(quests_at(out,0x398,0)&&out[0]==1);
 reset(0);assert(map_probe_at(out,0x180)&&out[1]==100);
 reset(4);assert(!map_probe_at(out,0x180));reset(5);assert(!map_probe_at(out,0x180));
 reset(6);assert(map_probe_at(out,0x180)&&out[1]==100);
 reset(9);assert(!map_probe_at(out,0x180));
 reset(10);assert(quests_at(out,0x398,0)&&out[0]==0&&out[1]==0);
 puts("PASS actual quest/map readers reject changed XP-relevant fields, accept stable and irrelevant-only changes");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",baseline),("candidate",candidate)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
