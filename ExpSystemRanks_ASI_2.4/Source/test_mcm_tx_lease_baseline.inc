static Binding mcm_tx_save_owner;
static int mcm_exact_array(McmArray a,McmArray b){
 return a.addr==b.addr&&a.prop==b.prop&&a.inner==b.inner&&mcm_same_layout(a,b);
}
static int mcm_tx_manager_valid(void){
 return mcm_matches==1&&mcm_same_binding(mcm_clean_manager,mcm_manager)&&valid_binding(mcm_manager);
}
static int mcm_tx_owners_valid(void){
 return mcm_tx_manager_valid()&&mcm_sub_matches==1&&mcm_actor_matches==1&&
        mcm_same_binding(mcm_clean_sub,mcm_subsystem)&&mcm_same_binding(mcm_clean_actor,mcm_actor)&&
        valid_binding(mcm_subsystem)&&valid_binding(mcm_actor);
}
static int mcm_tx_target_valid(int index){
 if(index<0||index>=3)return 0;
 McmArray current={0};Binding owner;
 if(index<2){
  if(!mcm_tx_manager_valid())return 0;
  owner=mcm_manager;
  if(!mcm_resolve(owner.cls,owner.obj,owner.size,index?"PendingSettings":"AllSettings",&current,0)||!mcm_tx_manager_valid())return 0;
 }else{
  if(mcm_sub_matches!=1||!mcm_same_binding(mcm_clean_sub,mcm_subsystem)||!valid_binding(mcm_subsystem)||
     !mcm_save_array(&current,0,&owner)||!mcm_same_binding(owner,mcm_tx_save_owner)||!valid_binding(owner)||
     !mcm_same_binding(mcm_clean_sub,mcm_subsystem)||!valid_binding(mcm_subsystem))return 0;
 }
 return mcm_exact_array(current,mcm_tx[index].a);
}
static int mcm_tx_defaults_valid(void){
 McmArray current={0};Binding owner=mcm_manager;
 return mcm_tx_manager_valid()&&mcm_resolve(owner.cls,owner.obj,owner.size,"DefaultSettings",&current,0)&&
        mcm_tx_manager_valid()&&mcm_exact_array(current,mcm_defaults);
}
static int mcm_tx_releasable(void){
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if((t->have_backup||t->have_clean||t->have_probe)&&!mcm_tx_target_valid(i))return 0;}
 return !mcm_defaults_ready||mcm_tx_defaults_valid();
}
static int mcm_tx_apply(void){
 for(int i=0;i<3;i++){McmSample checked;if(!mcm_tx_target_valid(i)||!mcm_scan(mcm_tx[i].a,&checked,0)||!mcm_legacy_safe(&checked)||checked.old!=mcm_tx[i].before.old)return 0;}
 if(!mcm_tx_owners_valid()||!mcm_tx_defaults_valid()||!mcm_clone(mcm_defaults,&mcm_defaults_backup,&mcm_defaults_ready))return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(!t->before.old)continue;if(!mcm_tx_target_valid(i)||!mcm_clone(t->a,&t->backup,&t->have_backup)||!mcm_tx_target_valid(i)||!mcm_clone(t->a,&t->clean,&t->have_clean))return 0;if(t->backup.data&&t->backup.data==t->clean.data){t->have_clean=0;t->have_backup=0;return 0;}/* On a compaction exception, deliberately abandon only scratch memory. */t->have_clean=0;if(!mcm_compact(t))return 0;t->have_clean=1;if(!mcm_verify_retained(t)||!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup))return 0;
 if(!mcm_clone(mcm_at(t->a,(U)&t->backup),&t->probe,&t->have_probe))return 0;
 if((t->probe.data&&t->probe.data==t->backup.data)||(t->probe.data&&t->probe.data==t->clean.data)){t->have_probe=0;return 0;}
 t->have_probe=0;if(!mcm_copy(t->a.prop,(U)&t->probe,(U)&t->clean)||!mcm_ident(t->a.prop,(U)&t->probe,(U)&t->clean)||!mcm_independent_strings(t->a,t->clean,t->probe)||(t->probe.data&&t->probe.data==t->clean.data))return 0;
 if(!mcm_copy(t->a.prop,(U)&t->probe,(U)&t->backup)||!mcm_ident(t->a.prop,(U)&t->probe,(U)&t->backup)||!mcm_independent_strings(t->a,t->backup,t->probe)||(t->probe.data&&t->probe.data==t->backup.data))return 0;
 t->have_probe=1;
 if(!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup)||!mcm_verify_retained(t))return 0;
 metric("MCM_CLEAN_SCRATCH_OK=",i);}
 if(!mcm_hidden()||!mcm_tx_owners_valid()||!mcm_tx_defaults_valid()||!mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup))return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(!t->before.old)continue;if(!mcm_hidden()||!mcm_tx_owners_valid()||!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup))return 0;t->attempted=1;if(!mcm_copy(t->a.prop,t->a.addr,(U)&t->clean)||!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->clean))return 0;metric("MCM_CLEAN_REMOVED=",t->before.old);}
 /* Verify the whole transaction again after the final live copy. */
 if(!mcm_tx_owners_valid()||!mcm_hidden())return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(t->attempted&&(!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->clean)))return 0;}
 return mcm_tx_defaults_valid()&&mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup);
}
static int mcm_rollback(void){
 int ok=1;
 for(int i=2;i>=0;i--){
  McmTx*t=&mcm_tx[i];if(!t->attempted)continue;
  int restored=0;
  __try {restored=mcm_tx_target_valid(i)&&mcm_copy(t->a.prop,t->a.addr,(U)&t->backup)&&
                  mcm_tx_target_valid(i)&&mcm_ident(t->a.prop,t->a.addr,(U)&t->backup);}
  __except(1){restored=0;}
  if(!restored)ok=0;metric("MCM_CLEAN_ROLLBACK=",restored);
 }
 for(int i=0;i<3;i++){
  McmTx*t=&mcm_tx[i];if(!t->attempted)continue;
  int confirmed=0;
  __try {confirmed=mcm_tx_target_valid(i)&&mcm_ident(t->a.prop,t->a.addr,(U)&t->backup);}
  __except(1){confirmed=0;}
  if(!confirmed)ok=0;
 }
 return ok;
}
