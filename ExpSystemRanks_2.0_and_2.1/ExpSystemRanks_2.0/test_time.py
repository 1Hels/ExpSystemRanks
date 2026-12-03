from pathlib import Path
import subprocess,tempfile
s=Path(__file__).with_name('native.c').read_text()
a=s.index('static U64 time_anchor,'); b=s.index('__declspec(dllexport) int luaopen_amp_live_start',a)
h=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U64; typedef unsigned int U32;
static U64 live_n,live_freq=10000000,clock_ticks,commits,time_good,time_bad,time_minute,time_saved_ms,time_session_ms;
static int waiting,time_have;
static float saved_f,session_f;
static int QueryPerformanceCounter(U64 *x){*x=clock_ticks;return 1;}
static int time_read(int i,U32 off,U32 sz,float*v){*v=i?session_f:saved_f;return 1;}
static void ls(const char*s){} static void field(const char*s,U64 v){}
'''
t=r'''
static void sample(U64 wall_ms,float saved,float session){clock_ticks=wall_ms*10000;saved_f=saved;session_f=session;live_n++;time_sample();}
int main(void){
 // Reproduce Beta 2 startup: stale 6051-second session, then actual reset.
 time_reset();sample(0,157016.156f,6051.758f);assert(time_hold&&!time_have);
 for(int i=1;i<15;i++){sample(i*1000,157016.156f,6051.758f+i);assert(time_hold&&!time_have);}
 sample(15000,157016.156f,33.612f);assert(time_hold&&time_have);
 for(int i=1;i<4;i++){sample(15000+i*1000,157016.156f,33.612f+i);assert(time_hold);}
 sample(19000,157016.156f,37.612f);assert(!time_hold&&time_published/3600000==43);
 // Reproduce earlier save rollback, frozen time never releases hold.
 commits++;sample(20000,112236.554f,230.434f);assert(time_hold);
 for(int i=0;i<5;i++){sample(21000+i*1000,112236.554f,230.434f);assert(time_hold);}
 sample(27000,112236.554f,27.705f);assert(time_hold);
 for(int i=1;i<=3;i++)sample(27000+i*1000,112236.554f,27.705f+i);
 assert(!time_hold&&time_published/3600000==31);
 // Legitimate long session on manual rebind: bounded guard, not indefinite.
 time_reset();sample(0,157016.156f,6051.758f);assert(time_hold);
 for(int i=1;i<30;i++){sample(i*1000,157016.156f,6051.758f+i);assert(time_hold);}
 sample(30000,157016.156f,6081.758f);assert(!time_hold&&time_published/3600000==45);
 // A normal short initial session is unchanged, as is ordinary save rebasing.
 time_reset();sample(0,157016.156f,33.612f);assert(!time_hold&&time_published/3600000==43);
 U64 anchor=time_anchor;sample(1000,157050.f,34.612f);assert(time_anchor==anchor&&time_published/3600000==43);
 puts("PASS startup stale-time replay, rollback, long-session fallback, short startup, save baseline");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'time.c';p.write_text(h+s[a:b]+t);exe=p.with_suffix('');subprocess.run(['cc','-O2',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
