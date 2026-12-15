  if(names_ok&&(metadata_scan.active||rank_due||recovery_due(&metadata_recovery,now,metadata_cause,context))){
   if(!metadata_scan.active)metric("METADATA_RECOVERY_CAUSE=",metadata_cause|(rank_due?32u:0u));
   U started=perf_clock();int done=metadata_scan_step(now);perf_finish(PERF_UI_SEARCH,started);
   if(done){metadata_recovery.next=GetTickCount64()+metadata_recovery.delay;rank_recovery.next=GetTickCount64()+rank_recovery.delay;}
   load_context_poll();context=load_player_ready();
  }else if(!names_ok)metadata_scan.active=0;
  if(context&&!previous_context){load.next=0;sync_cooldown=0;}
  previous_context=context;
  if(manual_pending&&context&&names_ok){
   manual_pending=0;force_dispatch=1;str("F7_REQUEST\r\n");perf_report(1);
   ui_attempted=0;icon_attempts=0;icon_tier=0;icon_xp_done=0;layout_attempts=layout_cooldown=0;
   metadata_scan.active=0;manual_reflection=1;diagnostic_verbose=1;
   if(valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830}))snapshot(bound,boundcls,boundserial);
   if(!opaque_diagnosed){opaque_code_probe(base,pe);opaque_diagnosed=1;}
   U started=perf_clock();reflection_probe();perf_finish(PERF_REFLECTION,started);
   load_context_poll();context=load_player_ready();
   if(bound){analytics_extra_probe(bound,boundserial);blueprint_probe(bound,boundserial);opaque_set_probe(bound,boundserial);external_layout_probe();time_layout_probe();}
   manual_reflection=0;diagnostic_verbose=0;
  }
