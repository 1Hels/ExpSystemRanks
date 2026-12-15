static void worker_overrun_sample(LoadSchedule *load,U now){
 if(hook_installed!=DISPATCH_IN_FLIGHT||
    ticket_state(__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE))!=TICKET_RUNNING||
    now<dispatch_deadline)return;
 if(!dispatch_degraded){
  dispatch_degraded=1;last_actual_rank=-1;exported=0;load->next=0;settings_status_publish(0);
  str("XP_CALLBACK_OVERRUN_READ_ONLY\r\n");
 }
 int context=load_player_ready();
 unsigned interval=load_interval(load,now,!xp_have||hold,context&&bound!=0,pending_count!=0,0);
 if(!load_due(load,now,interval))return;
 if(!context||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
  death_binding=(DeathBinding){0};
  hold_xp("callback overrun: source or context unavailable");return;
 }
 U started=perf_clock();death_poll_worker();perf_finish(PERF_DEATH,started);
 if(!load_player_ready()){death_binding=(DeathBinding){0};hold_xp("callback overrun: context lost");return;}
 auto_mode=1;started=perf_clock();stats(bound,boundserial);perf_finish(PERF_STATS,started);auto_mode=0;
}
