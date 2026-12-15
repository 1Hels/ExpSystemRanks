static int change_slot(U expected,U replacement){D old=0,tmp=0;if(!tick_slot||(tick_slot&7)||q(tick_slot)!=expected||!VirtualProtect((void*)tick_slot,8,4,&old))return 0;U e=expected;int ok=__atomic_compare_exchange_n((U*)tick_slot,&e,replacement,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);if(!VirtualProtect((void*)tick_slot,8,old,&tmp))str("TICK_SLOT_PROTECT_RESTORE_FAILED\r\n");return ok;}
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
