
/* One-shot read-only GetRank via a verified engine tick vtable slot.
   No inline code patch or trampoline. Refuse ambiguous slot/owner/layout. */
IMP int VirtualProtect(void*,U,D,D*);
IMP U VirtualQuery(const void*,void*,U);
IMP D GetCurrentThreadId(void);
IMP int GetModuleHandleExW(D,const W*,H*);
typedef struct {U base,allocation; D allocationProtect,pad; U region; D state,protect,type,pad2;} MemInfo;
static int code_page(U a){MemInfo m;return a&&VirtualQuery((void*)a,&m,sizeof(m))==sizeof(m)&&m.state==0x1000&&!(m.protect&0x101)&&(m.protect&0xf0);}
static Binding rank_pc,rank_pawn,rank_fn,rank_engine,command_fn;
static Binding sync_analytics,sync_managers[3];
static U command_cdo; static D command_matches,queued_target; static volatile int result_before, result_command; static D sync_cooldown; 
static D rank_pawn_offset,pc_matches,fn_matches,engine_matches;
#include "dispatch_recovery.h"
static U tick_slot,tick_original; static int hook_installed;
static U dispatch_deadline,dispatch_queue_deadline,dispatch_queue_limit,dispatch_finished_at;static int dispatch_running_warned;
#include "dispatch_ticket.h"
static volatile U request_ticket;
static volatile D tick_calls, result_thread; static volatile int result_rank,result_code;
static U dispatch_job_us[4];static int dispatch_job_timed;
#include "dispatch_schedule.h"
static DispatchRankSchedule rank_schedule;
static U language_next;
static int queued_rank_probe,queued_language,queued_mcm,queued_ui;
static D queued_generation;
 #include "rank_retry_policy.h"
static RankRetry rank_retry;
static int queued_rank_allowed;static int dispatch_verbose;static void ui_language(void);static int ui_language_ready(void);
static Binding capture_binding(U o){U cls=q(o+0x10);D idx=d(o+0xc),num=d(image+(profile->gobj+0x10)+0x14);if(!o||!cls||idx>=num)return (Binding){0};U chunks=q(image+(profile->gobj+0x10)),ch=q(chunks+8ULL*(idx/65536));if(!ch)return (Binding){0};U it=ch+24ULL*(idx%65536);Binding b={o,cls,it,d(it+0x10),idx,d(cls+0x58)};return valid_binding(b)?b:(Binding){0};}
static int owner_matches(U cls,U owner){for(int i=0;cls&&i<32;i++){if(cls==owner)return 1;U next=q(cls+0x40);if(next==cls)return 0;cls=next;}return 0;}
#include "parameter_guard.inc"
static int rank_function_ok(void){
 U f=rank_fn.obj,owner=0,p=0;unsigned short ps=0,ro=0;ParamSpan spans[8];unsigned count=0;
 return fn_matches==1&&valid_binding(rank_fn)&&rd(f+0x20,&owner,8)&&owner&&owner_matches(rank_pawn.cls,owner)&&
        function_params(f,0x400,&ps,&ro,&p)&&ps==1&&ro==0&&param_spans(p,ps,ro,spans,&count)&&
        count==1&&spans[0].off==0&&spans[0].size==1&&valid_binding(rank_fn);
}
/* Use the same console route as production 2.1, rather than unverified SetRank semantics. */
static int command_ok(void){
 U f=command_fn.obj,owner=0,cdo=0,cls=0,p=0,owner2=0,cdo2=0,cls2=0;unsigned short ps=0,ro=0;ParamSpan spans[8];unsigned count=0;
 if(command_matches!=1||!valid_binding(command_fn)||!command_cdo||!rd(f+0x20,&owner,8)||!owner||
    !rd(owner+0x110,&cdo,8)||cdo!=command_cdo||!object_valid(cdo)||!rd(cdo+0x10,&cls,8)||cls!=owner||
    !function_params(f,0x2400,&ps,&ro,&p)||ps!=32||ro!=65535||
    !param_spans(p,ps,ro,spans,&count)||count!=3)return 0;
 D seen=0;
 for(unsigned i=0;i<count;i++){
  D off=spans[i].off,sz=spans[i].size;
  if(off==0&&sz==8)seen|=1;else if(off==8&&sz==16)seen|=2;else if(off==24&&sz==8)seen|=4;else return 0;
 }
 return seen==7&&valid_binding(command_fn)&&rd(f+0x20,&owner2,8)&&owner2==owner&&
        rd(owner+0x110,&cdo2,8)&&cdo2==cdo&&rd(cdo+0x10,&cls2,8)&&cls2==owner&&object_valid(cdo);
}
typedef struct {U context; FString command; U player;} RankCommand;
_Static_assert(sizeof(RankCommand)==32 && __builtin_offsetof(RankCommand,command)==8 && __builtin_offsetof(RankCommand,player)==24,"RankCommand ABI");
static const W commands[4][40]={L"XSwitchPlayerRank Newbie",L"XSwitchPlayerRank Experienced",L"XSwitchPlayerRank Veteran",L"XSwitchPlayerRank Master"};
static D desired_rank(void){return rank_for_xp(lastxp);}
static int mcm_prepare_job(void);
static int mcm_job_pending(void);
static void mcm_cancel_job(void);
static void mcm_execute(void);
static void mcm_report(void);
static void mcm_exception(void);
static void ui_execute(void);
static void ui_cancel_job(void);
static int ui_prepare_job(void);
static int ui_needs_job(void);
static void ui_mark_stale_completion(void);
static int dispatch_context_ready(void);
static int dispatch_rank_context_ready(void);
static void ui_report(void);
static void ui_exception(void);
static int rank_poll_due(U now,int force){
 if(!xp_have||hold||committed_generation!=settings_generation||!settings_rank_sync_ready(&settings_status,now)){rank_schedule.initialized=0;return 0;}
 return dispatch_rank_context_ready()&&pc_matches==1&&fn_matches==1&&valid_binding(rank_pc)&&valid_binding(rank_pawn)&&
  q(rank_pc.obj+rank_pawn_offset)==rank_pawn.obj&&
  dispatch_rank_due(&rank_schedule,now,rank_pawn.obj,rank_pawn.item,rank_pawn.serial,desired_rank(),committed_generation,force);
}
/* A claimed job is never forcibly interrupted. Once an engine call returns,
   do not begin further engine work on an expired lease or stale context. */
static int dispatch_followup_ready(void){
 return GetTickCount64()<dispatch_deadline&&dispatch_context_ready()&&GetTickCount64()<dispatch_deadline;
}
static __attribute__((unused)) int dispatch_lease_left_ms(void){
 U now=GetTickCount64();return now<dispatch_deadline?(int)(dispatch_deadline-now):0;
}
static int dispatch_rank_followup_ready(void){
 return GetTickCount64()<dispatch_deadline&&dispatch_rank_context_ready()&&GetTickCount64()<dispatch_deadline;
}
static void dispatch_followups(U started){
 U next;unsigned skipped=0;
 if(queued_mcm){
  if(dispatch_followup_ready()){__try {mcm_execute();} __except(1) {mcm_exception();}}
  else {mcm_cancel_job();queued_mcm=0;skipped|=1;}
 }
 next=perf_clock();dispatch_job_us[1]=perf_elapsed(started,next);started=next;
 if(queued_language){
  if(dispatch_followup_ready()){__try {ui_language();} __except(1) {str("LANGUAGE_QUERY_EXCEPTION\r\n");}}
  else {queued_language=0;skipped|=2;}
 }
 next=perf_clock();dispatch_job_us[2]=perf_elapsed(started,next);started=next;
 if(queued_ui){
  if(dispatch_followup_ready()){__try {ui_execute();} __except(1) {ui_exception();}}
  else {ui_cancel_job();queued_ui=0;skipped|=4;}
 }
 next=perf_clock();dispatch_job_us[3]=perf_elapsed(started,next);
 if(skipped)metric("DISPATCH_FOLLOWUP_DEFERRED_MASK=",skipped);
}
static void rank_tick(U engine,float dt,unsigned char idle){
 /* Preserve original Tick and all arguments. Run only after it returns. */
 /* Late calls retain the original target; only the claimed job may read bindings. */
 U observed=__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE);
 U original=__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE);
 ((void(*)(U,float,unsigned char))original)(engine,dt,idle);
 if(!ticket_claim(&request_ticket,observed))return;
 if(engine!=rank_engine.obj){__atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_QUEUED),__ATOMIC_RELEASE);return;}
 if(!valid_binding(rank_engine)||!dispatch_context_ready()||GetTickCount64()>=dispatch_queue_deadline){
  str("DISPATCH_ABORT_STALE_CONTEXT_OR_DEADLINE\r\n");game_log_end();
  __atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_ABORTED),__ATOMIC_RELEASE);return;
 }
 __atomic_add_fetch(&tick_calls,1,__ATOMIC_RELAXED);
 U started=perf_clock(),next=0;dispatch_job_timed=started!=0;
 result_thread=GetCurrentThreadId();result_rank=-1;result_before=-1;result_command=0;result_code=queued_rank_probe?1:-1;
 if(queued_rank_probe&&dispatch_rank_followup_ready()&&pc_matches==1&&fn_matches==1&&valid_binding(rank_engine)&&valid_binding(rank_pc)&&valid_binding(rank_pawn)&&q(rank_pc.obj+rank_pawn_offset)==rank_pawn.obj&&rank_function_ok()&&code_page(image+profile->process)&&GetTickCount64()<dispatch_deadline){
  unsigned char v=255;
  __try {int read_ok=native_process_call(rank_pawn.obj,rank_fn.obj,&v);result_rank=v;result_before=v;result_code=read_ok&&v<=3?0:2;
   if(read_ok&&queued_rank_allowed&&dispatch_rank_followup_ready()&&rank_needs_command(v,queued_target)&&valid_binding(sync_analytics)&&valid_binding(sync_managers[0])&&valid_binding(sync_managers[1])&&valid_binding(sync_managers[2])&&command_ok()&&queued_target<=3&&valid_binding(rank_pc)&&valid_binding(rank_pawn)&&q(rank_pc.obj+rank_pawn_offset)==rank_pawn.obj&&GetTickCount64()<dispatch_deadline){
    W buf[40];int n=0;while(commands[queued_target][n]){buf[n]=commands[queued_target][n];n++;}buf[n++]=0;
    RankCommand args={rank_pc.obj,{buf,n,n},0};result_command=native_process_call(command_cdo,command_fn.obj,&args);
    v=255;int confirmed=result_command&&dispatch_rank_followup_ready()&&valid_binding(rank_pawn)&&rank_function_ok()&&GetTickCount64()<dispatch_deadline&&native_process_call(rank_pawn.obj,rank_fn.obj,&v);result_rank=v;result_code=confirmed&&v<=3?0:2;
   }} __except(1) {result_code=3;}
 }
 next=perf_clock();dispatch_job_us[0]=perf_elapsed(started,next);started=next;
 dispatch_followups(started);game_log_end();dispatch_finished_at=GetTickCount64();
 __atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_DONE),__ATOMIC_RELEASE);
}
/* A pointer swap and restoration of page protection are separate outcomes.
   If protection is uncertain, the caller must quarantine even after a
   successful CAS. The pinned original and idle ticket keep late calls safe. */
static int change_slot(U expected,U replacement){
 D old=0,tmp=0;
 if(!tick_slot||(tick_slot&7)||q(tick_slot)!=expected||!VirtualProtect((void*)tick_slot,8,4,&old))return SLOT_SWAP_REJECT;
 U e=expected;int ok=__atomic_compare_exchange_n((U*)tick_slot,&e,replacement,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
 if(!VirtualProtect((void*)tick_slot,8,old,&tmp)){str("TICK_SLOT_PROTECT_RESTORE_FAILED\r\n");return SLOT_PROTECTION_UNCERTAIN;}
 return ok?SLOT_SWAP_OK:SLOT_SWAP_REJECT;
}
static __attribute__((unused)) void dispatch_reset_candidates(void){rank_pc=(Binding){0};rank_pawn=(Binding){0};rank_fn=(Binding){0};rank_engine=(Binding){0};rank_pawn_offset=0;pc_matches=fn_matches=engine_matches=command_matches=0;command_fn=(Binding){0};command_cdo=0;}
static __attribute__((unused)) void dispatch_controller(U o,U pawn,D off){Binding a=capture_binding(o),b=capture_binding(pawn);if(a.obj&&b.obj){pc_matches++;rank_pc=a;rank_pawn=b;rank_pawn_offset=off;}}
static __attribute__((unused)) void dispatch_function(U f){Binding b=capture_binding(f);if(b.obj){fn_matches++;rank_fn=b;}}
static __attribute__((unused)) void dispatch_command(U o){Binding b=capture_binding(o);if(b.obj){command_matches++;command_fn=b;command_cdo=q(q(o+0x20)+0x110);}}
static __attribute__((unused)) void dispatch_engine(U o){Binding b=capture_binding(o);if(b.obj){engine_matches++;rank_engine=b;}}
#include "tick_slot_policy.h"
static TickCache tick_cache;
static void tick_cache_clear(void){tick_cache.count=0;}
/* profiling counters declared before the dispatcher */
/* A copied vtable is accepted only against the same class's image-backed
   CDO table. No arbitrary search through heap memory or opaque detours. */
static unsigned read_tick_table(U vt,U *values){
 unsigned n=0;if(!vt||(vt&7))return 0;
 for(;n<256;n++){U v=0;if(!rd(vt+8ULL*n,&v,8)||!code_page(v))break;values[n]=v;}
 return n;
}
static int tick_direct_thunk(U v,U entry){
 unsigned char b[5];return v!=entry&&executable(v)&&code_page(v)&&rd(v,b,5)&&b[0]==0xe9&&v+5+(int)u32(b+1)==entry;
}
static int discover_tick_slot(U vt,U entry,U *slot,U *original){
 U values[256];unsigned n=0;int ix=-1;
 if(!vt||(vt&7))return 0;
 if(executable(vt)){
  n=read_tick_table(vt,values);ix=tick_unique_index(values,n,entry);
  if(ix==-1){
   for(unsigned i=0;i<n;i++)if(tick_direct_thunk(values[i],entry)){if(ix>=0){ix=-2;break;}ix=(int)i;}
  }
 }else{
  U cdo=q(rank_engine.cls+0x110);
  U canonical=cdo&&q(cdo+0x10)==rank_engine.cls&&(d(cdo+8)&0x10)?q(cdo):0;
  if(!canonical||!executable(canonical)){str("TICK_REJECT no canonical CDO vtable\r\n");return 0;}
  U reference[256];n=read_tick_table(canonical,reference);
  ix=tick_unique_index(reference,n,entry);
  if(ix<0||!n){str("TICK_REJECT canonical slot not unique\r\n");return 0;}
  for(unsigned i=0;i<n;i++)if(!rd(vt+8ULL*i,&values[i],8)||!code_page(values[i])){str("TICK_REJECT copied table unreadable\r\n");return 0;}
  if(!tick_clone_matches(reference,values,n,(unsigned)ix)){str("TICK_REJECT copied table differs\r\n");return 0;}
  str("TICK_TABLE_VERIFIED_COPY\r\n");
 }
 if(ix<0){metric("TICK_SCAN_COUNT=",n);str(ix==-2?"TICK_SCAN_AMBIGUOUS\r\n":"TICK_SCAN_NO_MATCH\r\n");return 0;}
 if(!valid_binding(rank_engine)||q(rank_engine.obj)!=vt||q(vt+8ULL*(unsigned)ix)!=values[ix])return 0;
 *slot=vt+8ULL*(unsigned)ix;*original=values[ix];
 /* Only cache an exact slot in the image. Heap clones and thunks retain
    the complete original validation path; no weaker acceptance. */
 if(executable(vt)&&*original==entry&&n&&n<=256){
  tick_cache.engine=rank_engine.obj;tick_cache.cls=rank_engine.cls;
  tick_cache.item=rank_engine.item;tick_cache.serial=rank_engine.serial;
  tick_cache.vt=vt;tick_cache.entry=entry;tick_cache.count=n;
  tick_cache.index=(unsigned)ix;tick_cache.expires=GetTickCount64()+60000;
  for(unsigned i=0;i<n;i++)tick_cache.slots[i]=values[i];
 }
 static U reported=0;if(reported!=*slot){field("TICK_SLOT_DYNAMIC_OFFSET=",8ULL*(unsigned)ix);reported=*slot;}
 return 1;
}
static int resolve_tick_slot(U vt,U entry,U now,int force,U *slot,U *original){
 if(!force&&tick_cache_identity(&tick_cache,rank_engine.obj,rank_engine.cls,rank_engine.item,rank_engine.serial,vt,entry,now)){
  U current[256],boundary=0;unsigned n=tick_cache.count;
  /* A single guarded read compares every slot, not just the cached index.
     The terminating slot must still be non-executable. */
  if(rd(vt,current,8ULL*n)&&tick_cache_values(&tick_cache,current,n)&&
     (n==256||!rd(vt+8ULL*n,&boundary,8)||!code_page(boundary))&&
     valid_binding(rank_engine)&&q(rank_engine.obj)==vt&&code_page(entry)&&q(vt+8ULL*tick_cache.index)==entry){
   *slot=vt+8ULL*tick_cache.index;*original=entry;tick_cache_hits++;return 1;
  }
 }
 if(tick_cache.count){tick_cache_misses++;str("TICK_CACHE_INVALIDATED_OR_REFRESH\r\n");}
 tick_cache_clear();tick_cache_full++;
 return discover_tick_slot(vt,entry,slot,original);
}
/* Verify the engine Tick entry before vtable-slot interception. The native
   prologue or a 5-byte jump keeps the masked tail at +5 intact. A 6-byte
   FF25 indirect jump (observed with loader hooks) covers byte +5; its tail
   from +6 and readable executable target must still validate. */
static int tick_entry_ready(U entry,const unsigned char*b,int read_ok){
 static const unsigned char tail[]={0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 if(!read_ok)return 0;
 if(samebytes(b+5,tail,sizeof(tail)))return 1;
 if(b[0]==0xff&&b[1]==0x25&&samebytes(b+6,tail+1,sizeof(tail)-1)){
  U at=entry+6+(long long)(int)u32(b+2),target=0;
  if(!rd(at,&target,8)||!target||target==entry||!code_page(target))return 0;
  return 2;
 }
 return 0;
}
/* Diagnostic only: a known historical offset is never used for installation. */
static void tick_diagnose(U vt,U entry){
 MemInfo m;U v=0;
 if(VirtualQuery((void*)vt,&m,sizeof(m))==sizeof(m)){field("TICK_DIAG_VTABLE_ALLOCATION=",m.allocation);field("TICK_DIAG_VTABLE_PROTECT=",m.protect);field("TICK_DIAG_VTABLE_TYPE=",m.type);}
 if(rd(vt+0x308,&v,8)){field("TICK_DIAG_REFERENCE_308_VALUE=",v);
  if(VirtualQuery((void*)v,&m,sizeof(m))==sizeof(m)){field("TICK_DIAG_REFERENCE_308_ALLOCATION=",m.allocation);field("TICK_DIAG_REFERENCE_308_PROTECT=",m.protect);}
 }
 unsigned char b[16];
 if(rd(entry,b,sizeof(b))){str("TICK_DIAG_ENTRY_BYTES ");for(unsigned i=0;i<sizeof(b);i++){char z[3]={"0123456789ABCDEF"[b[i]>>4],"0123456789ABCDEF"[b[i]&15],0};str(z);}str("\r\n");}
}
static U dispatch_failed_engine,dispatch_failed_vt;
static U dispatch_retry_at;
static unsigned dispatch_failures;
static void dispatch_backoff(U now){
 tick_cache_clear();
 if(dispatch_failures<4)dispatch_failures++;
 dispatch_retry_at=now+(1000ULL<<dispatch_failures);
 metric("TICK_RETRY_DELAY_MS=",1000ULL<<dispatch_failures);
}
/* Install while the job is still idle. A late callback (including one
   arriving inside the slot swap) must not claim unpublished work. */
static int dispatch_install_prepared(U original,U now){
 int swap=change_slot(original,(U)&rank_tick);
 if(swap!=SLOT_SWAP_OK){
  mcm_cancel_job();ui_cancel_job();
  if(swap==SLOT_PROTECTION_UNCERTAIN){hook_installed=DISPATCH_QUARANTINED;str("TICK_SLOT_PROTECTION_UNCERTAIN; dispatch quarantined\r\n");}
  else str("RANK_PROBE_REJECT slot swap\r\n");
  dispatch_backoff(now);return 0;
 }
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
static void dispatch_start(void){
 if(!dispatch_can_install(hook_installed))return;
 dispatch_verbose=diagnostic_verbose;if(dispatch_verbose){str("RANK_PROBE_BEGIN\r\n");metric("rank_pc_matches=",pc_matches);metric("rank_function_matches=",fn_matches);metric("rank_engine_matches=",engine_matches);}
 if(engine_matches!=1||!valid_binding(rank_engine)){str("DISPATCH_REJECT engine binding not ready\r\n");return;}
 unsigned char bytes[32];U entry=image+profile->tick;U vt=q(rank_engine.obj);U original=0;U now=GetTickCount64();
 if(dispatch_failed_engine!=rank_engine.obj||dispatch_failed_vt!=vt){dispatch_failures=0;dispatch_retry_at=0;dispatch_failed_engine=rank_engine.obj;dispatch_failed_vt=vt;}
 if(now<dispatch_retry_at&&!dispatch_verbose)return;
 queued_rank_probe=rank_poll_due(now,dispatch_verbose);
 queued_language=ui_language_ready()&&(dispatch_verbose||now>=language_next);
 queued_mcm=mcm_job_pending();queued_ui=ui_needs_job();
 if(!queued_rank_probe&&!queued_language&&!queued_mcm&&!queued_ui){dispatch_no_work++;return;}
 U search_start=perf_clock();int found=resolve_tick_slot(vt,entry,now,dispatch_verbose,&tick_slot,&original);perf_finish(PERF_TICK_SEARCH,search_start);
 if(!found){
  str("RANK_PROBE_REJECT tick slot missing or ambiguous\r\n");field("TICK_REJECT_VTABLE=",vt);field("TICK_REJECT_ENTRY=",entry);tick_diagnose(vt,entry);dispatch_backoff(now);return;
 }if(dispatch_verbose){field("engine_tick_slot=",tick_slot);field("engine_tick_original=",original);}
 /* The tested vtable slot points at the known Tick entry. A previous diagnostic
    showed a JMP trampoline; also allow the unpatched entry if its intact
    prologue suffix matches and the vtable points directly to it. */
 int tick_read=rd(entry,bytes,32);
 int tick_kind=tick_entry_ready(entry,bytes,tick_read);
 int tick_tail=tick_kind==1;
 int tick_original_page=code_page(original),tick_entry_page=code_page(entry);
 if(!tick_read||!tick_kind||!tick_original_page||!tick_entry_page){
  if(!dispatch_failures||dispatch_verbose){str("RANK_PROBE_REJECT tick signature\r\n");metric("TICK_DIAG_ENTRY_READ_OK=",tick_read);metric("TICK_DIAG_TAIL_OK=",tick_tail);metric("TICK_DIAG_HOOK_FF25=",tick_kind==2);metric("TICK_DIAG_ORIGINAL_CODE=",tick_original_page);metric("TICK_DIAG_ENTRY_CODE=",tick_entry_page);field("TICK_DIAG_ORIGINAL=",original);tick_diagnose(vt,entry);
   if(tick_read){str("TICK_DIAG_BYTES32 ");for(unsigned i=0;i<32;i++){char z[3]={"0123456789ABCDEF"[bytes[i]>>4],"0123456789ABCDEF"[bytes[i]&15],0};str(z);}str("\r\n");}
  }dispatch_backoff(now);return;
 }
 static int last_tick_chain=-1;
 if(tick_kind==2){
  if(last_tick_chain!=2||dispatch_verbose){str("TICK_CHAIN_EXTERNAL (existing jump)\r\n");str("TICK_ENTRY_FF25_VERIFIED\r\n");}
  last_tick_chain=2;
 }else if(bytes[0]==0xe9){
  U dst=entry+5+(int)u32(bytes+1);
  if(dispatch_verbose)field("tick_jump_target=",dst);
  if(!code_page(dst)||(original!=entry&&!tick_direct_thunk(original,entry))){
   if(last_tick_chain!=-2||dispatch_verbose)str("RANK_PROBE_REJECT unverified tick chain\r\n");
   last_tick_chain=-2;dispatch_backoff(now);return;
  }
  if(dispatch_verbose||last_tick_chain!=1)str("TICK_CHAIN_EXTERNAL (existing jump)\r\n");
  last_tick_chain=1;
 }else if(original==entry||tick_direct_thunk(original,entry)){
  static const unsigned char head[]={0x41,0x57,0x41,0x56,0x41};
  if(!samebytes(bytes,head,sizeof(head))){if(last_tick_chain!=-2||dispatch_verbose)str("RANK_PROBE_REJECT native prologue\r\n");last_tick_chain=-2;dispatch_backoff(now);return;}
  if(dispatch_verbose||last_tick_chain!=0)str("TICK_CHAIN_NATIVE (direct slot)\r\n");
  last_tick_chain=0;
 }else{if(last_tick_chain!=-2||dispatch_verbose)str("RANK_PROBE_REJECT unverified native slot\r\n");last_tick_chain=-2;dispatch_backoff(now);return;}
 if(!dispatch_original_compatible(__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE),original)){
  str("TICK_ORIGINAL_CHANGED; safe dispatch quarantine\r\n");hook_installed=DISPATCH_QUARANTINED;return;
 }
 static H pinned=0;if(!pinned&&!GetModuleHandleExW(5,(const W*)(U)&rank_tick,&pinned)){str("RANK_PROBE_REJECT module pin\r\n");dispatch_backoff(now);return;}
 sync_analytics=(Binding){bound,boundcls,bounditem,boundserial,boundindex,0x830};for(int i=0;i<3;i++)sync_managers[i]=managers[i];queued_target=desired_rank();queued_generation=committed_generation;queued_mcm=mcm_prepare_job();queued_rank_allowed=queued_rank_probe&&!queued_mcm&&rank_function_ok()&&command_ok();queued_ui=ui_prepare_job();if(!__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE))__atomic_store_n(&tick_original,original,__ATOMIC_RELEASE);tick_calls=0;result_code=-1;result_rank=-1;
 dispatch_install_prepared(original,now);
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
 }
 if(stale_rank){last_actual_rank=-1;exported=0;}
 if(stale_result)settings_status_publish(0);
 if(context_stale){hold_xp("player context changed before callback completion");if(queued_ui)ui_mark_stale_completion();}
 if(dispatch_degraded){dispatch_degraded=0;str("XP_CALLBACK_OVERRUN_RECOVERED\r\n");}
 if(state==3){
  int jobs[4]={queued_rank_probe,queued_mcm,queued_language,queued_ui};
  if(dispatch_job_timed)for(unsigned i=0;i<4;i++)if(jobs[i])perf_add(&perf_samples[PERF_RANK+i],dispatch_job_us[i]);
  ui_report();
  /* Reporting UI/cleanup and MCM can take time. Revalidate at both
     publication boundaries, not only when the completion ticket is read. */
  if(!context_stale&&!dispatch_context_ready()){
   context_stale=stale_result=stale_rank=1;last_actual_rank=-1;exported=0;
   settings_status_publish(0);hold_xp("player context changed before settings publication");
  }
  if(stale_result)mcm_cancel_job();else mcm_report();
  if(queued_language)language_next=GetTickCount64()+dispatch_language_delay(locale_generation!=0);
  if(!stale_rank&&queued_rank_probe&&!dispatch_rank_context_ready()){
   stale_rank=1;last_actual_rank=-1;exported=0;
  }
  /* A failed rank-context observation can also mean the player changed.
     Check the general context last, before publishing any ready frame. */
  if(!context_stale&&!dispatch_context_ready()){
   stale_result=stale_rank=1;last_actual_rank=-1;exported=0;
   settings_status_publish(0);hold_xp("player context changed before rank publication");
  }
  int actual=queued_rank_probe?(!stale_rank&&result_code==0?result_rank:-1):last_actual_rank;
  if(actual!=last_actual_rank||last_export_lang!=locale_generation){last_actual_rank=actual;if(!stale_result&&xp_have&&!hold&&committed_generation==settings_generation)export_state(lastframe,1);}
  if(queued_rank_probe&&stale_rank){str("RANK_RESULT_STALE_AFTER_CALLBACK\r\n");}
 else if(queued_rank_probe&&(dispatch_verbose||result_command||result_code||result_rank!=(int)queued_target||(rank_retry.pending&&queued_rank_allowed))){metric("game_tick_calls=",tick_calls);metric("game_thread_id=",result_thread);metric("rank_probe_result=",(D)result_code);if(!result_code){metric("rank_before=",(D)result_before);metric("actual_game_rank=",(D)result_rank);metric("target_game_rank=",queued_target);metric("rank_command_sent=",result_command);str(result_rank==(int)queued_target?"RANK_SYNC_OK\r\n":"RANK_SYNC_PENDING\r\n");}else str("RANK_SYNC_REJECT invalid object/result or exception\r\n");}
 }
 if(queued_rank_probe&&(state==1||state==3))dispatch_rank_note(&rank_schedule,GetTickCount64(),rank_pawn.obj,rank_pawn.item,rank_pawn.serial,queued_target,queued_generation,state==3&&!stale_rank&&result_code==0&&result_rank==(int)queued_target);
 int attempted=queued_rank_allowed&&(state==1||state==3);
 int success=state==3&&!stale_rank&&result_code==0&&result_rank==(int)queued_target;
 int recovering=rank_retry.pending;
 unsigned delay=rank_retry_result(&rank_retry,attempted,success);
 U current_vt=valid_binding(rank_engine)?q(rank_engine.obj):0;
 int restore_allowed=executable(tick_slot)||(current_vt&&tick_slot>=current_vt&&tick_slot-current_vt<2048);
 if(restore_allowed&&change_slot((U)&rank_tick,__atomic_load_n(&tick_original,__ATOMIC_ACQUIRE))==SLOT_SWAP_OK){hook_installed=DISPATCH_IDLE;
  /* Completion alone does not establish a healthy callback. A result
     already rejected for an overrun or stale context must retain failure
     pacing. Only a timely, current-context completion resets the streak. */
  if(state==TICKET_QUEUED||stale_result)dispatch_backoff(now);
  else if(state==TICKET_DONE){dispatch_failures=0;dispatch_retry_at=0;}
  if(delay&&sync_cooldown>delay){sync_cooldown=delay;str("RANK_SYNC_RETRY_SCHEDULED\r\n");}
  if(recovering&&attempted&&success)str("RANK_SYNC_RECOVERED\r\n");
  if(dispatch_verbose)str("TICK_SLOT_RESTORED\r\n");}else{tick_cache_clear();str("TICK_SLOT_RESTORE_REJECT; game-thread dispatch quarantined, XP worker remains active\r\n");hook_installed=DISPATCH_QUARANTINED;}__atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_IDLE),__ATOMIC_RELEASE);
}
