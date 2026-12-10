/* Only the worker aggregates and emits samples. Game thread durations
   are transferred using the existing request_state release/acquire handoff. */
#include "perf_policy.h"
IMP int QueryPerformanceCounter(long long*);
IMP int QueryPerformanceFrequency(long long*);
enum {PERF_STATS,PERF_AUX,PERF_SCAN,PERF_REFLECTION,PERF_DEATH,PERF_UI_SEARCH,PERF_TICK_SEARCH,PERF_RANK,PERF_MCM,PERF_LANGUAGE,PERF_PDA,PERF_COUNT};
static const char* const perf_names[]={"stats","aux_layout","object_scan","reflection","death_reader","ui_search","tick_search","rank_job","mcm_job","language_job","pda_job"};
static PerfSample perf_samples[PERF_COUNT];
static U tick_cache_hits,tick_cache_misses,tick_cache_full,dispatch_no_work,dispatch_queued;
static U perf_frequency,perf_report_at,perf_report_from;
static U perf_clock(void){long long c=0;return perf_frequency&&QueryPerformanceCounter(&c)&&c>0?(U)c:0;}
static U perf_elapsed(U a,U b){return perf_elapsed_us(a,b,perf_frequency);}
static void perf_init(void){
 long long f=0;if(!QueryPerformanceFrequency(&f)||f<=0||f>1000000000000LL){str("PERF_CLOCK_UNAVAILABLE\r\n");return;}
 perf_frequency=(U)f;perf_report_from=GetTickCount64();perf_report_at=perf_report_from+60000;
 metric("PERF_QPC_HZ=",perf_frequency);
}
static void perf_finish(unsigned kind,U start){
 U end=perf_clock();if(start&&end>=start)perf_add(&perf_samples[kind],perf_elapsed(start,end));
}
static void perf_report(int force){
 if(!perf_frequency)return;
 U now=GetTickCount64();if(!force&&now<perf_report_at)return;
 metric("PERF_WINDOW_MS=",now-perf_report_from);
 for(unsigned i=0;i<PERF_COUNT;i++){PerfSample *s=&perf_samples[i];if(!s->count)continue;
  str("PERF ");str(perf_names[i]);str(" calls=");dec(s->count);str(" total_us=");dec(s->total);str(" max_us=");dec(s->max);str("\r\n");*s=(PerfSample){0};
 }
 metric("PERF_TICK_CACHE_HITS=",tick_cache_hits);metric("PERF_TICK_CACHE_MISSES=",tick_cache_misses);metric("PERF_TICK_FULL_SCANS=",tick_cache_full);
 metric("PERF_DISPATCH_QUEUED=",dispatch_queued);metric("PERF_DISPATCH_NO_WORK=",dispatch_no_work);
 tick_cache_hits=tick_cache_misses=tick_cache_full=dispatch_no_work=dispatch_queued=0;
 str("PERF_WINDOW_END\r\n");perf_report_from=now;perf_report_at=now+60000;
}
