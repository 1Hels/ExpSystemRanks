#!/usr/bin/env python3
"""Actual old/current rank, console and widget function admission on synthetic
reflected metadata. No Unreal invocation, no proof of property-type identity."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
dispatch=(root/"dispatch.inc").read_text()
ui=(root/"ui.inc").read_text()
body=dispatch[dispatch.index('#include "parameter_guard.inc"'):dispatch.index("typedef struct {U context; FString command; U player;} RankCommand;")]+ui[ui.index("static int ui_fn_ok(int i)"):ui.index("static U ui_cdo(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls;} Binding;
enum{UF_DESIRED,UF_HEIGHT,UF_INVALIDATE,UF_PREPASS,UF_OTHER,UF_CLEAR_HEIGHT,UF_COUNT};
static Binding rank_fn={0x1000,1},rank_pawn={0x2000,0x3000},command_fn={0x4000,1},uf[UF_COUNT];
static D fn_matches=1,command_matches=1,uf_matches[UF_COUNT];
static U command_cdo=0x5000;
static unsigned short ui_sizes[]={16,4,0,0,16,0},ui_returns[]={0,65535,65535,65535,8,65535};
static unsigned char mem[0x10000];static U fail_at;
static unsigned cdo_mode,cdo_validations,cdo_reads,owner_reads,class_reads;
static int rd(U a,void*out,U n){if(a==fail_at||a>=sizeof(mem)||n>sizeof(mem)-a)return 0;memcpy(out,mem+a,n);if(n==8){U changed=0xdead;if((a==0x6110&&++cdo_reads>1&&cdo_mode==3)||(a==0x4020&&++owner_reads>1&&cdo_mode==4)||(a==0x5010&&++class_reads>1&&cdo_mode==5))memcpy(out,&changed,8);}return 1;}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static unsigned short r16(U a){unsigned short v=0;rd(a,&v,2);return v;}
static int valid_binding(Binding b){return b.obj!=0;}
static int object_valid(U o){return o==0x5000&&cdo_mode!=1&&!(cdo_mode==2&&++cdo_validations>1);}
static int owner_matches(U a,U b){return a==b;}
static int code_page(U a){return a==0x9999;}
static void w16(U a,unsigned short v){memcpy(mem+a,&v,2);}
static void w32(U a,D v){memcpy(mem+a,&v,4);}
static void w64(U a,U v){memcpy(mem+a,&v,8);}
static void prop(U p,D off,D size,U flags,U next){w32(p+0x30,1);w32(p+0x34,size);w64(p+0x38,flags);w32(p+0x44,off);w64(p+0x18,next);}
static void func(U f,D flags,unsigned short size,unsigned short ret,U first,U owner){w32(f+0xb0,flags);w16(f+0xb6,size);w16(f+0xb8,ret);w64(f+0x50,first);w64(f+0x20,owner);w64(f+0xd8,0x9999);}
static void reset(void){
 memset(mem,0,sizeof(mem));fail_at=0;fn_matches=command_matches=1;cdo_mode=cdo_validations=cdo_reads=owner_reads=class_reads=0;
 func(0x1000,0x400,1,0,0x7000,0x3000);prop(0x7000,0,1,0x480,0);
 func(0x4000,0x2400,32,65535,0x7100,0x6000);w64(0x6110,0x5000);w64(0x5010,0x6000);
 prop(0x7100,0,8,0x80,0x7200);prop(0x7200,8,16,0x80,0x7300);prop(0x7300,24,8,0x80,0);
 for(int i=0;i<UF_COUNT;i++){uf[i]=(Binding){0x8000,1};uf_matches[i]=1;}
 func(0x8000,0x400,16,8,0x7400,0x3000);prop(0x7400,0,8,0x80,0x7500);prop(0x7500,8,8,0x480,0);
}
'''
old=mock+(root/"test_parameter_baseline.inc").read_text()+r'''
int main(void){
 reset();assert(rank_function_ok()&&command_ok()&&ui_fn_ok(UF_OTHER));
 w64(0x7018,0x7600);prop(0x7600,0,1,0x480,0);assert(rank_function_ok());
 w64(0x7318,0x7700);prop(0x7700,0,8,0x80,0);assert(command_ok());
 prop(0x7500,0,8,0x480,0);assert(ui_fn_ok(UF_OTHER));
 puts("BASELINE NEGATIVE REPRO: rank extra property, console duplicate span and UI overlapping span admitted");
}
'''
new=mock+body+r'''
int main(void){
 reset();assert(rank_function_ok()&&command_ok()&&ui_fn_ok(UF_OTHER));
 w64(0x7018,0x7600);prop(0x7600,0,1,0x480,0);assert(!rank_function_ok());
 reset();fn_matches=2;assert(!rank_function_ok());
 reset();fail_at=0x7018;assert(!rank_function_ok());
 reset();w64(0x7318,0x7700);prop(0x7700,0,8,0x80,0);assert(!command_ok());
 reset();fail_at=0x7318;assert(!command_ok());
 reset();prop(0x7200,8,16,0,0x7300);assert(!command_ok());
 reset();prop(0x7200,8,16,0x480,0x7300);assert(!command_ok());
 reset();prop(0x7500,0,8,0x480,0);assert(!ui_fn_ok(UF_OTHER));
 reset();prop(0x7500,8,8,0x80,0);assert(!ui_fn_ok(UF_OTHER));
 reset();fail_at=0x80b8;assert(!ui_fn_ok(UF_OTHER));
 reset();func(0x8000,0x400,0,65535,0,0x3000);assert(ui_fn_ok(UF_PREPASS)&&ui_fn_ok(UF_CLEAR_HEIGHT));
 reset();func(0x8000,0x400,4,65535,0x7400,0x3000);prop(0x7400,0,4,0x80,0);assert(!ui_fn_ok(UF_CLEAR_HEIGHT));
 reset();func(0x8000,0x400,16,0,0x7400,0x3000);prop(0x7400,0,16,0x480,0);assert(ui_fn_ok(UF_DESIRED));
 reset();func(0x8000,0x400,4,65535,0x7400,0x3000);prop(0x7400,0,4,0x80,0);assert(ui_fn_ok(UF_HEIGHT));
 puts("PASS actual parameter admission: valid rank/command/widget layouts; duplicate/overlap/extra/missing return, failed reads and ambiguous rank refused");
}
'''

# The immediate parent uses checked function spans, but not stable CDO identity.
cdo_checks=r'''
int main(void){
 reset();assert(command_ok());
 for(unsigned m=1;m<=5;m++){
  reset();cdo_mode=m;
#ifdef PRIOR_CDO
  assert(command_ok());
#else
  assert(!command_ok());
  reset();assert(command_ok());
#endif
 }
#ifdef PRIOR_CDO
 puts("BASELINE NEGATIVE REPRO: console admission accepts stale CDO or changed owner/CDO/class");
#else
 puts("PASS actual console CDO admission: registry and owner/CDO/class revalidation, rejection and recovery");
#endif
}
'''
prior_cdo="#define PRIOR_CDO 1\n"+mock+(root/"test_command_cdo_baseline.inc").read_text()+cdo_checks
checked_cdo=mock+body+cdo_checks

with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new),("prior_cdo",prior_cdo),("checked_cdo",checked_cdo)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
