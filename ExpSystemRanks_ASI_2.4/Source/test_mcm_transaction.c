/* Host simulation of the actual native cleaner. It exercises the real code
   against mock property virtual methods; it does not verify Unreal ABI. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
typedef uint32_t D;typedef uint64_t U;typedef uint16_t W;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
#define __try if(1)
#define __except(x) else
static U fail_metadata_at;
static int rd(U a,void*p,U n){if(a<65536||a==fail_metadata_at)return 0;memcpy(p,(void*)(uintptr_t)a,(size_t)n);return 1;}
static U q(U a){U v=0;rd(a,&v,8);return v;}static D d(U a){D v=0;rd(a,&v,4);return v;}
static U from(const unsigned char*p){U v;memcpy(&v,p,8);return v;}
static D u32(const unsigned char*p){D v;memcpy(&v,p,4);return v;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return memcmp(a,b,n)==0;}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int executable(U a){return a!=0;}static int code_page(U a){return a!=0;}
static int valid_binding(Binding b){return b.obj!=0;}static int object_valid(U a){return a!=0;}
static U fixture_struct_class;static int derives(U a,const char*b){return a&&a==fixture_struct_class&&!strcmp(b,"ScriptStruct");}
static Binding capture_binding(U o){return (Binding){.obj=o};}
static U fixture_manager_class,fixture_array_prop,fixture_struct,fixture_fields[3];
static U findprop(U a,const char*b){if(a&&a==fixture_manager_class&&!strcmp(b,"AllSettings"))return fixture_array_prop;if(a&&a==fixture_struct){if(!strcmp(b,"ModID_19_16F2EB904B3610C78A68FE94C1064C9B"))return fixture_fields[0];if(!strcmp(b,"SettingID_20_5CDB958A4AF1113D73FA76BF15153E78"))return fixture_fields[1];if(!strcmp(b,"IntValue_17_0D2F1A424DF2F1BD9AA5E18762523F12"))return fixture_fields[2];}return 0;}
static void str(const char*s){(void)s;}static void metric(const char*s,U v){(void)s;(void)v;}static void field(const char*s,U v){(void)s;(void)v;}static void dec(U a){(void)a;}static void describe_obj(U a){(void)a;}static void prop_list(U a,int b,U c){(void)a;(void)b;(void)c;}
static D settings_generation,sync_cooldown;
#include "mcm_policy.inc"
static void export_state(const U*f,int ready){(void)f;(void)ready;}
static int verified_status;
static void settings_status_publish(int v){verified_status=v;}
static int dispatch_followup_ready(void){return 1;}
#include "mcm.inc"
#include "named_catalog.inc"
typedef struct{W*data;D num,cap;} S;
typedef struct{S mod,id;D value,pad;S note;U extra;} Row;
static S make_string(const char*s){D n=(D)strlen(s)+1;S r={calloc(n,2),n,n};assert(r.data);for(D i=0;i<n;i++)r.data[i]=(unsigned char)s[i];return r;}
static void free_string(S*s){free(s->data);*s=(S){0};}
static S copy_string(S s){S r={0};if(s.num){r.data=malloc(s.num*2);assert(r.data);memcpy(r.data,s.data,s.num*2);r.num=r.cap=s.num;}return r;}
static int eq_string(S a,S b){return a.num==b.num&&(!a.num||!memcmp(a.data,b.data,a.num*2));}
static void row_clear(U p,U a){(void)p;Row*r=(Row*)(uintptr_t)a;free_string(&r->mod);free_string(&r->id);free_string(&r->note);r->value=0;r->extra=0;}
static void row_init(U p,U a){(void)p;memset((void*)(uintptr_t)a,0,sizeof(Row));}
static unsigned char row_eq(U p,U a,U b,D flags){(void)p;(void)flags;Row*x=(Row*)(uintptr_t)a,*y=(Row*)(uintptr_t)b;return eq_string(x->mod,y->mod)&&eq_string(x->id,y->id)&&eq_string(x->note,y->note)&&x->value==y->value&&x->extra==y->extra;}
static void row_copy(U p,U a,U b,int n){assert(n==1);Row*x=(Row*)(uintptr_t)a,*y=(Row*)(uintptr_t)b;row_clear(p,a);*x=*y;x->mod=copy_string(y->mod);x->id=copy_string(y->id);x->note=copy_string(y->note);}
static void arr_init(U p,U a){(void)p;*(McmHeader*)(uintptr_t)a=(McmHeader){0};}
static void arr_clear(U p,U a){(void)p;McmHeader*h=(McmHeader*)(uintptr_t)a;for(D i=0;i<h->num;i++)row_clear(0,h->data+i*sizeof(Row));free((void*)(uintptr_t)h->data);*h=(McmHeader){0};}
static unsigned char arr_eq(U p,U a,U b,D flags){(void)p;McmHeader*x=(McmHeader*)(uintptr_t)a,*y=(McmHeader*)(uintptr_t)b;if(x->num!=y->num)return 0;for(D i=0;i<x->num;i++)if(!row_eq(0,x->data+i*sizeof(Row),y->data+i*sizeof(Row),flags))return 0;return 1;}
static int shallow;
static void arr_copy(U p,U a,U b,int n){assert(n==1);McmHeader*x=(McmHeader*)(uintptr_t)a,*y=(McmHeader*)(uintptr_t)b;arr_clear(p,a);if(shallow){*x=*y;return;}if(!y->num)return;x->data=(U)(uintptr_t)calloc(y->num,sizeof(Row));assert(x->data);x->num=x->cap=y->num;for(D i=0;i<y->num;i++)row_copy(0,x->data+i*sizeof(Row),y->data+i*sizeof(Row),1);}
static U av[0x168/8],iv[0x168/8];static U ap,ip;
static void setup(void){av[0xc8/8]=(U)(uintptr_t)arr_eq;av[0x100/8]=(U)(uintptr_t)arr_copy;av[0x148/8]=(U)(uintptr_t)arr_clear;av[0x160/8]=(U)(uintptr_t)arr_init;iv[0xc8/8]=(U)(uintptr_t)row_eq;iv[0x100/8]=(U)(uintptr_t)row_copy;iv[0x148/8]=(U)(uintptr_t)row_clear;iv[0x160/8]=(U)(uintptr_t)row_init;ap=(U)(uintptr_t)av;ip=(U)(uintptr_t)iv;}
/* Populate reflected metadata of the existing synthetic array. */
static unsigned char manager_class_mem[256],struct_mem[256],struct_class_mem[256],array_prop_mem[256],inner_prop_mem[256],field_mem[3][256];
static void put32(unsigned char*p,D off,D v){memcpy(p+off,&v,4);}
static void put64(unsigned char*p,D off,U v){memcpy(p+off,&v,8);}
static void bind_live_fixture(McmArray*a){
 fixture_manager_class=(U)(uintptr_t)manager_class_mem;fixture_struct=(U)(uintptr_t)struct_mem;fixture_struct_class=(U)(uintptr_t)struct_class_mem;fixture_array_prop=(U)(uintptr_t)array_prop_mem;
 for(int i=0;i<3;i++)fixture_fields[i]=(U)(uintptr_t)field_mem[i];
 put64(array_prop_mem,0,ap);put32(array_prop_mem,0x30,1);put32(array_prop_mem,0x34,16);put32(array_prop_mem,0x44,0);put64(array_prop_mem,0x78,(U)(uintptr_t)inner_prop_mem);
 put64(inner_prop_mem,0,ip);put32(inner_prop_mem,0x30,1);put32(inner_prop_mem,0x34,sizeof(Row));put64(inner_prop_mem,0x70,fixture_struct);
 put64(struct_mem,0x10,fixture_struct_class);put32(struct_mem,0x58,sizeof(Row));put32(struct_mem,0x5c,8);
 D sizes[]={16,16,4},offs[]={offsetof(Row,mod),offsetof(Row,id),offsetof(Row,value)};
 for(int i=0;i<3;i++){put32(field_mem[i],0x30,1);put32(field_mem[i],0x34,sizes[i]);put32(field_mem[i],0x44,offs[i]);}
 a->prop=fixture_array_prop;a->inner=(U)(uintptr_t)inner_prop_mem;a->st=fixture_struct;
 mcm_manager=(Binding){.obj=a->addr,.cls=fixture_manager_class,.size=sizeof(McmHeader)};mcm_clean_manager=mcm_manager;mcm_matches=1;
}
static Row make_row(const char*m,const char*i,D v){return(Row){make_string(m),make_string(i),v,0,make_string("preserve nested data"),123456};}
/* Actual complete scan -> game-thread candidate -> worker publication.
   Synthetic reflected array, no native Unreal virtual calls in this case. */
static void execute_settings(int expected){
 D before[47],generation=settings_generation;memcpy(before,rates,sizeof(before));
 mcm_requested=1;assert(mcm_prepare_job());mcm_execute();assert(mcm_result==expected);
 mcm_report();assert(!mcm_job&&verified_status==expected);
 if(!expected)assert(settings_generation==generation&&!memcmp(before,rates,sizeof(before)));
}
/* ESR-006: move complete rows, preserving each setting's identity.
   The new Trainee threshold equals the previous Experienced threshold. */
static void rank_order_matrix(Row *rows,const D baseline[47]){
 static const char *names[]={"Trainee","Experienced","Professional","Veteran","Expert","Master","Legend"};
 static const D custom[]={3000,5000,8000,12000,17000,24000,30000};
 unsigned order[]={0,1,2,3,4,5,6},count=0;
 Row original[7],snapshot[48];
 D expected[47];
 memcpy(original,rows,sizeof original);
 memcpy(expected,baseline,sizeof expected);
 memcpy(expected+40,custom,sizeof custom);
 for(unsigned i=0;i<7;i++)assert(!strcmp(names[i],mcm_ids[40+i]));
 for(;;){
  unsigned experienced=7;
  for(unsigned i=0;i<7;i++){
   rows[i]=original[6-order[i]];
   rows[i].value=custom[order[i]];
   if(order[i]==1)experienced=i;
  }
  assert(experienced<7);
  D generation=settings_generation;
  /* A tie must reject the entire batch, including a separate XP edit. */
  rows[experienced].value=custom[0];
  rows[46].value=baseline[0]+1;
  memcpy(snapshot,rows,sizeof snapshot);
  execute_settings(0);
  assert(!memcmp(snapshot,rows,sizeof snapshot));
  rows[46].value=baseline[0];
  rows[experienced].value=custom[1];
  memcpy(snapshot,rows,sizeof snapshot);
  execute_settings(1);
  assert(settings_generation==generation+1&&!memcmp(rates,expected,sizeof expected));
  assert(!memcmp(snapshot,rows,sizeof snapshot));
  for(unsigned i=0;i<7;i++)rows[i].value=baseline[40+order[i]];
  execute_settings(1);
  assert(settings_generation==generation+2&&!memcmp(rates,baseline,sizeof expected));
  count++;
  /* Lexicographic successor. */
  unsigned k=6;
  while(k&&order[k-1]>order[k])k--;
  if(!k)break;
  unsigned j=6;
  while(order[j]<order[k-1])j--;
  unsigned tmp=order[j];order[j]=order[k-1];order[k-1]=tmp;
  for(j=6;k<j;k++,j--){tmp=order[k];order[k]=order[j];order[j]=tmp;}
 }
 memcpy(rows,original,sizeof original);
 assert(count==5040);
 puts("PASS ESR-006 native: 5040 rank orders, atomic tie rejection, recovery and default restore");
}
static void full_settings_matrix(void){
 D baseline[47];memcpy(baseline,rates,sizeof(baseline));
 McmHeader all={(U)(uintptr_t)calloc(48,sizeof(Row)),48,48};
 assert(all.data);Row*r=(Row*)(uintptr_t)all.data;
 /* Reverse ID order proves policy uses identity, not array order. */
 for(unsigned i=0;i<47;i++)r[46-i]=make_row("ExpSystemRanks",mcm_ids[i],baseline[i]);
 r[47]=make_row("OtherMod","Headshot",999999);
 mcm_live=(McmArray){(U)(uintptr_t)&all,(U)(uintptr_t)&ap,(U)(uintptr_t)&ip,1,sizeof(Row),offsetof(Row,mod),offsetof(Row,id),offsetof(Row,value)};
 bind_live_fixture(&mcm_live);mcm_sub_matches=mcm_actor_matches=0;
 execute_settings(1);assert(!memcmp(rates,baseline,sizeof(baseline)));
 fail_metadata_at=fixture_array_prop+0x44;execute_settings(0);assert(!mcm_live.addr);
 fail_metadata_at=0;execute_settings(1);assert(mcm_live.addr==(U)(uintptr_t)&all);
 for(unsigned i=0;i<47;i++){
  Row*row=&r[46-i];S saved=row->mod;row->mod=r[47].mod;
  execute_settings(0);row->mod=saved;
  S othermod=r[47].mod,otherid=r[47].id;r[47].mod=row->mod;r[47].id=row->id;
  execute_settings(0);r[47].mod=othermod;r[47].id=otherid;
  D old=row->value;row->value=i<39?100001u:i==39?2147483648u:0;
  execute_settings(0);row->value=old;
 }
 /* All allowed extrema, one complete generation for each accepted batch. */
 for(unsigned i=0;i<40;i++)r[46-i].value=0;
 for(unsigned i=40;i<47;i++)r[46-i].value=i-39;
 D gen=settings_generation;execute_settings(1);assert(settings_generation==gen+1);
 for(unsigned i=0;i<47;i++)assert(rates[i]==r[46-i].value);
 for(unsigned i=0;i<39;i++)r[46-i].value=100000;
 r[46-39].value=2147483647u;for(unsigned i=40;i<47;i++)r[46-i].value=100000000u-(46-i);
 gen=settings_generation;execute_settings(1);assert(settings_generation==gen+1);
 for(unsigned i=0;i<47;i++)assert(rates[i]==r[46-i].value);
 for(unsigned i=41;i<47;i++){D old=r[46-i].value;r[46-i].value=r[46-(i-1)].value;execute_settings(0);r[46-i].value=old;}
 gen=settings_generation;execute_settings(1);assert(settings_generation==gen);
 for(unsigned i=0;i<47;i++)r[46-i].value=baseline[i];
 execute_settings(1);assert(!memcmp(rates,baseline,sizeof(baseline)));
 rank_order_matrix(r,baseline);
 arr_clear(0,(U)(uintptr_t)&all);mcm_reset_candidates();
 puts("PASS actual full 47-setting scan/execute/report: 47 missing, 47 duplicate, 47 invalid, six nonascending, min/max batches, unchanged and restored values");
}
/* ESR-032: verify all archived old IDs by name, not by copying the
   production numeric index table. A matching value already in the current
   array may be removed; a missing or different value must be preserved.
   The three historical aggregate kill settings never authorize removal. */
static void legacy_preservation_matrix(void){
 static const struct {const char*old,*current;} pairs[]={
  {"Death_Penalty","Death Penalty"},{"Rank_Experienced","Experienced"},
  {"Rank_Expert","Expert"},{"Rank_Legend","Legend"},{"Rank_Master","Master"},
  {"Rank_Professional","Professional"},{"Rank_Trainee","Trainee"},{"Rank_Veteran","Veteran"},
  {"XP_Anomaly","Anomaly Discovery"},{"XP_Artifact","Artifact Found"},
  {"XP_Blueprint","Blueprint Discovery"},{"XP_EquipmentRepair","Equipment Repair"},
  {"XP_GrenadeThrown","Grenade Throw"},{"XP_Headshot","Headshot"},
  {"XP_KillMutant",0},{"XP_KillStalker",0},{"XP_KnifeKill","Knife Kill"},
  {"XP_MainQuest","Main Quest"},{"XP_MoneyEarnedPer2500","Coupons Earned (per 2500)"},
  {"XP_Region","Region Discovery"},{"XP_SideQuest","Side Quest"},
  {"XP_StealthKill","Stealth Kill"},{"XP_TimeInZonePerHour","Time in Zone (per Hour)"},
  {"XP_UnknownKill",0}
 };
 assert(sizeof(pairs)/sizeof(*pairs)==24);
 unsigned positive=0,negative=0,aggregate=0;D seen=0;
 for(unsigned i=0;i<24;i++){
  D legacy=99,index=99;
  assert(mcm_id_kind("ExpSystemRanks",pairs[i].old,&legacy)==2&&legacy<24&&!(seen&(1u<<legacy)));
  seen|=1u<<legacy;
  if(pairs[i].current)assert(mcm_id_kind("ExpSystemRanks",pairs[i].current,&index)==1&&index<47);
  for(unsigned mode=0;mode<3;mode++){
   McmHeader all={(U)(uintptr_t)calloc(49,sizeof(Row)),49,49};assert(all.data);
   Row*r=(Row*)(uintptr_t)all.data;
   /* Distinct valid values detect an accidental remap to a different ID. */
   for(D k=0;k<47;k++)r[k]=make_row("ExpSystemRanks",mcm_ids[k],1000+k);
   D value=index<47?1000+index:1000;
   r[47]=make_row("ExpSystemRanks",pairs[i].old,value);
   r[48]=make_row("OtherMod",pairs[i].old,999);
   if(index<47&&mode==1)r[index].value+=500;
   if(index<47&&mode==2){free_string(&r[index].mod);r[index].mod=make_string("OtherMod");}
   McmArray a={(U)(uintptr_t)&all,(U)(uintptr_t)&ap,(U)(uintptr_t)&ip,0,sizeof(Row),offsetof(Row,mod),offsetof(Row,id),offsetof(Row,value)};
   McmTx t={0};t.a=a;
   assert(mcm_scan(a,&t.before,0)&&t.before.old==1);
   int expected=index<47&&mode==0;
   assert(mcm_legacy_safe(&t.before)==expected);
   assert(mcm_clone(a,&t.backup,&t.have_backup)&&mcm_clone(a,&t.clean,&t.have_clean));
   assert(mcm_compact(&t)==expected);
   assert(all.num==49&&mcm_ident(a.prop,a.addr,(U)&t.backup));
   if(expected){
    assert(t.clean.num==48&&mcm_verify_retained(&t));positive++;
   }else{
    assert(t.clean.num==49&&mcm_ident(a.prop,(U)&t.clean,(U)&t.backup));negative++;
    if(index>=47)aggregate++;
   }
   arr_clear(0,(U)(uintptr_t)&t.clean);arr_clear(0,(U)(uintptr_t)&t.backup);arr_clear(0,(U)(uintptr_t)&all);
  }
 }
 assert(seen==0xffffff&&positive==21&&negative==51&&aggregate==9);
 puts("PASS all 24 legacy MCM IDs: 21 equivalent removals, 42 missing/mismatch refusals, 9 aggregate refusals; scratch and live rows preserved");
}
int main(void){setup();
 mcm_manager=(Binding){.obj=1};mcm_matches=1;
 assert(mcm_poll()&&mcm_requested);
 mcm_prepare_job();assert(mcm_job&&!mcm_requested);
 mcm_cancel_job();assert(!mcm_job&&mcm_requested&&!mcm_result);
 mcm_prepare_job();assert(mcm_job&&!mcm_requested);
 mcm_report();assert(!mcm_job&&!mcm_requested);
 mcm_cancel_job();assert(!mcm_requested);
 assert(mcm_poll_scheduled(100)&&mcm_requested);
 mcm_prepare_job();mcm_report();
 assert(!mcm_poll_scheduled(200)&&!mcm_requested);
 assert(mcm_poll_scheduled(4100)&&mcm_requested);
 mcm_prepare_job();mcm_report();
 mcm_manager.serial++;
 assert(mcm_poll_scheduled(4101)&&mcm_requested);
 mcm_prepare_job();mcm_report();
 mcm_reset_candidates();
 assert(!mcm_poll_scheduled(4102));
assert(sizeof(mcm_old_ids)/sizeof(*mcm_old_ids)==24);for(D i=0;i<47;i++){D j=99;assert(mcm_id_kind("ExpSystemRanks",mcm_ids[i],&j)==1&&j==i);assert(!mcm_id_kind("OtherMod",mcm_ids[i],&j));}for(D i=0;i<24;i++){D j=99;assert(mcm_id_kind("ExpSystemRanks",mcm_old_ids[i],&j)==2&&j==i);assert(!mcm_id_kind("OtherMod",mcm_old_ids[i],&j));}
 D j=0;assert(!mcm_id_kind("ExpSystemRanks","Unknown future setting",&j));assert(sizeof(named_catalog)/sizeof(*named_catalog)==1470);D h=2166136261u;for(D i=0;i<1470;i++){assert(named_sid(named_catalog[i]));if(i)assert(strcmp(named_catalog[i-1],named_catalog[i])<0);const char*s=named_catalog[i];do{h=(h^(unsigned char)*s)*16777619u;}while(*s++);}assert(h==0x8454a7f2u);assert(!named_sid("NotAnNPC_123"));assert(named_sid("Agata"));
 McmHeader live={(U)(uintptr_t)calloc(6,sizeof(Row)),6,6};Row*r=(Row*)(uintptr_t)live.data;r[0]=make_row("ExpSystemRanks","XP_Headshot",25);r[1]=make_row("OtherMod","XP_Headshot",999);r[2]=make_row("ExpSystemRanks","Master",17000);r[3]=make_row("ExpSystemRanks","Death_Penalty",6);r[4]=make_row("ExpSystemRanks","Future setting",22);r[5]=make_row("OtherMod","Rank_Master",123);
 McmArray a={(U)(uintptr_t)&live,(U)(uintptr_t)&ap,(U)(uintptr_t)&ip,0,sizeof(Row),offsetof(Row,mod),offsetof(Row,id),offsetof(Row,value)};McmTx*t=&mcm_tx[0];t->a=a;assert(mcm_scan(a,&t->before,0));assert(t->before.old==2&&t->before.ncurrent==1);assert(t->before.value[45]==17000);
 /* The original fixture contains customized values with no current counterparts. */
 assert(!mcm_legacy_safe(&t->before));
 McmHeader alias={0};int ready=0;shallow=1;assert(!mcm_clone(a,&alias,&ready)&&!ready);assert(live.num==6&&alias.data==live.data);alias=(McmHeader){0};shallow=0;
 assert(mcm_clone(a,&t->backup,&t->have_backup));assert(mcm_clone(a,&t->clean,&t->have_clean));
 assert(!mcm_compact(t)&&t->clean.num==6&&live.num==6);
 bind_live_fixture(&a);t->a=a;assert(mcm_tx_target_valid(0));mcm_tx_release();assert(!mcm_clean_failed&&!t->have_backup&&!t->have_clean);
 /* A verified counterpart permits the original deep-copy/rollback path. */
 r=(Row*)(uintptr_t)live.data;
 r=(Row*)realloc(r,8*sizeof(Row));assert(r);live.data=(U)(uintptr_t)r;live.num=live.cap=8;
 r[6]=make_row("ExpSystemRanks","Headshot",25);r[7]=make_row("ExpSystemRanks","Death Penalty",6);
 t=&mcm_tx[0];t->a=a;assert(mcm_scan(a,&t->before,0)&&mcm_legacy_safe(&t->before));
 r[6].value=26;McmSample changed;assert(mcm_scan(a,&changed,0)&&!mcm_legacy_safe(&changed));r[6].value=25;
 McmSample aggregate={0};aggregate.old=1;aggregate.legacy_seen=1u<<14;aggregate.legacy_value[14]=25;aggregate.seen=1;aggregate.value[0]=25;assert(!mcm_legacy_safe(&aggregate));
 assert(mcm_clone(a,&t->backup,&t->have_backup));assert(mcm_clone(a,&t->clean,&t->have_clean));assert(mcm_compact(t));assert(mcm_verify_retained(t));assert(t->clean.num==6&&live.num==8);assert(mcm_clone(mcm_at(a,(U)(uintptr_t)&t->backup),&t->probe,&t->have_probe));assert(mcm_copy(a.prop,(U)(uintptr_t)&t->probe,(U)(uintptr_t)&t->clean));assert(mcm_ident(a.prop,(U)(uintptr_t)&t->probe,(U)(uintptr_t)&t->clean));assert(mcm_copy(a.prop,(U)(uintptr_t)&t->probe,(U)(uintptr_t)&t->backup));assert(mcm_ident(a.prop,(U)(uintptr_t)&t->probe,(U)(uintptr_t)&t->backup));
 bind_live_fixture(&a);t->a=a;assert(mcm_tx_target_valid(0));t->attempted=1;assert(mcm_copy(a.prop,a.addr,(U)(uintptr_t)&t->clean));assert(live.num==6&&mcm_ident(a.prop,a.addr,(U)(uintptr_t)&t->clean));mcm_manager.serial++;assert(!mcm_rollback()&&live.num==6);mcm_manager.serial--;assert(mcm_rollback()&&live.num==8&&mcm_ident(a.prop,a.addr,(U)(uintptr_t)&t->backup));mcm_tx_release();arr_clear(0,(U)(uintptr_t)&live);
 full_settings_matrix();
 legacy_preservation_matrix();
 puts("PASS actual cleaner refuses unproven migration, preserves custom/aggregate values; safe equivalents, deep clone, alias rejection, retained rows, round-trip, rollback; named catalog 1470/FNV 8454a7f2");return 0;}
