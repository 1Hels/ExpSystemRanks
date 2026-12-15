  if(context)load_metadata_poll();
  if(context&&game_jobs)mcm_poll_scheduled(GetTickCount64());
  unsigned mcm_interval=recalc_interval(&recalc,settings_generation,committed_generation);
  now=GetTickCount64();
  unsigned interval=load_interval(&load,now,!xp_have||hold,context&&bound!=0,pending_count!=0,mcm_interval);
  int fast=interval==500;
  if(previous_fast!=fast){previous_fast=fast;str(fast?"XP_LOAD_FAST_MODE\r\n":"XP_NORMAL_MODE\r\n");metric("XP_POLL_INTERVAL_MS=",interval);}
  if(context&&load_due(&load,now,interval)){
   D before_generation=committed_generation;
   if(mcm_interval==3){if(!recalc.attempts)metric("MCM_RECALC_BEGIN=",settings_generation);recalc_attempt(&recalc,settings_generation,committed_generation);}
   U started=perf_clock();death_poll_worker();perf_finish(PERF_DEATH,started);
   if(bound){
    if(!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){
     bound=0;bp_reset(0,0);opaque_done=opaque_confirm=opaque_retry=0;opaque_owner=0;table_reset();
     analytics_layout_done=0;analytics_layout_obj=0;analytics_layout_mode=0;analytics_extra_obj=0;analytics_extra_done=0;
     hold_xp("binding lost");str("BIND_LOST; auto retry\r\n");
    }else{
     auto_mode=1;started=perf_clock();stats(bound,boundserial);perf_finish(PERF_STATS,started);auto_mode=0;
    }
   }
   if(before_generation!=committed_generation){metric("MCM_RECALC_COMMITTED=",committed_generation);sync_cooldown=0;ui_attempted=0;}
  }
  if(hold)rank_schedule.initialized=0;
  if(++ui_ticks>=2){
   ui_ticks=0;
   if(game_jobs&&context&&ui_owner_controller()&&engine_matches==1&&valid_binding(rank_engine)&&ui_creation_ready()){
    U started=perf_clock();ui_check_active_view();int ready=ui_bound();if(!ready)ready=ui_auto_discover();if(ready)ui_report_page();perf_finish(PERF_UI_SEARCH,started);
   }
  }
  perf_report(0);
  /* The sole normal dispatch point, after all worker-side recovery. */
  if(game_jobs&&context&&engine_matches==1&&valid_binding(rank_engine)){diagnostic_verbose=force_dispatch;dispatch_queue_limit=load.next;dispatch_start();diagnostic_verbose=0;}
