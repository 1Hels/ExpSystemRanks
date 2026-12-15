static int mcm_tx_apply(void){
 for(int i=0;i<3;i++){McmSample checked;if(!mcm_scan(mcm_tx[i].a,&checked,0)||!mcm_legacy_safe(&checked)||checked.old!=mcm_tx[i].before.old)return 0;}
 if(!mcm_clone(mcm_defaults,&mcm_defaults_backup,&mcm_defaults_ready))return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(!t->before.old)continue;if(!mcm_clone(t->a,&t->backup,&t->have_backup)||!mcm_clone(t->a,&t->clean,&t->have_clean))return 0;if(t->backup.data&&t->backup.data==t->clean.data){t->have_clean=0;t->have_backup=0;return 0;}/* On a compaction exception, deliberately abandon only scratch memory. */t->have_clean=0;if(!mcm_compact(t))return 0;t->have_clean=1;if(!mcm_verify_retained(t)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup))return 0;
 if(!mcm_clone(mcm_at(t->a,(U)&t->backup),&t->probe,&t->have_probe))return 0;
 if((t->probe.data&&t->probe.data==t->backup.data)||(t->probe.data&&t->probe.data==t->clean.data)){t->have_probe=0;return 0;}
 t->have_probe=0;if(!mcm_copy(t->a.prop,(U)&t->probe,(U)&t->clean)||!mcm_ident(t->a.prop,(U)&t->probe,(U)&t->clean)||!mcm_independent_strings(t->a,t->clean,t->probe)||(t->probe.data&&t->probe.data==t->clean.data))return 0;
 if(!mcm_copy(t->a.prop,(U)&t->probe,(U)&t->backup)||!mcm_ident(t->a.prop,(U)&t->probe,(U)&t->backup)||!mcm_independent_strings(t->a,t->backup,t->probe)||(t->probe.data&&t->probe.data==t->backup.data))return 0;
 t->have_probe=1;
 if(!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup)||!mcm_verify_retained(t))return 0;
 metric("MCM_CLEAN_SCRATCH_OK=",i);}
 if(!mcm_hidden()||!valid_binding(mcm_manager)||!valid_binding(mcm_subsystem)||!valid_binding(mcm_actor)||!mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup))return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(!t->before.old)continue;if(!mcm_hidden()||!valid_binding(mcm_manager)||!valid_binding(mcm_subsystem)||!valid_binding(mcm_actor)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup))return 0;t->attempted=1;if(!mcm_copy(t->a.prop,t->a.addr,(U)&t->clean)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->clean))return 0;metric("MCM_CLEAN_REMOVED=",t->before.old);}
 return mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup);
}
static int mcm_rollback(void){int ok=1;for(int i=2;i>=0;i--){McmTx*t=&mcm_tx[i];if(!t->attempted)continue;int restored=0;__try {restored=mcm_copy(t->a.prop,t->a.addr,(U)&t->backup)&&mcm_ident(t->a.prop,t->a.addr,(U)&t->backup);}__except(1){restored=0;}if(!restored)ok=0;metric("MCM_CLEAN_ROLLBACK=",restored);}return ok;}
