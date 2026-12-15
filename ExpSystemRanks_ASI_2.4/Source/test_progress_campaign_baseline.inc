static void progression(U o,U*g,U*counts,D n){char a[128];if(!validate_sid_anchors()){if(source_failure_note(0x80))str("XP_PENDING SID anchors\r\n");hold_xp("SID anchors");return;}U kxp=0,unresolved=0;for(D j=0;j<18;j++)kxp+=counts[j]*mutant_reward(j);for(D i=0;i<n;i++){D j=0;while(j<18&&ids[j]!=keys[i])j++;if(j<18)continue;if(!sid(image,keys[i],a)){unresolved+=vals[i];continue;}kxp+=(U)npc_reward(a)*vals[i];}D artifacts=0,anomalies=0,blueprints=0;unsigned failed=unresolved?1u:0u;
 if(!snapmap(o,table_live.artifacts,12,&artifacts))failed|=2u;
 if(!snapmap(o,table_live.anomalies,12,&anomalies))failed|=4u;
 if(!snapmap(o,table_live.blueprints,12,&blueprints))failed|=8u;
 if(failed){
  if(source_failure_note(failed)){
   str("XP_PENDING invalid source\r\n");metric("XP_UNRESOLVED_KILL_COUNT=",unresolved);
   field("XP_ARTIFACT_SOURCE_OFFSET=",table_live.artifacts);field("XP_ANOMALY_SOURCE_OFFSET=",table_live.anomalies);field("XP_BLUEPRINT_SOURCE_OFFSET=",table_live.blueprints);
   if(unresolved){unsigned logged=0;for(D i=0;i<n&&logged<8;i++){D j=0;while(j<18&&ids[j]!=keys[i])j++;if(j==18&&!sid(image,keys[i],a)){metric("XP_UNRESOLVED_KILL_ID=",keys[i]);logged++;}}}
  }
  hold_xp("invalid source");return;
 }U xp=kxp+g[10]*rates[24]+g[8]*rates[25]+g[9]*rates[26]+g[12]*rates[36]+g[11]*rates[27]+(g[3]/2500)*rates[37]+(U)artifacts*rates[30]+(U)anomalies*rates[31]+(U)blueprints*rates[35];U f[9]={0};f[1]=g[1];f[2]=xp;int mask=extras(f+3);if(mask!=7){static int last_mask=-1;if(last_mask!=mask){metric("XP_SOURCE_MASK=",mask);last_mask=mask;}source_failure_note((unsigned)(7^mask)<<4);hold_xp("missing source");return;}f[0]=xp+f[3]*rates[28]+f[4]*rates[29]+f[5]*rates[38]+f[6]*rates[33]+f[7]*rates[34]+f[8]*rates[32];
if(!load_player_ready()||o!=bound||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})){hold_xp("waiting for live player context");return;}
death_base=f[0];if(!death_adjust(f[0],rates[39],&f[0])){hold_xp("death reader pending");return;}
if(!load_player_ready()||!valid_binding((Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830})||!valid_binding(managers[0])||!valid_binding(managers[1])||!valid_binding(managers[2])){hold_xp("source context changed");return;}
if(xp_have&&f[1]==0&&lastframe[1]>0&&!new_player_context()){hold_xp("empty analytics");return;}int decrease=0,same=1,changed=!xp_have||settings_generation!=committed_generation||last_death_total!=death_total||last_death_base!=death_base||last_death_enabled!=(rates[39]!=0)||(rates[39]&&!samebytes(last_death_id,death_binding.sample.id,16));for(int i=0;i<9;i++){if(xp_have&&f[i]<lastframe[i])decrease=1;if(f[i]!=pendingframe[i])same=0;if(f[i]!=lastframe[i])changed=1;}if((changed||hold||!xp_have)&&!frame_recheck(o,g,n,artifacts,anomalies,blueprints,f+3)){source_failure_note(0x400);hold_xp("frame changed between sources");return;}source_failure_note(0);if(decrease&&!hold)hold_xp("source rollback");/* Equal XP totals do not establish equal confirmation provenance:
   a settings update, selected campaign change or clamped penalty can
   leave all nine exported numeric fields unchanged. */
static D pending_generation;
static U pending_death_base,pending_death_total;
static int pending_death_enabled;
static unsigned char pending_death_id[16];
if(pending_count&&(!same||pending_generation!=settings_generation||
   pending_death_enabled!=(rates[39]!=0)||pending_death_base!=death_base||
   pending_death_total!=death_total||(rates[39]&&!samebytes(pending_death_id,death_binding.sample.id,16))))pending_count=0;
pending_generation=settings_generation;pending_death_enabled=rates[39]!=0;
pending_death_base=death_base;pending_death_total=death_total;
for(int i=0;i<16;i++)pending_death_id[i]=death_binding.sample.id[i];
for(int i=0;i<9;i++)pendingframe[i]=f[i];int was_pending=!xp_have||hold;if(!confirm_xp(f[0],g[1])){if(pending_count){metric("XP_STABLE_SAMPLE=",pending_count);metric("XP_SAMPLE_AT_MS=",GetTickCount64());}return;}if(!commit_player_context()){hold_xp("player context lost before XP commit");return;}if(was_pending){str("XP_STABLE_COMMIT\r\n");metric("XP_COMMIT_AT_MS=",GetTickCount64());xp_wait_reason=0;}
last_death_base=death_base;last_death_total=death_total;last_death_enabled=rates[39]!=0;for(int j=0;j<16;j++)last_death_id[j]=death_binding.sample.id[j];for(int i=1;i<8;i++)thresholds[i]=rates[39+i];
D tier=1;while(tier<8&&f[0]>=thresholds[tier])tier++;if(changed||exported!=2){str("XP_COMBINED\r\n");metric("death_penalty_total=",death_total);metric("kill_xp=",kxp);metric("core_xp=",xp);metric("total_xp_candidate=",f[0]);metric("preview_tier=",tier);if(tier<8)metric("next_threshold=",thresholds[tier]);metric("main_quests=",f[3]);metric("side_quests=",f[4]);metric("hours=",f[5]);metric("locations=",f[6]);metric("hubs=",f[7]);metric("regions=",f[8]);if(xp_have&&f[0]<lastxp)str("XP_REBASE_CONFIRMED\r\n");export_state(f,1);}for(int i=0;i<9;i++)lastframe[i]=f[i];lastxp=f[0];lastkills=g[1];xp_have=1;committed_generation=settings_generation;}
