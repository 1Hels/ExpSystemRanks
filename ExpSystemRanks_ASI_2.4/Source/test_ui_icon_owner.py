#!/usr/bin/env python3
"""Actual old/current icon import context admission; synthetic texture call."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=next(l for l in s.splitlines() if l.startswith("static U icon_import("))
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;typedef uint16_t W;
typedef struct {U obj;} Binding;
typedef struct {W*data;int num,cap;} FString;
enum{UF_IMPORT,UF_COUNT};
static Binding icon_cache[9],uf[UF_COUNT]={{100}},rank_pc={77};
static W path[]=L"C:\\Game\\ExpSystemRanks.log";
static U selected=88,last_world;static unsigned calls,owner_reads,loss;
static U ui_owner_controller(void){owner_reads++;return loss&&owner_reads>1?0:selected;}
static int valid_binding(Binding b){return b.obj!=0;}
static int object_valid(U o){return o!=0;}
static Binding capture_binding(U o){return (Binding){o};}
static int ui_fn_ok(int i){return i==UF_IMPORT;}
static U findprop(U f,const char*s){(void)f;return !strcmp(s,"WorldContextObject")?1000:!strcmp(s,"Filename")?2000:!strcmp(s,"ReturnValue")?3000:0;}
static D d(U a){if(a==1000+0x34||a==3000+0x34)return 8;if(a==2000+0x34)return 16;if(a==2000+0x44)return 8;if(a==3000+0x44)return 24;return 0;}
static U q(U a){(void)a;return 1;}
static int derives(U cls,const char*s){return cls==1&&!strcmp(s,"Texture2D");}
static U ui_cdo(int i){(void)i;return 1;}
static int ui_call(int i,U o,void*p){
 assert(i==UF_IMPORT&&o==1);calls++;
 struct {U world;FString file;U result;} *v=p;last_world=v->world;assert(v->file.num==v->file.cap&&v->file.data[v->file.num-1]==0);
 v->result=99;return 1;
}
static void str(const char*s){(void)s;}static void metric(const char*s,U v){(void)s;(void)v;}
'''
checks=r'''
int main(void){
 assert(icon_import(0)==99&&calls==1);
#ifdef BASELINE
 assert(last_world==77);
 puts("BASELINE NEGATIVE REPRO: icon import uses stale rank controller rather than selected PDA owner");
#else
 assert(last_world==88);
 assert(icon_import(0)==99&&calls==1);
 selected=0;assert(!icon_import(0)&&!icon_import(1)&&calls==1);
 selected=88;loss=1;owner_reads=0;assert(!icon_import(1)&&calls==1);
 loss=0;assert(icon_import(1)==99&&calls==2&&last_world==88);
 assert(!icon_import(-1)&&!icon_import(9));
 puts("PASS actual icon import uses selected PDA context, rejects loss before invocation and absent owner");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_ui_icon_owner_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+checks)
        subprocess.run(["clang","-O1","-g","-fshort-wchar","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


# The production path buffer has spare capacity; this exact-sized fixture
# proves the loop respects its declared scan limit without reading index 990.
a=mock.index("static W path[]=");b=mock.index(";",a)
bound_mock=mock[:a]+"static W path[990];"+mock[b+1:]
bound_check=r'''
int main(void){
 for(unsigned i=0;i<990;i++)path[i]='x';path[1]=0x5c;
 assert(icon_import(0)==99&&calls==1);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_bound",(root/"test_icon_path_bound_baseline.inc").read_text()),("bound_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(bound_mock+source+"\n"+bound_check)
  subprocess.run(["clang","-O0","-g","-fshort-wchar","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  result=subprocess.run([str(exe)],capture_output=True,text=True)
  if label=="prior_bound":
   assert result.returncode and ("global-buffer-overflow" in result.stderr or "index 990 out of bounds" in result.stderr),result.stderr
   print("BASELINE NEGATIVE REPRO: icon path scans index at exclusive cap (exact-sized synthetic buffer)")
  else:
   assert result.returncode==0,result.stderr
   print("PASS actual icon path exclusive scan bound")
