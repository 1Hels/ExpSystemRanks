#!/usr/bin/env python3
"""Actual prior/current scratch release orchestration, modeled native failures."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static int mcm_tx_release_value("):s.index("static void mcm_cleaner(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint64_t U;typedef uint32_t D;
typedef struct {U data;D num,cap;} McmHeader;
typedef struct {U prop;} McmArray;
typedef struct {McmArray a;McmHeader backup,clean,probe;int have_backup,have_clean,have_probe;} McmTx;
static McmTx mcm_tx[3];
static McmHeader mcm_defaults_backup;
static McmArray mcm_defaults;
static int mcm_defaults_ready,mcm_clean_failed;
static unsigned mode,destroys,logs,invalid_target;
static U order[10];
#define __try if(1)
#define __except(x) else
static int mcm_tx_target_valid(int index){return invalid_target!=(unsigned)(index+1);}
static int mcm_tx_defaults_valid(void){return invalid_target!=4;}
static int mcm_destroy(U p,U a){
 McmHeader *h=(McmHeader*)(uintptr_t)a;assert(p&&h->data);
 order[destroys++]=h->data;
 if(mode==1&&destroys==1)invalid_target=1;
 if(mode==2&&destroys==1)return 0;
 if(mode==3&&destroys==9)invalid_target=4;
 *h=(McmHeader){0};return 1;
}
static void str(const char*s){(void)s;logs++;}
'''
checks=r'''
static void reset(unsigned m){
 mode=m;destroys=logs=invalid_target=mcm_clean_failed=0;
 for(unsigned i=0;i<3;i++)mcm_tx[i]=(McmTx){{i+1},{3*i+3,1,1},{3*i+2,1,1},{3*i+1,1,1},1,1,1};
 mcm_defaults=(McmArray){4};mcm_defaults_backup=(McmHeader){10,1,1};mcm_defaults_ready=1;
}
int main(void){
 reset(0);mcm_tx_release();assert(destroys==10&&!mcm_defaults_ready&&!mcm_clean_failed);
 for(unsigned i=0;i<10;i++)assert(order[i]==i+1);
 for(unsigned m=1;m<=3;m++){
  reset(m);mcm_tx_release();
#ifdef PRIOR
  assert(destroys==10&&!mcm_clean_failed&&!mcm_defaults_ready&&!mcm_tx[0].have_backup);
#else
  assert(mcm_clean_failed&&logs==1&&destroys==(m==3?9:1));
  assert(mcm_defaults_ready&&mcm_defaults_backup.data==10);
  if(m==1)assert(!mcm_tx[0].have_probe&&mcm_tx[0].have_clean&&mcm_tx[0].have_backup);
  if(m==2)assert(mcm_tx[0].have_probe&&mcm_tx[0].probe.data==1&&mcm_tx[0].have_clean);
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: MCM scratch release continues after failed destruction or owner identity loss and discards claims");
#else
 puts("PASS actual MCM scratch release: verified ten destroys, per-value identity check, failed destroy retains claim and latches cleaner");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_mcm_release_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
