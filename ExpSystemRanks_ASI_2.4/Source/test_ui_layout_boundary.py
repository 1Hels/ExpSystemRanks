#!/usr/bin/env python3
"""Actual reflected layout read/write boundary and retirement check, with
synthetic memory/engine calls. Real UE property ABI remains unverified."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static int layout_read_override("):s.index("static int layout_same_override(")]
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
static int mode,reads,valid=1,setters,clears;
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
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock+body+checks)
    subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
