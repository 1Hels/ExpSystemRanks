/* One post-load diagnostic per binding; retry only on failed snapshot.
   Throttle full core scans until the known reference has nonzero kills. */
static int analytics_probe_ready(int known,int mode,int populated){
 return !known||!mode||populated;
}
static int analytics_extra_ready(int mode,int have,int hold,int rejects){
 return mode==1&&have&&!hold&&!rejects;
}

/* Wall-clock pacing. A unique candidate gets a quick confirmation;
   repeated ambiguity is diagnostic only and never promotes a candidate. */
static unsigned analytics_retry_ms(unsigned *misses,int unique){
 if(unique){*misses=0;return 2000;}
 if(*misses<5)++*misses;
 return *misses>=5?30000u:1000u<<*misses;
}
