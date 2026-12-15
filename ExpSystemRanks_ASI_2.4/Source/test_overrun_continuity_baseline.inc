static void worker_overrun_sample(LoadSchedule *load,U *pending_export_next,U now){
 if(hook_installed!=DISPATCH_IN_FLIGHT||
    ticket_state(__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE))!=TICKET_RUNNING||
    now<dispatch_deadline)return;
 if(!dispatch_degraded){
  dispatch_degraded=1;last_actual_rank=-1;exported=0;load->next=0;settings_status_publish(0);
  str("XP_CALLBACK_OVERRUN_READ_ONLY\r\n");
 }
 /* Same worker-owned publication retry as the idle path. A running
    callback cannot suppress pending publication until it returns. */
 pending_export_retry(pending_export_next,now);
 int context=load_player_ready();
 unsigned interval=load_interval(load,now,!xp_have||hold,context&&bound!=0,pending_count!=0,0);
 if(!load_due(load,now,interval))return;
 if(!context||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
  death_binding=(DeathBinding){0};
  hold_xp("callback overrun: source or context unavailable");return;
 }
 U started=perf_clock();death_poll_worker();perf_finish(PERF_DEATH,started);
 if(!load_player_ready()){death_binding=(DeathBinding){0};hold_xp("callback overrun: context lost");return;}
 /* The death reader can outlive the analytics binding. Match the idle
    worker: validate the binding again before entering raw stats reads. */
 if(!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
  death_binding=(DeathBinding){0};hold_xp("callback overrun: source lost during death read");return;
 }
 auto_mode=1;started=perf_clock();stats(bound,boundserial);perf_finish(PERF_STATS,started);auto_mode=0;
}
