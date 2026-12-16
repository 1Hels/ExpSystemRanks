#!/usr/bin/env python3
"""Actual old/current widget traversal on a synthetic panel tree. Incomplete
or changing observations are not a successful tree enumeration."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("/* Reflected property lookup"):s.index("static int ui_pointer_layout(")]+s[s.index("static int ui_panel_class("):s.index("static D style_brushes")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U child[2]={200,300},slot[2]={400,500};
static unsigned count=2,mode,payload_reads,header_reads;
static int object_valid(U o){return o!=0&&!(mode==2&&o==300);}
static Binding capture_binding(U o){return object_valid(o)?(Binding){o,o==100?1000:2000,o+100,1,1,128}:(Binding){0};}
static int valid_binding(Binding b){return object_valid(b.obj);}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int objname(U cls,char*s){if(mode==7)return 0;strcpy(s,cls==1000?"PanelWidget":"Widget");return 1;}
static U findprop(U cls,const char*s){return cls==1000&&eq(s,"Slots")?9000:0;}
static U ui_ptr(U o,const char*s){return eq(s,"Content")?(o==400?child[0]:o==500?child[1]:0):0;}
static U ui_parent(U o){return mode==8&&o==300?999:100;}
static void w32(void*p,D v){memcpy(p,&v,4);}static void w64(void*p,U v){memcpy(p,&v,8);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static U q(U a){
 if(a==116||a==216||a==316)return a==116?1000:2000;
 if(a==164)return 10000;
 if(a==10000)return 400;
 if(a==10008)return 500;
 return 0;
}
static D d(U a){if(a==9034||a==9000+0x34)return 16;if(a==9000+0x30)return 1;if(a==9000+0x44)return 64;if(a==1000+0x58)return 128;if(a==172||a==176)return count;return 0;}
static int rd(U a,void*out,U n){
 memset(out,0,n);
 if(a==164&&n==16){header_reads++;w64(out,10000);w32((char*)out+8,count);w32((char*)out+12,count+(mode==5&&header_reads>1));return 1;}
 if(a==10000&&n==count*8){payload_reads++;if(mode==3)return 0;for(unsigned i=0;i<count&&i<2;i++)w64((char*)out+i*8,mode==4&&payload_reads>1&&i==1?400:slot[i]);return 1;}
 if(n==4){w32(out,d(a));return 1;}if(n==8){w64(out,q(a));return 1;}return 0;
}
#ifndef OLD_BASELINE
static void ui_prop_cache_clear(void);
#endif
static void reset(void){mode=0;count=2;payload_reads=header_reads=0;child[0]=200;child[1]=300;
#ifndef OLD_BASELINE
ui_prop_cache_clear();
#endif
}
'''
old=mock+(root/"test_ui_walk_baseline.inc").read_text()+r'''
int main(void){
 U out[8];reset();assert(ui_walk(100,out,2)==2);
 child[1]=0;assert(ui_walk(100,out,8)==2);
 puts("BASELINE NEGATIVE REPRO: traversal silently treats truncated capacity and missing child as complete");
}
'''
new=mock+body+r'''
int main(void){
 U out[8];reset();assert(ui_walk(100,out,8)==3&&out[1]==200&&out[2]==300&&payload_reads==2&&header_reads==2);
 reset();assert(ui_walk(100,out,3)==3);
 reset();assert(ui_walk(100,out,2)<0);
 reset();child[1]=0;assert(ui_walk(100,out,8)<0);
 for(unsigned m=2;m<=5;m++){reset();mode=m;assert(ui_walk(100,out,8)<0);}
 reset();child[1]=200;assert(ui_walk(100,out,8)<0);
 reset();mode=7;assert(ui_walk(100,out,8)<0);
 reset();mode=8;assert(ui_walk(100,out,8)<0);
 reset();count=0;assert(ui_walk(100,out,8)==1);
 reset();assert(ui_walk(200,out,8)==1);
 puts("PASS actual widget traversal: complete/leaf/empty panel, capacity, missing child, read failure, changed payload/header, duplicate, unresolved class and wrong parent");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DOLD_BASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
