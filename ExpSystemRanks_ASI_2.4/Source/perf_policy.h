#ifndef ESR_PERF_POLICY_H
#define ESR_PERF_POLICY_H
typedef struct {unsigned long long count,total,max;} PerfSample;
static inline unsigned long long perf_elapsed_us(unsigned long long start,unsigned long long end,unsigned long long freq){
 if(!start||end<start||!freq||freq>1000000000000ULL)return 0;
 unsigned long long ticks=end-start;
 /* Divide first: avoid overflow on long intervals. */
 unsigned long long seconds=ticks/freq;
 if(seconds>18446744073708ULL)return 0;
 return seconds*1000000ULL+(ticks%freq)*1000000ULL/freq;
}
static inline void perf_add(PerfSample *s,unsigned long long us){
 s->count++;s->total+=us;if(us>s->max)s->max=us;
}
#endif
