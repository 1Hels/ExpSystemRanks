/* One post-load diagnostic per binding; retry only on failed snapshot.
   Throttle full core scans until the known reference has nonzero kills. */
static int analytics_probe_ready(int known,int mode,int populated){
 return !known||!mode||populated;
}
static int analytics_extra_ready(int mode,int have,int hold,int rejects){
 return mode==1&&have&&!hold&&!rejects;
}
