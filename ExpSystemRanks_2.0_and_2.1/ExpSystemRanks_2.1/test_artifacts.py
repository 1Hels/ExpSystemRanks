from pathlib import Path
import subprocess,tempfile,csv
root=Path(__file__).parent
s=(root/'native.c').read_text();a=s.index('static const struct {const char*sid; U32 xp;} esr_artifact_catalog');b=s.index('__declspec(dllexport) int luaopen_esr_report',a)
rows=list(csv.DictReader((root/'ArtifactCatalog_2.0.5.csv').open(encoding='utf-8-sig'),delimiter=';'))
checks='\n'.join('assert(esr_artifact_reward("%s")==%s);'%(r['SID'],r['XP']) for r in rows if r['Status']=='normal')
h=r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef unsigned char B;typedef unsigned int U32;typedef unsigned long long U64;
static int esr_ready=1,sid_anchored=1,reads;
static U64 live_addr=1,live_vtable=2,live_class=3;
static U32 live_slots;static B liveentries[48];
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static U64 u64(B*p){U64 v;memcpy(&v,p,8);return v;}
static U32 u32(B*p){U32 v;memcpy(&v,p,4);return v;}
static int rd(U64 a,B*b,U32 n){memset(b,0,n);memcpy(b,&live_vtable,8);memcpy(b+16,&live_class,8);return 1;}
static int snap(U32 off,U32 stride,U32*count){reads++;assert(stride==12);live_slots=*count=1;U32 id=off==0x4e0?3294735132u:916;memcpy(liveentries,&id,4);return 1;}
static int active_slot(U32 i){return i==0;}
static int read_sid(U32 id,char*s){assert(id==916);strcpy(s,"AArtifactWeirdBall");return 1;}
static void ls(const char*s){fputs(s,stdout);}static void field(const char*s,U64 v){printf(" %s=%llu",s,v);}
'''
t='int main(){'+checks+'\nassert(esr_artifact_reward("ModUnknown")==60);esr_ready=0;esr_artifact_report();assert(reads==0);esr_ready=1;esr_artifact_report();assert(reads==2);return 0;}'
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'t.c';p.write_text(h+s[a:b]+t);subprocess.run(['cc',str(p),'-o',str(p.with_suffix(''))],check=True);out=subprocess.check_output([str(p.with_suffix(''))],text=True);assert 'ARTIFACT_FOUND_KEY id=3294735132' in out;assert 'sid=AArtifactWeirdBall catalog_xp_candidate=150' in out;print(out)
print('PASS 78 catalog entries, unknown fallback, manual report and readiness guard')
