#!/usr/bin/env python3
"""Actual old full source scan and budgeted candidate. No engine timing claim."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("typedef struct {\n int active;\n U chunks,started,seen_chunks"):s.index('#include "reflection.inc"')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding managers[3];
static const char*manager_names[]={"SaveLoadManager","TimeManager","WorldMapManager"};
static const D manager_sizes[]={0x260,0x138,0x2a8};
static struct{U gobj;}cfg={0x1000};
#define profile (&cfg)
static unsigned char items[24*512];
static U bound,boundcls,bounditem;static D boundserial,boundindex,reject_count;
static int scan_incomplete,names_ok=1;
static unsigned count=8192,chunk_reads,objects_read,holds,clock_mode,fail_name,fail_read,duplicate,clock_calls;
static U chunk=0x200000,clock_ms=1000;
static unsigned header_reads,bad_header_at,bad_header_mode;
static void field(const char*s,U x){(void)s;(void)x;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void hex(U x){(void)x;}
static void str(const char*s){(void)s;}
static void hold_xp(const char*s){(void)s;holds++;}
static void snapshot(U o,U c,D s){(void)o;(void)c;(void)s;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static U GetTickCount64(void){return clock_ms;}
static U perf_clock(void){return clock_mode?++clock_calls*20000:1;}
static U perf_elapsed(U a,U b){return b-a;}
static void w32(void*p,D v){memcpy(p,&v,4);}
static void w64(void*p,U v){memcpy(p,&v,8);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static U obj(unsigned i){return 0x400000+0x1000*i;}
static U cls(unsigned i){return 0x500000+0x1000*i;}
static D ix(unsigned k){return k==4?8191:4092+k;}
static U q(U a){
 if(a==0x11010)return 0x12000;if(a==0x12000)return chunk;
 for(unsigned k=0;k<5;k++){if(a==obj(k)+0x10)return cls(k);if(a==cls(k))return 0x600000;if(a==cls(k)+0x18)return k==4?4:k+1;}
 return 0;
}
static D d(U a){
 if(a==0x11024)return count;if(a==0x11020)return 16384;if(a==0x11028||a==0x1102c)return 1;
 for(unsigned k=0;k<5;k++){if(a==obj(k)+0xc)return ix(k);if(a==cls(k)+0x58)return k>=3?0x830:manager_sizes[k];if(a==chunk+24ULL*ix(k)+0x10)return 1;}
 return 0;
}
static int name(U id,char*out){if(fail_name&&id==4)return 0;strcpy(out,id>=4?"AnalyticsManager":manager_names[id-1]);return 1;}
static int valid_binding(Binding b){return b.obj&&b.item>=chunk&&b.item<chunk+24ULL*count;}
static int rd(U a,void*out,U n){
 memset(out,0,n);
 if(a==0x11010&&n==32){w64(out,0x12000);w32((char*)out+16,16384);w32((char*)out+20,count);w32((char*)out+24,1);w32((char*)out+28,1);header_reads++;if(header_reads==bad_header_at){if(bad_header_mode==1)w32((char*)out+16,count-1);if(bad_header_mode==2)w32((char*)out+28,0);if(bad_header_mode==3)w32((char*)out+24,1025);if(bad_header_mode==4)w32((char*)out+28,2);if(bad_header_mode==5)w32((char*)out+16,16000001);if(bad_header_mode==6){w32((char*)out+16,131072);w32((char*)out+20,65537);}}return 1;}
 if(a>=chunk&&a<chunk+24ULL*count&&n%24==0){chunk_reads++;objects_read+=n/24;if(fail_read)return 0;D first=(D)((a-chunk)/24);
  for(unsigned k=0;k<(duplicate?5:4);k++)if(ix(k)>=first&&ix(k)<first+n/24)w64((char*)out+24ULL*(ix(k)-first),obj(k));
  return 1;}
 if(n==16){for(unsigned k=0;k<5;k++)if(a==obj(k)+8){w32((char*)out,0);w32((char*)out+4,ix(k));w64((char*)out+8,cls(k));return 1;}return 0;}
 if(n==4){w32(out,d(a));return 1;}if(n==8){w64(out,q(a));return 1;}return 0;
}
'''
old=mock+(root/"test_manager_scan_baseline.inc").read_text()+r'''
int main(void){assert(scan(0x10000)&&bound==obj(3)&&objects_read==8192);
 puts("BASELINE NEGATIVE REPRO: actual source scan reads full 8192-item registry in one worker iteration");}
'''
new=mock+body+r'''
static void reset(void){manager_scan=(ManagerScan){0};bound=0;for(int i=0;i<3;i++)managers[i]=(Binding){0};objects_read=chunk_reads=holds=clock_mode=fail_name=fail_read=duplicate=clock_calls=0;scan_incomplete=0;count=8192;chunk=0x200000;header_reads=bad_header_at=bad_header_mode=0;
#ifndef PRIOR_HEADER
manager_class_cache_clear();
#endif
}
int main(void){
 reset();assert(!scan(0x10000)&&manager_scan.active&&objects_read==4096&&!bound&&!managers[0].obj);
 assert(scan(0x10000)&&!manager_scan.active&&bound==obj(3)&&managers[0].obj==obj(0)&&objects_read==8192);
 reset();duplicate=1;assert(!scan(0x10000)&&!bound);assert(scan(0x10000)&&!bound&&!manager_scan.active&&managers[0].obj);
 reset();assert(!scan(0x10000));chunk+=0x10000;assert(!scan(0x10000)&&scan_incomplete&&!bound&&!manager_scan.active);
 reset();fail_name=1;assert(!scan(0x10000)&&scan_incomplete&&!bound&&!manager_scan.active);
 reset();clock_mode=1;assert(!scan(0x10000)&&manager_scan.active&&objects_read==64&&!bound);
 reset();fail_read=1;assert(!scan(0x10000)&&scan_incomplete&&!bound);
 reset();assert(!scan(0x10000));count=8193;assert(!scan(0x10000)&&manager_scan.active&&!bound);assert(scan(0x10000)&&bound==obj(3)&&!manager_scan.active);
 puts("PASS actual sliced manager discovery: item/time budget, no partial publish, duplicate/replaced chunk/name/read failure rejected, registry growth");
}
'''

# The immediate parent already slices discovery, but incompletely validates
# its header at both post-slice and final publication boundaries.
reset=new[new.index("static void reset(void)"):new.index("int main(void)",new.index("static void reset(void)"))]
checks=r'''
int main(void){
 for(unsigned phase=4;phase<=5;phase++){
  for(unsigned mode=1;mode<=5;mode++){
   reset();bound=0xdead;managers[0].obj=0xbeef;
   bad_header_at=phase;bad_header_mode=mode;
   assert(!scan(0x10000)&&manager_scan.active);
#ifdef PRIOR_HEADER
   assert(scan(0x10000)&&bound==obj(3)&&!scan_incomplete);
#else
   assert(!scan(0x10000)&&scan_incomplete&&!manager_scan.active);
   assert(bound==0xdead&&managers[0].obj==0xbeef);
   bad_header_at=0;assert(!scan(0x10000));assert(scan(0x10000)&&bound==obj(3));
#endif
  }
 }
 reset();bad_header_at=4;bad_header_mode=6;
 assert(!scan(0x10000));
#ifdef PRIOR_HEADER
 assert(!scan(0x10000)&&manager_scan.active&&!scan_incomplete);
#else
 assert(!scan(0x10000)&&!manager_scan.active&&scan_incomplete&&!bound);
 bad_header_at=0;assert(!scan(0x10000));assert(scan(0x10000)&&bound==obj(3));
#endif
#ifdef PRIOR_HEADER
 puts("BASELINE NEGATIVE REPRO: staged manager scan admits malformed post-slice/final header and defers invalid growth");
#else
 puts("PASS actual manager scan header validation: post-slice/final extent, retained binding and valid recovery");
#endif
}
'''
prior_header="#define PRIOR_HEADER 1\n"+mock+(root/"test_manager_header_baseline.inc").read_text()+reset+checks
checked_header=mock+body+reset+checks

with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new),("prior_header",prior_header),("checked_header",checked_header)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
