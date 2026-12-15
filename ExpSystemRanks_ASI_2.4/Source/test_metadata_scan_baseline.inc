/* Early UI-only discovery: no XP/analytics/MCM binding writes. It reuses the
   already verified engine dispatch target, but keeps its controller/pawn
   candidates separate from rank and death bookkeeping. Bounded by the
   validated object array; worker thread only, never on a game Tick. */
static U ui_bootstrap_next;static Binding load_pc_hint;static D load_pc_offset;static int load_early_conflict;
static void ui_bootstrap_probe(U now){
 if(now<ui_bootstrap_next)return;
 ui_bootstrap_next=now+5000;
 U arr=image+(profile->gobj+0x10),chunks=q(arr);D num=d(arr+0x14),max=d(arr+0x10),nc=d(arr+0x1c);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>1024||(U)nc*65536<num)return;
 metric("UI_EARLY_DISCOVERY_AT_MS=",now);
 Binding pc={0},pawn={0},engine={0},manager={0},hint={0},early_mcm[3]={{0}};D poff=0,pcs=0,engines=0,managers_found=0,hints=0,hoff=0,early_mcm_count[3]={0};U page=0;D pages=0;int early_complete=1;
 for(D i=0;i<R_CACHE;i++){rkeys[i]=0;rtypes[i]=0;}
 ui_reset_functions();
 for(D ci=0;ci<nc&&(U)ci*65536<num&&names_ok;ci++){
  U chunk=q(chunks+8ULL*ci);if(!chunk){early_complete=0;continue;}D count=num-ci*65536;if(count>65536)count=65536;
  for(D off=0;off<count&&names_ok;off+=512){
   D n=count-off;if(n>512)n=512;if(!rd(chunk+24ULL*off,items,24ULL*n)){early_complete=0;continue;}
   for(D j=0;j<n&&names_ok;j++){
    U o=from(items+24*j);if(!o||d(o+0xc)!=ci*65536+off+j)continue;
    U cls=q(o+0x10);if(!cls||!q(cls))continue;unsigned t=rtype(cls);
    if(t==1){char fn[256],own[256];if(!objname(o,fn))continue;ui_lifecycle_candidate(o,fn);
     int wanted_ui=0;for(int k=0;k<UF_COUNT;k++)if(eq(fn,ui_funcs[k])){wanted_ui=1;break;}
     if(wanted_ui&&objname(q(o+0x20),own))ui_capture_fn(o,own,fn);continue;}
    if(!t||(d(o+8)&0x30)||q(cls+0x110)==o)continue;
    if(t==3){U p=findprop(cls,"Pawn");if(p&&d(p+0x34)==8&&d(p+0x30)==1){D offp=d(p+0x44);Binding a=capture_binding(o);
      if(a.obj&&offp<=a.size&&a.size-offp>=8){hint=a;hoff=offp;hints++;Binding b=capture_binding(q(o+offp));if(ui_controller_valid(a,b,offp)){pc=a;pawn=b;poff=offp;pcs++;}}}}
    else if(t>=6&&t<=8){Binding b=capture_binding(o);if(b.obj){early_mcm[t-6]=b;early_mcm_count[t-6]++;}}
    else if(t==5){Binding b=capture_binding(o);if(b.obj){engine=b;engines++;}}
    else if(t==4){Binding b=capture_binding(o);if(b.obj){manager=b;managers_found++;}}
    else if(t==2){char nm[256],cn[256];if(objname(o,nm)&&objname(cls,cn)&&eq(nm,"StatisticPage")&&eq(cn,"W_StatisticPage_C")&&ui_page_owner_ok(o)){page=o;pages++;}}
   }
  }
 }
 if(!early_complete||!names_ok||q(arr)!=chunks||d(arr+0x14)<num){ui_reset_functions();str("UI_EARLY_DISCOVERY_INCOMPLETE; retry\r\n");return;}
  load_early_conflict=pcs>1;
  ui_early_pc=pcs==1?pc:(Binding){0};ui_early_pawn=pcs==1?pawn:(Binding){0};ui_early_pawn_offset=pcs==1?poff:0;load_pc_hint=hints==1?hint:(Binding){0};load_pc_offset=hints==1?hoff:0;
 /* AllSettings reads need one unique manager; migration still needs all actors. */
 if(early_complete&&names_ok&&early_mcm_count[0]==1&&valid_binding(early_mcm[0])){
  if(mcm_matches!=1||!valid_binding(mcm_manager)||mcm_manager.obj!=early_mcm[0].obj||mcm_manager.serial!=early_mcm[0].serial){
   mcm_reset_candidates();mcm_manager=early_mcm[0];mcm_matches=1;metric("XP_MCM_DISCOVERED_AT_MS=",now);
  }
  mcm_sub_matches=early_mcm_count[1];mcm_subsystem=mcm_sub_matches==1?early_mcm[1]:(Binding){0};
  mcm_actor_matches=early_mcm_count[2];mcm_actor=mcm_actor_matches==1?early_mcm[2]:(Binding){0};
 }else if(early_complete&&names_ok&&early_mcm_count[0]!=1){mcm_reset_candidates();}
 if(engine_matches!=1||!valid_binding(rank_engine)){rank_engine=engines==1?engine:(Binding){0};engine_matches=engines;}
 ui_manager=managers_found==1?manager:(Binding){0};ui_manager_matches=managers_found;
 metric("UI_EARLY_CONTROLLERS=",pcs);metric("UI_EARLY_ENGINES=",engines);metric("UI_EARLY_PAGES=",pages);
 if(pages==1&&!ui_bound())ui_bind_page(page,num);
 ui_report_page();
}

