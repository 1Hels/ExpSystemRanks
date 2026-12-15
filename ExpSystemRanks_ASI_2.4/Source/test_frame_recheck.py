#!/usr/bin/env python3
"""Actual frame-wide verification, mock sparse-map/read boundaries.
Does not assert that engine managers have an atomic shared version."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static int frame_recheck("):s.index("static void progression(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U bound=17,boundcls=1,bounditem=2;
static D boundserial=3,boundindex=4;
static Binding managers[3]={{1},{2},{3}};
static D ids[18],keys[4096],vals[4096],slots;
static const D weights[]={5,10,15,20,25,27,30,35,40,50,55,60,65,70,75,80,85,90};
static unsigned char entries[65536];
static struct {D weight,species,general,kills,artifacts,anomalies,blueprints;} table_live={1,2,3,4,5,6,7};
static unsigned fault;
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static int active(D i){return i<slots;}
static int validate_sid_anchors(void){return fault!=2;}
static int load_player_ready(void){return fault!=10;}
static int valid_binding(Binding b){return b.obj&&!(fault==11&&b.obj==3);}
static int snapmap(U o,D off,D stride,D*n){
 assert(o==17);memset(entries,0,sizeof(entries));
 if(off==1||off==2){slots=18;for(D i=0;i<18;i++){D id=ids[i];if((fault==1&&off==1)||(fault==3&&off==2)){if(i==1)id=ids[2];if(i==2)id=ids[1];}
  /* For species, wrong membership rather than harmless order change. */
  if(fault==3&&off==2&&i==2)id=999;
  w32(entries+i*stride,id);if(off==1)w32(entries+i*stride+4,weights[i]);}}
 else if(off==3){slots=fault==5?1:2;w32(entries,1);w32(entries+4,3);if(slots==2){w32(entries+16,3);w32(entries+20,fault==4?5001:5000);}}
 else if(off==4){slots=2;for(D i=0;i<2;i++){w32(entries+i*stride,keys[i]);w32(entries+i*stride+4,vals[i]);}if(fault==6){w32(entries+4,2);w32(entries+20,1);}}
 else{slots=off==5?2:off==6?3:1;if(fault==7&&off==5)slots++;if(fault==8&&off==7)return 0;}
 *n=slots;return 1;
}
static int extras(U*e){U x[]={1,2,3,4,1,1};memcpy(e,x,sizeof(x));if(fault==9)e[5]++;return 7;}
'''
check=r'''
int main(void){
 U g[14]={0},e[]={1,2,3,4,1,1};g[1]=3;g[3]=5000;
 for(D i=0;i<18;i++)ids[i]=100+i;keys[0]=ids[0];keys[1]=999;vals[0]=1;vals[1]=2;
 assert(frame_recheck(17,g,2,2,3,1,e));
 for(fault=1;fault<=11;fault++)assert(!frame_recheck(17,g,2,2,3,1,e));
 puts("PASS actual frame recheck: changed weight/species/general/kill identity or count, auxiliary sources, context and owners rejected");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock+body+check)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
