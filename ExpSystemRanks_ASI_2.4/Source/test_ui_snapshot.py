from pathlib import Path
import tempfile, subprocess
p=Path(__file__).parent
ui=(p/'ui.inc').read_text()
def extract(start,end): return ui[ui.index(start):ui.index(end,ui.index(start))]
common=r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D; typedef uint64_t U; typedef uint16_t W;
typedef struct {U obj;} Binding;
static Binding utext[4]={{1},{2},{3},{4}};
static U lastxp,ui_lastxp,ui_jobxp;
static D thresholds[8]={0,100,200,300,400,500,600,700},committed_generation,locale_generation,locale_index;
static D ui_lasttier,ui_lastgen,ui_lastlang;
static int ui_job_ready,ui_last_ready=-1;
static int valid_binding(Binding b){return b.obj!=0;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void str(const char*s){(void)s;}
static U GetTickCount64(void){return 1;}
static W text[4][64];
static int ui_set(int i,U o,const W*s){(void)o;unsigned j=0;while(s[j]&&j<63){text[i][j]=s[j];j++;}text[i][j]=0;return 1;}
static const W l[]={65,0},l2[]={66,0};
static struct {const W*rank,*xp,*tier[8];} locales[2]={{l,l,{l,l,l,l,l,l,l,l}},{l2,l2,{l2,l2,l2,l2,l2,l2,l2,l2}}};
static void ui_num(W*b,int*n,U x){W r[32];int k=0;do{r[k++]=(W)('0'+x%10);x/=10;}while(x);while(k)b[(*n)++]=r[--k];}
static int eqascii(const W*s,const char*t){while(*s&&*t)if(*s++!=(unsigned char)*t++)return 0;return !*s&&!*t;}
"""
old=common+(p/'test_ui_snapshot_baseline.inc').read_text()+r"""
int main(void){
 lastxp=150;ui_jobxp=lastxp;ui_job_ready=1;committed_generation=1;
 thresholds[2]=120;committed_generation=2;
 assert(ui_update(ui_jobxp,1));
 assert(ui_lasttier==3&&ui_lastgen==2&&eqascii(text[3],"150 / 300"));
 puts("BASELINE NEGATIVE REPRO: queued UI XP mixed with later threshold and generation");
}
"""
new=common+r"""
static D ui_job_thresholds[8],ui_job_generation,ui_locale_index,ui_locale_generation;
static int ui_data_ready(void){return 1;}
static int esr_ui_values_dirty(int a,int b,U c,U d,D e,D f,D g,D h){return a!=b||c!=d||e!=f||g!=h;}
"""+extract('static void ui_capture_job_data(void){','static int ui_bound(void){')+extract('static int ui_update(U xp,int fresh){','/* Walk the native WidgetTree')+r"""
int main(void){
 lastxp=150;committed_generation=1;ui_capture_job_data();
 thresholds[2]=120;lastxp=180;committed_generation=2;
 assert(ui_job_values_dirty(1));assert(ui_update(ui_jobxp,1));
 assert(ui_lasttier==2&&ui_lastgen==1&&eqascii(text[3],"150 / 200"));
 assert(!ui_job_values_dirty(1));
 ui_locale_index=1;ui_locale_generation=1;
 assert(locale_index==0&&locale_generation==0);
 assert(ui_job_values_dirty(1));assert(ui_update(ui_jobxp,0));assert(text[0][0]==66);
 ui_publish_locale();assert(locale_index==1&&locale_generation==1);
 ui_capture_job_data();assert(ui_update(ui_jobxp,0));
 assert(ui_lasttier==3&&ui_lastgen==2&&eqascii(text[3],"180 / 300"));
 puts("PASS actual UI snapshot, dirty check, and locale handoff");
}
"""
with tempfile.TemporaryDirectory() as d:
 for n,s in [('baseline',old),('candidate',new)]:
  c=Path(d)/f'{n}.c';c.write_text(s);exe=Path(d)/n
  subprocess.run(['clang','-O1','-g','-fsanitize=address,undefined',str(c),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
