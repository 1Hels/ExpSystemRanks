  /* F7 requests one normal staged discovery; diagnostics cannot bypass the
     production publication gate or discard working bindings. */
  if(manual_pending&&context&&names_ok){
   manual_pending=0;manual_audit=1;str("F7_REQUEST staged metadata\r\n");perf_report(1);
   ui_attempted=0;icon_attempts=0;layout_cooldown=0;
  }
  if(names_ok&&(metadata_scan.active||manual_audit||rank_due||recovery_due(&metadata_recovery,now,metadata_cause,context))){
   if(!metadata_scan.active)metric("METADATA_RECOVERY_CAUSE=",metadata_cause|(rank_due?32u:0u)|(manual_audit?128u:0u));
   U started=perf_clock();int done=metadata_scan_step(now);perf_finish(PERF_UI_SEARCH,started);
   if(done){metadata_recovery.next=GetTickCount64()+metadata_recovery.delay;rank_recovery.next=GetTickCount64()+rank_recovery.delay;}
   if(manual_audit&&done){
    manual_audit=0;str(done>0?"F7_METADATA_COMPLETE\r\n":"F7_METADATA_REJECTED\r\n");
    if(done>0)force_dispatch=1;
   }
   load_context_poll();context=load_player_ready();
  }else if(!names_ok){
   metadata_scan.active=0;
   if(manual_audit){manual_audit=0;str("F7_METADATA_NAME_UNAVAILABLE\r\n");}
  }
  if(context&&!previous_context){load.next=0;sync_cooldown=0;}
  previous_context=context;
