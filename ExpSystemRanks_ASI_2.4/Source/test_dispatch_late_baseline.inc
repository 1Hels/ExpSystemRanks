static void dispatch_backoff(U now){
 tick_cache_clear();
 if(dispatch_failures<4)dispatch_failures++;
 dispatch_retry_at=now+(1000ULL<<dispatch_failures);
 metric("TICK_RETRY_DELAY_MS=",1000ULL<<dispatch_failures);
}
/* Install while the job is still idle. A late callback (including one
   arriving inside the slot swap) must not claim unpublished work. */
static int dispatch_install_prepared(U original,U now){
 if(!change_slot(original,(U)&rank_tick)){mcm_cancel_job();ui_cancel_job();str("RANK_PROBE_REJECT slot swap\r\n");dispatch_backoff(now);return 0;}
 U installed=GetTickCount64();
 dispatch_deadline=installed+3000;
 dispatch_queue_deadline=dispatch_deadline;
 /* Healthy first admission retains its historical lease. After a failure,
    align subsequent queued waits with the next XP sample. A 200ms minimum
    prevents starvation when sampling itself overruns; running work retains
    the existing execution deadline and is never forcibly cancelled. */
 if(dispatch_failures&&dispatch_queue_limit&&dispatch_queue_limit<dispatch_queue_deadline){
  U floor=installed+200;
  dispatch_queue_deadline=dispatch_queue_limit>floor?dispatch_queue_limit:floor;
 }
 dispatch_running_warned=0;dispatch_finished_at=0;
 /* Slot installation is admission, not execution. Preserve the failure
    streak until a callback completes and its slot is restored. */
 hook_installed=DISPATCH_IN_FLIGHT;dispatch_queued++;
 U previous=__atomic_load_n(&request_ticket,__ATOMIC_RELAXED);
 __atomic_store_n(&request_ticket,ticket_next(previous),__ATOMIC_RELEASE);
 if(dispatch_verbose)str("RANK_PROBE_QUEUED tick vtable; conditional rank sync\r\n");
 return 1;
}

static void dispatch_poll(void){
 if(hook_installed!=DISPATCH_IN_FLIGHT)return;
 U now=GetTickCount64();U observed=__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE);int state=(int)ticket_state(observed);
 int action=dispatch_poll_action(state,now,state==TICKET_QUEUED?dispatch_queue_deadline:dispatch_deadline);
 if(action==JOB_WAIT)return;
 if(action==JOB_RUNNING){
  if(now>=dispatch_deadline&&!dispatch_running_warned){dispatch_running_warned=1;str("DISPATCH_RUNNING_OVERRUN; wait for game thread, never cancel running job\r\n");}
  return;
 }
 game_log_drain();
 int was_overrun=dispatch_degraded||dispatch_running_warned||(state==TICKET_DONE&&dispatch_finished_at>=dispatch_deadline);
 int context_stale=state==TICKET_DONE&&!dispatch_context_ready();
 int stale_result=was_overrun||context_stale;
 int stale_rank=stale_result||(state==TICKET_DONE&&queued_rank_probe&&!dispatch_rank_context_ready());
 if(action==JOB_CANCEL){
  U expected=observed;if(!__atomic_compare_exchange_n(&request_ticket,&expected,ticket_phase(observed,TICKET_IDLE),0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return;
  mcm_cancel_job();ui_cancel_job();tick_cache_clear();
  str(state==TICKET_ABORTED?"DISPATCH_ABORTED_REQUEUED\r\n":"RANK_PROBE_TIMEOUT no confirmed tick callback\r\n");state=TICKET_QUEUED;
 }else if(state==3&&queued_rank_probe&&stale_rank){str("RANK_RESULT_STALE_AFTER_CALLBACK\r\n");}
 else if(state==3&&queued_rank_probe&&(dispatch_verbose||result_command||result_code||result_rank!=(int)queued_target||(rank_retry.pending&&queued_rank_allowed))){metric("game_tick_calls=",tick_calls);metric("game_thread_id=",result_thread);metric("rank_probe_result=",(D)result_code);if(!result_code){metric("rank_before=",(D)result_before);metric("actual_game_rank=",(D)result_rank);metric("target_game_rank=",queued_target);metric("rank_command_sent=",result_command);str(result_rank==(int)queued_target?"RANK_SYNC_OK\r\n":"RANK_SYNC_PENDING\r\n");}else str("RANK_SYNC_REJECT invalid object/result or exception\r\n");}
 if(stale_rank){last_actual_rank=-1;exported=0;}
 if(context_stale){hold_xp("player context changed before callback completion");if(queued_ui)ui_mark_stale_completion();}
 if(stale_result)settings_status_publish(0);
 if(dispatch_degraded){dispatch_degraded=0;str("XP_CALLBACK_OVERRUN_RECOVERED\r\n");}
 if(state==3){
  int jobs[4]={queued_rank_probe,queued_mcm,queued_language,queued_ui};
  if(dispatch_job_timed)for(unsigned i=0;i<4;i++)if(jobs[i])perf_add(&perf_samples[PERF_RANK+i],dispatch_job_us[i]);
  ui_report();if(stale_result)mcm_cancel_job();else mcm_report();
  if(queued_language)language_next=GetTickCount64()+dispatch_language_delay(locale_generation!=0);
  int actual=queued_rank_probe?(!stale_rank&&result_code==0?result_rank:-1):last_actual_rank;
  if(actual!=last_actual_rank||last_export_lang!=locale_generation){last_actual_rank=actual;if(!stale_result&&xp_have&&!hold&&committed_generation==settings_generation)export_state(lastframe,1);}
 }
 if(queued_rank_probe&&(state==1||state==3))dispatch_rank_note(&rank_schedule,GetTickCount64(),rank_pawn.obj,rank_pawn.item,rank_pawn.serial,queued_target,queued_generation,state==3&&!stale_rank&&result_code==0&&result_rank==(int)queued_target);
 int attempted=queued_rank_allowed&&(state==1||state==3);
 int success=state==3&&!stale_rank&&result_code==0&&result_rank==(int)queued_target;
 int recovering=rank_retry.pending;
 unsigned delay=rank_retry_result(&rank_retry,attempted,success);
 U current_vt=valid_binding(rank_engine)?q(rank_engine.obj):0;
 int restore_allowed=executable(tick_slot)||(current_vt&&tick_slot>=current_vt&&tick_slot-current_vt<2048);
 if(restore_allowed&&change_slot((U)&rank_tick,__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE))){hook_installed=DISPATCH_IDLE;
  if(state==TICKET_QUEUED)dispatch_backoff(now);
  else if(state==TICKET_DONE){dispatch_failures=0;dispatch_retry_at=0;}
  if(delay&&sync_cooldown>delay){sync_cooldown=delay;str("RANK_SYNC_RETRY_SCHEDULED\r\n");}
  if(recovering&&attempted&&success)str("RANK_SYNC_RECOVERED\r\n");
  if(dispatch_verbose)str("TICK_SLOT_RESTORED\r\n");}else{tick_cache_clear();str("TICK_SLOT_RESTORE_REJECT; game-thread dispatch quarantined, XP worker remains active\r\n");hook_installed=DISPATCH_QUARANTINED;}__atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_IDLE),__ATOMIC_RELEASE);
}
