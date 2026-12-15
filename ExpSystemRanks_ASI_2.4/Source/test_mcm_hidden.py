#!/usr/bin/env python3
"""Actual old/current menu visibility reader, synthetic reflected memory.
An uncertain menu state may not authorize destructive legacy cleanup."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static int mcm_hidden("):s.index("static int mcm_save_array(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static Binding mcm_manager={1000,2000,3000,1,1,64};
static D offset=16,dim=1,size=1;static unsigned char meta[4]={1,0,4,4},flag;
static U fail_at;static unsigned mode,flag_reads,valid=1;
static int valid_binding(Binding b){return valid&&b.obj==1000;}
static int mcm_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static U findprop(U cls,const char*s){return cls==2000&&!strcmp(s,"UI Visible?")?4000:0;}
static int rd(U at,void*out,U n){
 if(at==fail_at)return 0;
 if(at==4000+0x34&&n==4){memcpy(out,&size,4);return 1;}
 if(at==4000+0x30&&n==4){memcpy(out,&dim,4);return 1;}
 if(at==4000+0x44&&n==4){memcpy(out,&offset,4);return 1;}
 if(at==4000+0x70&&n==4){memcpy(out,meta,4);return 1;}
 if(at==1000&&n==1){*(unsigned char*)out=0;return 1;}
 if(at==1000+offset&&n==1){
  unsigned char v=flag;flag_reads++;
  if(mode==1&&flag_reads==2)v^=4;
  if(mode==2&&flag_reads==2)valid=0;
  if(mode==3&&flag_reads==2)mcm_manager.serial++;
  *(unsigned char*)out=v;return 1;
 }
 return 0;
}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static void reset(void){offset=16;size=dim=valid=1;meta[0]=1;meta[1]=0;meta[2]=meta[3]=4;flag=0;fail_at=mode=flag_reads=0;mcm_manager.serial=1;}
'''
checks=r'''
int main(void){
 reset();assert(mcm_hidden());
 reset();flag=4;assert(!mcm_hidden());
 reset();flag=4;fail_at=4000+0x44;
#ifdef BASELINE
 assert(mcm_hidden());
 reset();mode=1;assert(mcm_hidden());
 puts("BASELINE NEGATIVE REPRO: MCM visibility read accepts missing offset and stale first flag");
#else
 assert(!mcm_hidden());
 reset();mode=1;assert(!mcm_hidden());
 reset();mode=2;assert(!mcm_hidden());
 reset();mode=3;assert(!mcm_hidden());
 reset();meta[2]=0;assert(!mcm_hidden());
 reset();meta[2]=255;assert(!mcm_hidden());
 reset();meta[2]=4;meta[3]=255;assert(!mcm_hidden());
 reset();meta[3]=3;assert(!mcm_hidden());
 reset();meta[2]=1;meta[3]=255;assert(mcm_hidden());flag=1;assert(!mcm_hidden());
 reset();offset=64;assert(!mcm_hidden());
 reset();dim=2;assert(!mcm_hidden());
 reset();size=4;assert(!mcm_hidden());
 reset();valid=0;assert(!mcm_hidden());
 reset();fail_at=1016;assert(!mcm_hidden());
 reset();flag=0x40;assert(mcm_hidden());
 puts("PASS actual MCM menu visibility: stable closed/open, checked metadata, mask, torn flag, identity loss/change, native bool and unreadable state");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_mcm_hidden_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
