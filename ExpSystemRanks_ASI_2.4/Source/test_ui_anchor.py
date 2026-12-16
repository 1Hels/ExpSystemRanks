#!/usr/bin/env python3
"""Actual old/current anchor scan with synthetic registry objects.
Tests growth, replaced chunks and failed observation without a real UE process."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"reflection.inc").read_text()
body=s[s.index("static int ui_anchor_reject("):s.index('#include "metadata_scan.inc"')]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
#define __try if(1)
#define __except(x) else
static Binding ui_pending_page={1},ui_pending_tree={2},ui_pending_sample,ui_pending_panel,ui_pending_artifact,upage,ui_active_view;
static D ui_anchor_cursor,ui_anchor_limit;
static U ui_anchor_chunks,ui_anchor_started,ui_anchor_seen[1024];
static int metadata_page_requested,ui_anchor_conflict,ui_active_view_conflict,ui_active_view_closed,names_ok=1;
static U image=0x10000,chunk=0x200000,chunks=0x12000,clock_ms=1000;
static struct {U gobj;} cfg={0x1000};
#define profile (&cfg)
static unsigned char items[24*512],objects[4][64];
static D count=8192,reads,mode,clock_calls,commits,found,resets;static U sample_identity;static unsigned bad_final,bad_slice,final_chunk_seen;
static U obj(unsigned i){return (U)(uintptr_t)objects[i];}
static D index_of(unsigned i){return i==3?8192:8191-i;}
static void w32(void*p,D v){memcpy(p,&v,4);}static void w64(void*p,U v){memcpy(p,&v,8);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static U q(U a){if(a==0x11010)return chunks;if(a==chunks)return chunk;return 0;}
static D d(U a){if(a==0x11024)return count;if(a==0x11020)return 16384;if(a==0x1102c)return 1;return 0;}
static int rd(U a,void*out,U n){
 memset(out,0,n);
 if(a==0x11010&&n==32){w64(out,chunks);w32((char*)out+16,16384);w32((char*)out+20,count);w32((char*)out+24,1);w32((char*)out+28,1);unsigned bad=final_chunk_seen?bad_final:(ui_anchor_cursor==4096&&reads==4096?bad_slice:0);if(bad==1)w32((char*)out+16,count-1);if(bad==2)w32((char*)out+28,0);if(bad==3)w32((char*)out+24,1025);if(bad==4)w32((char*)out+28,2);if(bad==5)w32((char*)out+16,16000001);return 1;}
 if(a>=chunk&&a<chunk+24ULL*count&&n%24==0){
  reads+=n/24;if(mode==1)return 0;D first=(D)((a-chunk)/24);
  for(unsigned i=0;i<4;i++){D idx=index_of(i);if(idx>=first&&idx<first+n/24)w64((char*)out+24ULL*(idx-first),obj(i));}return 1;
 }
 for(unsigned i=0;i<4;i++)if(a>=obj(i)&&a+n<=obj(i)+64){if(mode==2&&a==obj(i)+0x20)return 0;memcpy(out,(void*)(uintptr_t)a,n);return 1;}
 if(n==8){if(a==chunks&&ui_anchor_chunks&&!ui_anchor_cursor)final_chunk_seen=1;w64(out,q(a));return 1;}if(n==4){w32(out,d(a));return 1;}return 0;
}
static U perf_clock(void){return mode==4?++clock_calls*20000:1;}
static U perf_elapsed(U a,U b){return b-a;}
static U GetTickCount64(void){return clock_ms;}
static void str(const char*s){(void)s;}
static int valid_binding(Binding b){return b.obj!=0;}
static int object_valid(U o){return o!=0;}
static int ui_bound(void){return 0;}
static int ui_page_owner_ok(U o){return o==1;}
static U ui_ptr(U o,const char*s){(void)s;return o==1?2:0;}
static int ui_bind_page(U o,D n){(void)o;(void)n;return 0;}
static void ui_pending_reset(void){
 resets++;ui_pending_page=ui_pending_tree=ui_pending_sample=ui_pending_panel=ui_pending_artifact=(Binding){0};
 ui_anchor_cursor=ui_anchor_limit=0;ui_anchor_chunks=ui_anchor_started=0;ui_anchor_conflict=0;found=0;sample_identity=0;
}
static void ui_anchor(U o){
 if(o==obj(0)||o==obj(3)){if(sample_identity&&sample_identity!=o){ui_anchor_conflict=1;return;}sample_identity=o;found|=1;}
 for(unsigned i=1;i<3;i++)if(o==obj(i))found|=1u<<i;
}
static int ui_commit_page(void){if(found!=7||ui_anchor_conflict)return 0;commits++;return 1;}
static void reset(void){
 ui_pending_reset();ui_pending_page=(Binding){1};ui_pending_tree=(Binding){2};
 count=ui_anchor_cursor=8192;chunk=0x200000;chunks=0x12000;clock_ms=1000;reads=mode=clock_calls=commits=found=resets=0;names_ok=1;metadata_page_requested=0;bad_final=bad_slice=final_chunk_seen=0;
 for(unsigned i=0;i<4;i++){w64(objects[i]+0x20,2);w32(objects[i]+0xc,index_of(i));}
}
'''
old=mock+(root/"test_ui_anchor_baseline.inc").read_text()+r'''
int main(void){
 reset();assert(!ui_auto_discover()&&ui_anchor_cursor==4096&&found==7);
 count=8193;assert(ui_auto_discover()&&commits==1&&reads==8192);
 puts("BASELINE NEGATIVE REPRO: fallback ignores registry growth and publishes without checking newly appended conflicting anchor");
}
'''
new=mock+body+r'''
int main(void){
 reset();assert(!ui_auto_discover()&&ui_anchor_cursor==4096&&found==7&&!commits);
 assert(ui_auto_discover()&&commits==1&&reads==8192);
 reset();assert(!ui_auto_discover());count=8193;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj&&metadata_page_requested);
 reset();assert(!ui_auto_discover());chunk+=0x10000;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj);
 reset();mode=1;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj);
 reset();mode=2;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj);
 reset();mode=4;assert(!ui_auto_discover()&&reads==64&&!commits&&ui_pending_page.obj);
 reset();count=8193;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj);
 reset();assert(!ui_auto_discover());clock_ms+=60001;assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj);
 reset();ui_active_view_closed=1;assert(!ui_auto_discover()&&!metadata_page_requested&&!commits);
 puts("PASS actual staged anchor fallback: complete-only publication, growth/replacement/read/expiry rejection and bounded step");
}
'''

# The immediate parent already rejects registry growth but accepts
# malformed extent metadata at final publication.
header_checks=r'''
int main(void){
 for(unsigned m=1;m<=5;m++){
  reset();bad_final=m;
  assert(!ui_auto_discover()&&ui_anchor_cursor==4096&&!commits);
#ifdef PRIOR_HEADER
  assert(ui_auto_discover()&&commits==1&&final_chunk_seen);
#else
  assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj&&metadata_page_requested);
  reset();assert(!ui_auto_discover());assert(ui_auto_discover()&&commits==1);
#endif
  reset();bad_slice=m;
#ifdef PRIOR_HEADER
  assert(!ui_auto_discover()&&ui_anchor_cursor==4096&&ui_pending_page.obj&&!metadata_page_requested);
#else
  assert(!ui_auto_discover()&&!commits&&!ui_pending_page.obj&&metadata_page_requested);
#endif
 }
#ifdef PRIOR_HEADER
 puts("BASELINE NEGATIVE REPRO: fallback retains malformed slice and publishes malformed final registry extent");
#else
 puts("PASS actual UI anchor extent validation: reject malformed post-slice/final header and recover");
#endif
 return 0;
}
'''
prior_header="#define PRIOR_HEADER 1\n"+mock+(root/"test_ui_anchor_header_baseline.inc").read_text()+header_checks
checked_header=mock+body+header_checks

with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new),("prior_header",prior_header),("checked_header",checked_header)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
