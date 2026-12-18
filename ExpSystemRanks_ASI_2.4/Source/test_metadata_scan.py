#!/usr/bin/env python3
"""Actual old automatic bootstrap and staged metadata pass. Registry/engine
boundaries mocked. Full F7 diagnostics are not measured by this test."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
enum{UF_CREATE,UF_COUNT};
static const char*ui_funcs[]={"Create"},*ui_owners[]={"WidgetBlueprintLibrary"};
static Binding uf[UF_COUNT];static D uf_matches[UF_COUNT];
static Binding rank_pc,rank_pawn,rank_engine,rank_fn,command_fn,ui_early_pc,ui_early_pawn,ui_manager,mcm_manager,mcm_subsystem,mcm_actor,rebind_pc_hint;
static D rank_pawn_offset,pc_matches,engine_matches,fn_matches,command_matches,ui_early_pawn_offset,ui_manager_matches,mcm_matches,mcm_sub_matches,mcm_actor_matches,rebind_pc_count,rebind_pc_offset;
static U command_cdo;
static struct{U gobj;}cfg={0x1000};
#define profile (&cfg)
static U image=0x10000,chunk=0x200000,hdr_chunks=0x12000,sample_obj=0x1234;
static D count=8192,sample_ser=7,reads,mode,clock_calls,mcm_resets,header_reads;
static int names_ok=1,metadata_page_requested;
static Binding ui_pending_page;
static unsigned char items[24*512];
#define R_CACHE 32768u
static U rkeys[R_CACHE];static unsigned char rtypes[R_CACHE];
static U obj(unsigned i){return 0x400000+0x1000*i;}
static U cls(unsigned i){return 0x500000+0x1000*i;}
static D ix(unsigned i){return i==7?8191:4090+i;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void str(const char*s){(void)s;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int contains(const char*a,const char*b){return strstr(a,b)!=0;}
static int ui_page_owner_ok(U o){(void)o;return 1;}
static int bound_ui=1;static unsigned page_binds;
static int ui_bound(void){return bound_ui;}
static void ui_bind_page(U o,D n){(void)n;page_binds++;ui_pending_page.obj=o;}
static void ui_report_page(void){}
static void ui_lifecycle_candidate(U o,const char*s){(void)o;(void)s;}
static void mcm_reset_candidates(void){mcm_resets++;mcm_manager=mcm_subsystem=mcm_actor=(Binding){0};mcm_matches=mcm_sub_matches=mcm_actor_matches=0;}
static void ui_reset_functions(void){memset(uf,0,sizeof(uf));memset(uf_matches,0,sizeof(uf_matches));}
static Binding capture_binding(U o){
 for(unsigned k=0;k<8;k++){
  if(o==obj(k))return (Binding){o,cls(k),chunk+24ULL*ix(k),1,ix(k),128};
  if(o==cls(k))return (Binding){o,0x880000,0x900000+24*k,1,k,128};
 }
 if(o==0x600000)return (Binding){o,0x610000,0x620000,1,1,128};
 return (Binding){0};
}
static int valid_binding(Binding b){return b.obj&&!(mode==3&&b.obj==cls(0));}
static int ui_controller_valid(Binding a,Binding b,D off){return valid_binding(a)&&valid_binding(b)&&a.obj==obj(3)&&b.obj==0x600000&&off==96;}
static const char* classes[]={"Function","Function","Function","PlayerController","GameEngine","BP_MCM_Manager_C","UIManagerEx","GameEngine"};
static const char* names[]={"GetRank","ExecuteConsoleCommand","Create","Controller","Engine","MCM","Manager","Engine2"};
static int name(U id,char*s){if(id<1||id>8||(mode==2&&id==1))return 0;strcpy(s,classes[id-1]);return 1;}
static int objname(U o,char*s){
 for(unsigned i=0;i<8;i++){if(o==obj(i)){strcpy(s,names[i]);return 1;}if(o==cls(i))return name(i+1,s);}
 if(o==0x700000)strcpy(s,"Obj");else if(o==0x710000)strcpy(s,"KismetSystemLibrary");else if(o==0x720000)strcpy(s,"WidgetBlueprintLibrary");else return 0;return 1;
}
static unsigned rtype(U c){for(unsigned i=0;i<8;i++)if(c==cls(i))return i<3?1:i==3?3:i==4||i==7?5:i==5?6:4;return 0;}
static void ui_capture_fn(U o,const char*a,const char*b){if(eq(a,ui_owners[0])&&eq(b,ui_funcs[0])){uf[0]=capture_binding(o);uf_matches[0]++;}}
static U findprop(U c,const char*s){return c==cls(3)&&eq(s,"Pawn")?0x800000:0;}
static void w32(void*p,D v){memcpy(p,&v,4);}static void w64(void*p,U v){memcpy(p,&v,8);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static U q(U a){
 if(a==0x11010)return 0x12000;if(a==0x12000)return chunk;
 if(a==obj(3)+96)return 0x600000;
 if(a==obj(0)+0x20)return 0x700000;if(a==obj(1)+0x20)return 0x710000;if(a==obj(2)+0x20)return 0x720000;
 if(a==0x710110)return 0x730000;
 for(unsigned k=0;k<8;k++){
  if(a==obj(k)+0x10)return cls(k);if(a==cls(k))return 0x880000;
  if(a==cls(k)+0x18)return k+1;if(a==cls(k)+0x110)return 0;
 }
 return 0;
}
static D d(U a){
 if(a==0x11024)return count;if(a==0x11020)return 16384;if(a==0x11028||a==0x1102c)return 1;
 if(a==0x800034)return 8;if(a==0x800030)return 1;if(a==0x800044)return 96;
 for(unsigned k=0;k<8;k++)if(a==obj(k)+0xc)return ix(k);
 return 0;
}
static int rd(U a,void*out,U n){
 memset(out,0,n);
 if(n==40){
  for(unsigned k=0;k<8;k++)if(a==obj(k)){
   w32((char*)out+0xc,ix(k));w32((char*)out+8,0);w64((char*)out+0x10,cls(k));w64((char*)out+0x18,k+1);
   w64((char*)out+0x20,k==0?(mode==12?0:0x700000):k==1?0x710000:k==2?0x720000:0);return 1;
  }
  return 0;
 }
 if(a==0x11010&&n==32){w64(out,hdr_chunks);w32((char*)out+16,16384);w32((char*)out+20,count);w32((char*)out+24,1);w32((char*)out+28,1);header_reads++;if(header_reads==2){if(mode==6)w32((char*)out+16,count-1);if(mode==7)w32((char*)out+28,0);if(mode==8)w32((char*)out+24,1025);if(mode==9)w32((char*)out+28,2);if(mode==10)w32((char*)out+16,16000001);if(mode==11){w32((char*)out+16,131072);w32((char*)out+20,65537);}}return 1;}
 if(a>=chunk&&a<chunk+24ULL*count&&n%24==0){
  reads+=n/24;if(mode==1)return 0;D first=(D)((a-chunk)/24);
  for(unsigned k=0;k<(mode==4?8:7);k++)if(ix(k)>=first&&ix(k)<first+n/24)w64((char*)out+24ULL*(ix(k)-first),obj(k));
  return 1;
 }
 if(n==4){if(a>=chunk&&a<chunk+24ULL*count){w32(out,sample_ser);return 1;}w32(out,d(a));return 1;}
 if(n==8){if(a>=chunk&&a<chunk+24ULL*count){w64(out,sample_obj);return 1;}w64(out,q(a));return 1;}return 0;
}
static U perf_clock(void){return mode==5?++clock_calls*100000:1;}
static U perf_elapsed(U a,U b){return b-a;}
static __attribute__((unused)) U GetTickCount64(void){return 1000;}
'''
old=mock+(root/"test_metadata_scan_baseline.inc").read_text()+r'''
int main(void){
 ui_bootstrap_probe(1000);assert(reads==8192&&ui_early_pc.obj==obj(3)&&uf[0].obj==obj(2));
 puts("BASELINE NEGATIVE REPRO: actual automatic metadata scan consumes full registry before returning");
}
'''
new=mock+(root/"metadata_scan.inc").read_text()+r'''
static void reset(void){
 for(D i=0;i<META_CACHE;i++)metadata_classes[i].binding.obj=0;
#ifndef PRIOR
 for(D i=0;i<META_OWNER_CACHE;i++)metadata_owners[i]=(MetaOwner){0};
#endif
 metadata_scan.active=0;rank_pc=rank_fn=rank_engine=mcm_manager=ui_manager=(Binding){0};uf[0]=(Binding){0};uf_matches[0]=0;
 pc_matches=fn_matches=engine_matches=mcm_matches=ui_manager_matches=0;
 count=8192;reads=mode=clock_calls=mcm_resets=header_reads=0;chunk=0x200000;
}
static int finish(void){int r=0;for(unsigned i=0;i<20&&!r;i++){header_reads=0;r=metadata_scan_step(1000+i);}return r;}
int main(void){
 reset();rank_fn=(Binding){0xdead};assert(!metadata_scan_step(1000)&&reads==4096&&rank_fn.obj==0xdead&&!uf[0].obj);
 assert(finish()==1&&reads==8192&&rank_fn.obj==obj(0)&&command_fn.obj==obj(1)&&command_cdo==0x730000&&uf[0].obj==obj(2)&&rank_pc.obj==obj(3)&&mcm_manager.obj==obj(5)&&ui_manager.obj==obj(6));
 reset();assert(!metadata_scan_step(1000));chunk+=0x10000;assert(finish()==-1&&!rank_fn.obj);
 reset();mode=2;assert(finish()==-1&&!rank_fn.obj);
 reset();mode=3;assert(finish()==-1&&!rank_fn.obj);
 reset();mode=4;assert(finish()==1&&engine_matches==2&&!rank_engine.obj&&rank_fn.obj==obj(0));
 reset();mode=5;assert(!metadata_scan_step(1000)&&reads==64&&!rank_fn.obj);
 reset();mode=1;assert(finish()==-1&&!rank_fn.obj);
 reset();assert(!metadata_scan_step(1000));count=8193;assert(finish()==1&&reads==8193&&rank_fn.obj==obj(0));
 reset();assert(!metadata_scan_step(1000));
 metadata_classes[32767]=(MetaClass){(Binding){0xdead,0x1,0x2,3,4,5},1,metadata_scan_epoch,0};
 assert(finish()==-1&&!rank_fn.obj&&!rank_pc.obj);
 reset();assert(!metadata_scan_step(1000));
 metadata_classes[32767]=(MetaClass){(Binding){0xdead,0x1,0x2,3,4,5},1,metadata_scan_epoch+1,0};
 assert(finish()==1&&rank_fn.obj==obj(0)&&metadata_classes[32767].binding.obj!=0xdead);
 reset();mode=12;assert(finish()==-1&&!rank_fn.obj);
 reset();{D set=(D)(((0x720000>>4)^(0x720000>>17))&(META_OWNER_SETS-1));
  metadata_owners[set*META_OWNER_WAYS]=(MetaOwner){0x720000,1,metadata_scan_epoch,0};
  assert(!metadata_scan_step(1000));assert(finish()==1&&uf[0].obj==obj(2));}
 reset();MetadataScan pages={0};pages.page=capture_binding(obj(6));pages.pages=2;bound_ui=0;page_binds=0;metadata_page_requested=1;
 assert(metadata_commit(&pages,1000)&&!page_binds&&metadata_page_requested);
 pages.pages=1;assert(metadata_commit(&pages,1001)&&page_binds==1&&!metadata_page_requested&&ui_pending_page.obj==obj(6));
 pages.pages=0;pages.page=(Binding){0};bound_ui=0;metadata_page_requested=1;
 assert(metadata_commit(&pages,1002)&&!metadata_page_requested);
 /* ESR-078 actual production extent probe: sub-threshold stable-menu noise is
    ignored; chunk change or >=256 registry entries requests an early wake;
    invalid headers are never treated as a transition. */
 assert(metadata_registry_changed()==0);
 count=8192+255;assert(metadata_registry_changed()==0);
 count=8192+256;assert(metadata_registry_changed()==1);
 count=8192;hdr_chunks=0x13000;assert(metadata_registry_changed()==1);
 hdr_chunks=0x12000;assert(metadata_registry_changed()==0);
 sample_ser=8;assert(metadata_registry_changed()==1);sample_ser=7;
 sample_obj=0x1235;assert(metadata_registry_changed()==1);sample_obj=0x1234;
 assert(metadata_registry_changed()==0);
 count=20000;assert(metadata_registry_changed()==0);
 count=8192;
 puts("PASS actual staged metadata scan: bounded count/time, retained live state, complete rank/UI/MCM publish, duplicate engine and registry/class/read failures, growth, extent/slot probe; ambiguous pages not bound");
}
'''

# The immediate parent, not the original full-scan baseline, is the negative control.
helper=new[new.index("static void reset(void)"):new.index("int main(void)",new.index("static void reset(void)"))]
boundary=r'''
int main(void){
 for(unsigned m=6;m<=10;m++){
  reset();mode=m;
#ifdef PRIOR
  assert(finish()==1&&rank_fn.obj==obj(0));
#else
  assert(finish()==-1&&!rank_fn.obj&&!rank_pc.obj);
  mode=0;assert(finish()==1&&rank_fn.obj==obj(0));
#endif
 }
 reset();mode=11;
#ifdef PRIOR
 assert(finish()==0&&!rank_fn.obj);
#else
 assert(finish()==-1&&!rank_fn.obj);
 mode=0;assert(finish()==1&&rank_fn.obj==obj(0));
#endif
 reset();assert(!metadata_scan_step(1000));
 {int er=0;for(unsigned i=0;i<20&&!er;i++){header_reads=0;er=metadata_scan_step(70000+i*1000);}
#ifdef PRIOR
  assert(er==-1&&!rank_fn.obj&&!rank_pc.obj);
#else
  assert(er==1&&rank_fn.obj==obj(0)&&rank_pc.obj==obj(3));
#endif
 }
 puts("ESR-030 final registry header and ESR-066 long scan expiry replay passed");
}
'''
prior="#define PRIOR 1\n"+mock+(root/"test_metadata_final_header_baseline.inc").read_text()+helper+boundary
checked=mock+(root/"metadata_scan.inc").read_text()+helper+boundary

with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new),("prior_header",prior),("checked_header",checked)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
