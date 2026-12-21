#!/usr/bin/env python3
"""Exercise the actual Tick resolver with a bounded host-side memory mock."""
from pathlib import Path
import subprocess
import tempfile
root = Path(__file__).parent
source = (root / "dispatch.inc").read_text()
start = source.index('#include "tick_slot_policy.h"')
end = source.index("/* Diagnostic only:", start)
body = source[start:end]
mock = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef unsigned long long U;
typedef unsigned D;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U image_table[256],clone_table[256],engine[8],klass[64],cdo[8],pointer_slot[1];
static unsigned char code[256][16];
static Binding rank_engine;
static U tick_cache_hits,tick_cache_misses,tick_cache_full,clock_ms;
static unsigned reads,page_checks;
static int inside(U a,U n,const void *base,U size){
 U b=(U)(uintptr_t)base;return a>=b&&n<=size&&a-b<=size-n;
}
static int rd(U a,void *out,U n){
 reads++;
 if(!inside(a,n,image_table,sizeof(image_table))&&!inside(a,n,clone_table,sizeof(clone_table))&&
    !inside(a,n,engine,sizeof(engine))&&!inside(a,n,klass,sizeof(klass))&&
    !inside(a,n,cdo,sizeof(cdo))&&!inside(a,n,pointer_slot,sizeof(pointer_slot))&&!inside(a,n,code,sizeof(code)))return 0;
 memcpy(out,(void*)(uintptr_t)a,(size_t)n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static D u32(const unsigned char *p){D v;memcpy(&v,p,4);return v;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static int code_page(U a){page_checks++;return inside(a,1,code,sizeof(code));}
static int executable(U a){return inside(a,1,image_table,sizeof(image_table))||inside(a,1,code,sizeof(code));}
static int valid_binding(Binding b){return b.obj==(U)(uintptr_t)engine&&b.cls==(U)(uintptr_t)klass&&b.item==13;}
static U GetTickCount64(void){return clock_ms;}
static void str(const char *s){(void)s;}
static void metric(const char *s,U v){(void)s;(void)v;}
static void field(const char *s,U v){(void)s;(void)v;}
'''
check = r'''
static int prior_tick_signature_ok(const unsigned char*b){
 static const unsigned char tail[]={0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 return samebytes(b+5,tail,sizeof(tail));
}
int main(void){
 U vt=(U)(uintptr_t)image_table,entry=(U)(uintptr_t)code[97],slot=0,original=0;
 engine[0]=vt;rank_engine=(Binding){(U)(uintptr_t)engine,(U)(uintptr_t)klass,13,1,2,64};
 for(unsigned i=0;i<120;i++)image_table[i]=(U)(uintptr_t)code[i];
 clock_ms=100;assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(slot==vt+97*8&&original==entry&&tick_cache_full==1);
 reads=page_checks=0;clock_ms=101;
 assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(tick_cache_hits==1&&tick_cache_full==1&&reads<10&&page_checks<5);
 image_table[15]=entry;clock_ms=102;
 assert(!resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(tick_cache_misses==1&&tick_cache_full==2);
 image_table[15]=(U)(uintptr_t)code[15];clock_ms=103;
 assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 rank_engine.serial++;clock_ms=104;
 assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(tick_cache_full==4);
 image_table[120]=(U)(uintptr_t)code[120];clock_ms=105;
 assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(tick_cache_full==5&&tick_cache.count==121);
 clock_ms+=60000;assert(resolve_tick_slot(vt,entry,clock_ms,0,&slot,&original));
 assert(tick_cache_full==6);
 assert(resolve_tick_slot(vt,entry,clock_ms,1,&slot,&original));
 assert(tick_cache_full==7);
 /* Exact heap clones retain the complete original validation path. */
 memcpy(clone_table,image_table,sizeof(image_table));
 cdo[0]=vt;cdo[1]=0x10;cdo[2]=rank_engine.cls;
 klass[0x110/8]=(U)(uintptr_t)cdo;engine[0]=(U)(uintptr_t)clone_table;
 assert(resolve_tick_slot(engine[0],entry,clock_ms,0,&slot,&original));
 assert(slot==engine[0]+97*8&&original==entry&&tick_cache.count==0);
 clone_table[0]=entry;assert(!resolve_tick_slot(engine[0],entry,clock_ms,0,&slot,&original));
 /* Hook-aware Tick entry admission (actual production helper): native tail,
    FF25 indirect jump with intact tail from +6 and executable target, and
    negative controls. */
 unsigned char b[32]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 assert(tick_entry_ready(entry,b,1)==1);
 assert(tick_entry_ready(entry,b,0)==0);
 b[7]^=1;assert(tick_entry_ready(entry,b,1)==0);b[7]^=1;
 unsigned char hook[32]={0xff,0x25,0,0,0,0,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 U slot_addr=(U)(uintptr_t)&pointer_slot[0], rel=(U)(slot_addr-(entry+6));memcpy(hook+2,&rel,4);
 pointer_slot[0]=(U)(uintptr_t)code[5];
 assert(prior_tick_signature_ok(b)&&!prior_tick_signature_ok(hook));
 assert(tick_entry_ready(entry,hook,1)==2);
 pointer_slot[0]=0;assert(tick_entry_ready(entry,hook,1)==0);
 pointer_slot[0]=entry;assert(tick_entry_ready(entry,hook,1)==0);
 pointer_slot[0]=(U)(uintptr_t)engine;assert(tick_entry_ready(entry,hook,1)==0);
 pointer_slot[0]=(U)(uintptr_t)code[5];hook[7]^=1;assert(tick_entry_ready(entry,hook,1)==0);hook[7]^=1;
 hook[1]=0x26;assert(tick_entry_ready(entry,hook,1)==0);
 puts("PASS actual Tick cache, changed pointer, recycled owner, boundary, expiry, forced scan, copied vtable and hook-aware FF25 entry admission");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / "tick.c"
    exe = Path(tmp) / "tick"
    c.write_text(mock + "\n" + body + "\n" + check)
    subprocess.run(["clang", "-O1", "-g", "-fsanitize=address,undefined", "-Wall", "-Wextra", "-Werror",
                    "-I", str(root.resolve()), str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
