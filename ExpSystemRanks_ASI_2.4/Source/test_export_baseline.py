#!/usr/bin/env python3
"""Actual prior state export shows its global diagnostic handle redirection.
This is a concurrency design barrier, not a reported race in the old
serialized scheduler. Candidate actual state export is tested by audit_runtime.
"""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned long long U;typedef unsigned D;typedef unsigned short W;typedef void*H;
static H logf=(H)1;
static int write_failed,exported,last_death_enabled,last_actual_rank=-1;
static D last_export_lang,locale_generation,locale_index,rates[47],thresholds[8]={0,2000,3000,5000,8000,12000,17000,24000};
static U last_death_base,last_death_total;
static unsigned char last_death_id[16];
static W statepath[2]={1},temppath[2]={2};
static const W dummy[]={0};
static struct{const char*code;const W*tier[8];}locales[2]={{"en",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}},{"ru",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}}};
static int wrong_log,old_metadata;
static void str(const char*s){if(strstr(s,"edition=ASI\r\nversion=1.0.1\r\n"))old_metadata=1;if(logf==(H)2)wrong_log=1;}
static void dec(U x){(void)x;}
static void metric(const char*s,U x){(void)s;(void)x;}
static D rank_for_xp(U xp){(void)xp;return 0;}
static H CreateFileW(const W*a,D b,D c,void*d,D e,D f,H g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;return (H)2;}
static int CloseHandle(H h){return h==(H)2;}
static int MoveFileExW(const W*a,const W*b,D flags){(void)a;(void)b;(void)flags;return 1;}
'''
check=r'''
int main(void){
 U f[9]={0};export_state(f,1);
 assert(wrong_log&&old_metadata&&logf==(H)1&&exported==2);
 puts("BASELINE NEGATIVE REPRO: export hardcodes ASI and version 1.0.1 without adapter evidence");
 puts("BASELINE NEGATIVE REPRO: state export temporarily redirects global diagnostic handle");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/"test.c";exe=Path(tmp)/"test"
    c.write_text(mock+(root/"test_export_baseline.inc").read_text()+check)
    subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
