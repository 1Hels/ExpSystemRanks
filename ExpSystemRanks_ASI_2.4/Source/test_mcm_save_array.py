#!/usr/bin/env python3
"""Actual old/current save-array resolution; synthetic storage metadata.
No Unreal engine or disk save is accessed."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static int mcm_save_array("):s.index("/* Verified FProperty virtual slots")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {U addr,prop,inner,st;D stride,mo,io,vo;} McmArray;
static Binding mcm_subsystem,nested;
static const char*mcm_savekey="AllSettings";
static unsigned mode,pointer_reads,invalid_nested;
static D offset,size,dim;static U st,fail_at;
static int valid_binding(Binding b){return b.obj&&!(invalid_nested&&b.obj==5000);}
static int mcm_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static U findprop(U cls,const char*s){return cls==2000&&!strcmp(s,"MCMSetting")?4000:0;}
static int rd(U at,void*out,U n){
 if(at==fail_at)return 0;
 if(at==4000+0x44&&n==4){memcpy(out,&offset,4);return 1;}
 if(at==4000+0x34&&n==4){memcpy(out,&size,4);return 1;}
 if(at==4000+0x30&&n==4){memcpy(out,&dim,4);return 1;}
 if(at==4000+0x70&&n==8){memcpy(out,&st,8);return 1;}
 if(at==6000+0x10&&n==8){U v=7000;memcpy(out,&v,8);return 1;}
 if(at==1000+offset&&n==8){U v=5000;if(mode==1&&++pointer_reads==2)v=5500;memcpy(out,&v,8);return 1;}
 return 0;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static int object_valid(U o){return o==6000;}
static int derives(U cls,const char*s){return cls==7000&&!strcmp(s,"ScriptStruct");}
static int mcm_struct_size(U st,D size){return st==6000&&size==64;}
static Binding capture_binding(U o){return o==5000?nested:(Binding){0};}
static int mcm_resolve(U owner,U addr,D size,const char*k,McmArray*out,int diag){
 (void)owner;(void)size;(void)k;(void)diag;
 *out=(McmArray){addr+8,1,2,3,80,0,16,32};
 if(mode==2)mcm_subsystem.serial++;
 if(mode==3)invalid_nested=1;
 return mode!=4;
}
static void str(const char*s){(void)s;}static void prop_list(U a,int b,U c){(void)a;(void)b;(void)c;}
static void reset(int object){
 mcm_subsystem=(Binding){1000,2000,3000,1,1,128};nested=(Binding){5000,8000,9000,2,2,128};
 offset=32;size=object?8:64;dim=1;st=object?0:6000;
 mode=pointer_reads=invalid_nested=0;fail_at=0;
}
'''
checks=r'''
int main(void){
 McmArray a={0};
#ifdef BASELINE
 reset(0);assert(mcm_save_array(&a,0)&&a.addr==1040);
 fail_at=4000+0x44;assert(mcm_save_array(&a,0)&&a.addr==1008);
 reset(1);mode=1;assert(mcm_save_array(&a,0)&&a.addr==5008);
 puts("BASELINE NEGATIVE REPRO: save-array resolver accepts missing offset and does not recheck nested storage");
#else
 Binding storage;
 reset(0);assert(mcm_save_array(&a,0,&storage)&&a.addr==1040&&mcm_same_binding(storage,mcm_subsystem));
 reset(1);assert(mcm_save_array(&a,0,&storage)&&a.addr==5008&&mcm_same_binding(storage,nested));
 reset(0);fail_at=4000+0x44;assert(!mcm_save_array(&a,0,&storage)&&!storage.obj);
 reset(1);mode=1;assert(!mcm_save_array(&a,0,&storage)&&!storage.obj);
 reset(0);mode=2;assert(!mcm_save_array(&a,0,&storage)&&!storage.obj);
 reset(1);mode=2;assert(!mcm_save_array(&a,0,&storage)&&!storage.obj);
 reset(1);mode=3;assert(!mcm_save_array(&a,0,&storage)&&!storage.obj);
 reset(0);mode=4;assert(!mcm_save_array(&a,0,&storage));
 reset(1);offset=125;assert(!mcm_save_array(&a,0,&storage));
 reset(0);dim=2;assert(!mcm_save_array(&a,0,&storage));
 reset(1);fail_at=4000+0x70;assert(!mcm_save_array(&a,0,&storage));
 puts("PASS actual save-array resolver: inline/nested storage, checked metadata, changed pointer or owner and failed resolution rejected");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_mcm_save_array_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
