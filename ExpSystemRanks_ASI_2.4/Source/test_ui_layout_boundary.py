#!/usr/bin/env python3
"""Actual reflected layout read/write boundary and retirement check, with
synthetic memory/engine calls. Real UE property ABI remains unverified."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
refl=(root/"reflection.inc").read_text()
header=refl[refl.index("static int object_registry_header("):refl.index("static int object_valid(")]
body=header+s[s.index("static int layout_read_override("):s.index("static int layout_same_override(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {float height;unsigned enabled;} LayoutOverride;
enum {UF_HEIGHT,UF_CLEAR_HEIGHT};
static Binding uf[2]={{9000},{9100}},box={1000,2000,6024,7,1,128};
static U image=10000;
static struct {U gobj;} cfg={1000},*profile=&cfg;
static U occupant=1000;static D serial=7;
static unsigned char flag=0x44,meta[4]={1,0,4,4};static float height=370;
static unsigned short param_size=4;
static D height_offset=32,flag_offset=36;
static int mode,reads,valid=1,setters,clears,headers;
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static void w64(unsigned char*p,U x){memcpy(p,&x,8);}
static int valid_binding(Binding b){return valid&&b.obj==box.obj;}
static int derives(U cls,const char*s){return cls==2000&&!strcmp(s,"SizeBox");}
static U findprop(U cls,const char*s){assert(cls==2000);return !strcmp(s,"HeightOverride")?3000:!strcmp(s,"bOverride_HeightOverride")?4000:0;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static void out(void*p,const void*q,U n){memcpy(p,q,n);}
static int rd(U a,void*p,U n){
 if(mode==1)return 0;
 D v=0;U w=0;
 if(a==3000+0x34||a==3000+0x30||a==3000+0x44||a==4000+0x34||a==4000+0x30||a==4000+0x44){
  v=a==3000+0x34?4:a==3000+0x44?height_offset:a==4000+0x44?flag_offset:1;out(p,&v,n);return 1;
 }
 if(a==4000+0x70&&n==4){out(p,meta,n);return 1;}
 if(a==1000+flag_offset&&n==1){unsigned char f=flag;if(mode==2&&++reads==2)f^=4;out(p,&f,n);return 1;}
 if(a==1000+height_offset&&n==4){float h=height;if(mode==3&&++reads==2)h+=1;out(p,&h,n);return 1;}
 if(a==9000+0xb6&&n==2){out(p,&param_size,n);return 1;}
 if(a==11016&&n==32){unsigned char h[32]={0};headers++;w64(h,5000);w32(h+16,16);w32(h+20,8);w32(h+24,1);w32(h+28,1);
  if(mode==5||(mode==8&&headers>1))w32(h+16,4);
  if(mode==6||(mode==9&&headers>1))w32(h+24,0);
  if(mode==7||(mode==10&&headers>1))w32(h+24,1025);
  if(mode==11&&headers>1)w32(h+20,1);
  out(p,h,n);return 1;}
 if(a==11016&&n==8){w=5000;out(p,&w,n);return 1;}
 if(a==11016+0x14&&n==4){v=8;out(p,&v,n);return 1;}
 if(a==11016+0x1c&&n==4){v=1;out(p,&v,n);return 1;}
 if(a==5000&&n==8){w=6000;out(p,&w,n);return 1;}
 if(a==6024&&n==8){w=occupant;if(mode==4&&++reads==2)w=1000;out(p,&w,n);return 1;}
 if(a==6024+0x10&&n==4){out(p,&serial,n);return 1;}
 return 0;
}
static int ui_fn_ok(int i){return i==UF_HEIGHT||i==UF_CLEAR_HEIGHT;}
static int ui_call(int i,U o,void*p){
 assert(o==1000);
 if(i==UF_CLEAR_HEIGHT){assert(!p);clears++;flag&=~4;return 1;}
 assert(i==UF_HEIGHT&&p);setters++;height=param_size==4?*(float*)p:(float)*(double*)p;flag|=4;return 1;
}
'''
checks=r'''
int main(void){
 LayoutOverride v;
 assert(layout_read_override(box,&v)&&v.enabled&&v.height==370);
 flag=0x40;assert(layout_read_override(box,&v)&&!v.enabled);
 flag=0x44;mode=1;assert(!layout_read_override(box,&v));
 mode=2;reads=0;assert(!layout_read_override(box,&v));
 mode=3;reads=0;assert(!layout_read_override(box,&v));
 mode=0;meta[3]=3;assert(!layout_read_override(box,&v));meta[3]=4;
 height_offset=127;assert(!layout_read_override(box,&v));height_offset=32;
 flag_offset=33;assert(!layout_read_override(box,&v));flag_offset=36;
 height=100001;assert(!layout_read_override(box,&v));height=370;
 assert(layout_write_override(box,(LayoutOverride){460,1})&&setters==1&&height==460);
 param_size=8;assert(layout_write_override(box,(LayoutOverride){490,1})&&setters==2&&height==490);
 param_size=16;assert(!layout_write_override(box,(LayoutOverride){500,1})&&setters==2);
 assert(layout_write_override(box,(LayoutOverride){0,0})&&clears==1&&!(flag&4));
 assert(!layout_identity_retired(box));occupant=0;assert(layout_identity_retired(box));
 occupant=1000;serial=8;assert(layout_identity_retired(box));
 serial=7;occupant=0;mode=4;reads=0;assert(!layout_identity_retired(box));
 mode=1;assert(!layout_identity_retired(box));mode=0;
 profile=0;assert(!layout_identity_retired(box));profile=&cfg;
 valid=0;assert(!layout_read_override(box,&v)&&!layout_write_override(box,(LayoutOverride){0,0}));
 puts("PASS actual layout reflected boundary: stable active/unset, malformed fields/masks, torn flag/value, float/double setter, clear, retired versus uncertain identity");
}
'''

retirement_checks=r'''
int main(void){
 occupant=0;
 for(mode=5;mode<=11;mode++){
  headers=reads=0;
#ifdef PRIOR
  assert(layout_identity_retired(box));
#else
  assert(!layout_identity_retired(box));
#endif
 }
 mode=0;headers=reads=0;assert(layout_identity_retired(box));
 occupant=1000;assert(!layout_identity_retired(box));
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: malformed registry extent admitted as retired identity");
#else
 puts("PASS actual retirement proof: malformed initial/final extent and lost index reject, confirmed retirement retained");
#endif
 return 0;
}
'''

with tempfile.TemporaryDirectory() as tmp:
    for label,code in (("layout",mock+body+checks),("prior_retirement","#define PRIOR 1\n"+mock+(root/"test_ui_retirement_baseline.inc").read_text()+retirement_checks),("retirement",mock+body+retirement_checks)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
