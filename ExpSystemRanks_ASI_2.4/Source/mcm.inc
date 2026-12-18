/* Native MCM 2.1 bridge. All value reads and the optional migration execute on
   the engine Tick, never concurrently with Blueprint UI events. Only the exact
   ESR legacy IDs are removed, using reflected array copy/destroy operations.
   Layout and virtual slots are from the UE4SS dump of this executable. */
#define MCM_FULL ((1ULL<<47)-1)
#define MCM_MAX_ROWS 10000u
#define MCM_MAX_LEGACY 24u
static const char* mcm_fields[]={"ModID_19_16F2EB904B3610C78A68FE94C1064C9B","SettingID_20_5CDB958A4AF1113D73FA76BF15153E78","IntValue_17_0D2F1A424DF2F1BD9AA5E18762523F12"};
static const char* mcm_savekey="AllSettings_12_4E52E2454EBD01BFA33E28B2D4A0A40C";
typedef struct {U data;D num,cap;} McmHeader;
_Static_assert(sizeof(McmHeader)==16,"TArray header ABI");
typedef struct {U addr,prop,inner,st;D stride,mo,io,vo;} McmArray;
typedef struct {McmHeader h;U seen;D old,ncurrent;D value[47];D legacy_seen,legacy_value[24];} McmSample;
static Binding mcm_manager,mcm_subsystem,mcm_actor;
static D mcm_matches,mcm_sub_matches,mcm_actor_matches;
static McmArray mcm_live;
static int mcm_state=-1,mcm_clean_state=-1,mcm_job,mcm_requested,mcm_result,mcm_clean_failed;
static U mcm_diag_cls;
static Binding mcm_clean_manager,mcm_clean_sub,mcm_clean_actor;
static int mcm_same_binding(Binding a,Binding b){return a.obj==b.obj&&a.cls==b.cls&&a.item==b.item&&a.serial==b.serial&&a.index==b.index&&a.size==b.size;}
static D mcm_diag_serial;
static int mcm_clean_done,mcm_clean_unsafe;
static McmArray mcm_clean_pending_cache,mcm_clean_save_cache;static McmHeader mcm_clean_pending_header,mcm_clean_save_header;
static D mcm_candidate_values[47];
static void mcm_status(int s,const char*msg){if(s!=mcm_state){str(msg);str("\r\n");mcm_state=s;}}
static void mcm_clean_status(int s,const char*msg){if(s!=mcm_clean_state){str(msg);str("\r\n");mcm_clean_state=s;}}
static void mcm_reset_candidates(void){mcm_matches=mcm_sub_matches=mcm_actor_matches=0;mcm_manager=(Binding){0};mcm_subsystem=(Binding){0};mcm_actor=(Binding){0};mcm_live=(McmArray){0};mcm_diag_cls=0;}
static __attribute__((unused)) void mcm_candidate(U o,int type){Binding b=capture_binding(o);if(!b.obj)return;if(type==6){mcm_matches++;mcm_manager=b;}else if(type==7){mcm_sub_matches++;mcm_subsystem=b;}else if(type==8){mcm_actor_matches++;mcm_actor=b;}}
static int mcm_prop_field(U p,D size,D stride,D*out){
 D sz=0,dim=0,off=0;
 if(!p||stride<size||!rd(p+0x34,&sz,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||sz!=size||dim!=1||off>stride-size)return 0;
 *out=off;return 1;
}
static __attribute__((unused)) int mcm_field(U st,const char*key,D size,D stride,D*out){
 return mcm_prop_field(findprop(st,key),size,stride,out);
}
/* UStruct::PropertiesSize need not include final alignment padding. */
static int mcm_struct_size(U st,D stride){
 D sz=0,align=0;
 return st&&rd(st+0x58,&sz,4)&&rd(st+0x5c,&align,4)&&sz&&sz<=stride&&align&&align<=128&&!(align&(align-1))&&((sz+align-1)&~(align-1))==stride;
}
/* ESR-077: property names are immutable for a live reflected class, but
   FName::ToString and property-chain walks are expensive per game Tick.
   Cache only the resolved metadata pointers and validate every cached
   field with checked reads; any mismatch/fault falls back to a full lookup. */
typedef struct {int valid;U owner;const char*key;U prop,inner,st;D owner_off,stride,mo,io,vo;U fields[3];} McmResolveCache;
static McmResolveCache mcm_resolve_cache;
static int mcm_resolve(U owner,U addr,D owner_size,const char*key,McmArray*out,int diag){
 if(!diag&&mcm_resolve_cache.valid&&mcm_resolve_cache.owner==owner&&mcm_resolve_cache.key==key){
  U p=mcm_resolve_cache.prop,inner=0,st=0;
  D size=0,dim=0,off=0,stride=0,inner_dim=0,mo=0,io=0,vo=0;
  int ok=rd(p+0x34,&size,4)&&rd(p+0x30,&dim,4)&&rd(p+0x44,&off,4)&&
         size==16&&dim==1&&owner_size>=16&&off<=owner_size-16&&
         rd(p+0x78,&inner,8)&&inner==mcm_resolve_cache.inner&&
         rd(inner+0x70,&st,8)&&st==mcm_resolve_cache.st&&
         rd(inner+0x34,&stride,4)&&stride>=64&&stride<=2048&&stride==mcm_resolve_cache.stride&&
         rd(inner+0x30,&inner_dim,4)&&inner_dim==1&&
         mcm_struct_size(st,stride)&&
         mcm_prop_field(mcm_resolve_cache.fields[0],16,stride,&mo)&&mo==mcm_resolve_cache.mo&&
         mcm_prop_field(mcm_resolve_cache.fields[1],16,stride,&io)&&io==mcm_resolve_cache.io&&
         mcm_prop_field(mcm_resolve_cache.fields[2],4,stride,&vo)&&vo==mcm_resolve_cache.vo;
  if(ok){*out=(McmArray){addr+off,p,inner,st,stride,mo,io,vo};return 1;}
  mcm_resolve_cache.valid=0;
 }
 mcm_resolve_cache.valid=0;
 U p=findprop(owner,key);D size=0,dim=0,off=0;
 if(!p||!rd(p+0x34,&size,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||size!=16||dim!=1||owner_size<16||off>owner_size-16){if(diag){str("MCM_ARRAY_PROPERTY_REJECT ");str(key);str("\r\n");prop_list(owner,1,0);}return 0;}
 /* FArrayProperty::Inner=0x78, FStructProperty::Struct=0x70. */
 U inner=0,st=0;D stride=0,inner_dim=0,mo=0,io=0,vo=0;
 if(!rd(p+0x78,&inner,8)||!inner||!rd(inner+0x70,&st,8)||!rd(inner+0x34,&stride,4)||!rd(inner+0x30,&inner_dim,4))return 0;
 if(diag){str("MCM_ARRAY_METADATA ");str(key);str("\r\n");field("MCM_ARRAY_PROPERTY=",p);field("MCM_ARRAY_INNER=",inner);field("MCM_ARRAY_STRUCT=",st);metric("MCM_ARRAY_STRIDE=",stride);metric("MCM_ARRAY_STRUCT_SIZE=",d(st+0x58));metric("MCM_ARRAY_STRUCT_ALIGNMENT=",d(st+0x5c));if(object_valid(st))describe_obj(st);}
 if(stride<64||stride>2048||inner_dim!=1||!object_valid(st)||!derives(q(st+0x10),"ScriptStruct")||!mcm_struct_size(st,stride)){if(diag)str("MCM_ARRAY_INNER_LAYOUT_REJECT\r\n");return 0;}
 U fields[3];D offsets[3];const D sizes[3]={16,16,4};for(int i=0;i<3;i++){fields[i]=findprop(st,mcm_fields[i]);if(!mcm_prop_field(fields[i],sizes[i],stride,&offsets[i])){if(diag){str("MCM_FIELD_REJECT ");str(mcm_fields[i]);str("\r\n");prop_list(st,1,0);}return 0;}}mo=offsets[0];io=offsets[1];vo=offsets[2];
 if((mo<io+16&&io<mo+16)||(mo<vo+4&&vo<mo+16)||(io<vo+4&&vo<io+16))return 0;
 *out=(McmArray){addr+off,p,inner,st,stride,mo,io,vo};if(diag){metric("MCM_MOD_OFFSET=",mo);metric("MCM_ID_OFFSET=",io);metric("MCM_VALUE_OFFSET=",vo);}
 mcm_resolve_cache.valid=1;mcm_resolve_cache.owner=owner;mcm_resolve_cache.key=key;mcm_resolve_cache.prop=p;mcm_resolve_cache.inner=inner;mcm_resolve_cache.st=st;
 mcm_resolve_cache.owner_off=off;mcm_resolve_cache.stride=stride;mcm_resolve_cache.mo=mo;mcm_resolve_cache.io=io;mcm_resolve_cache.vo=vo;
 for(int i=0;i<3;i++)mcm_resolve_cache.fields[i]=fields[i];
 return 1;
}
static int mcm_layout(void){if(!valid_binding(mcm_manager))return 0;int diag=mcm_diag_cls!=mcm_manager.cls||mcm_diag_serial!=mcm_manager.serial;if(diag){mcm_diag_cls=mcm_manager.cls;mcm_diag_serial=mcm_manager.serial;str("MCM_MANAGER_FOUND");describe_obj(mcm_manager.obj);metric("MCM_SUBSYSTEM_MATCHES=",mcm_sub_matches);metric("MCM_ACTOR_MATCHES=",mcm_actor_matches);}McmArray current={0};Binding owner=mcm_manager;if(!mcm_resolve(owner.cls,owner.obj,owner.size,"AllSettings",&current,diag)||!valid_binding(owner)||!mcm_same_binding(owner,mcm_manager)){mcm_live=(McmArray){0};return 0;}mcm_live=current;if(diag){metric("MCM_STRIDE=",mcm_live.stride);str("MCM_LAYOUT_OK\r\n");}return 1;}
static int mcm_header(McmArray a,McmHeader*out){return a.addr&&a.stride&&rd(a.addr,out,16)&&out->num<=MCM_MAX_ROWS&&out->cap>=out->num&&out->cap<=20000&&(!out->num||(out->data>=0x10000&&out->data<0x800000000000ULL));}
/* FString identities must be complete, stable observations, not C-string
   prefixes. Reject malformed embedded terminators and changed buffers. */
static int mcm_string(U at,char*out){
 unsigned char h[16],end[16];W b[256],again[256];
 if(!rd(at,h,16))return 0;
 D n=u32(h+8),cap=u32(h+12);U data=from(h);
 if(n>256||cap<n||cap>65536)return 0;
 if(n){
  if(!data||!rd(data,b,n*2)||b[n-1]||!rd(data,again,n*2)||
     !samebytes((unsigned char*)b,(unsigned char*)again,n*2))return 0;
  for(D i=0;i+1<n;i++)if(!b[i])return 0;
 }
 if(!rd(at,end,16)||!samebytes(h,end,16))return 0;
 if(!n){out[0]=0;return 1;}
 for(D i=0;i<n;i++)out[i]=b[i]<128?(char)b[i]:'?';
 return 1;
}
/* 0=other mod/unknown ESR, 1=current ESR, 2=exact obsolete ESR. */
static int mcm_row(McmArray a,U row,D*index){char mod[256],id[256];if(!mcm_string(row+a.mo,mod))return -1;if(!eq(mod,"ExpSystemRanks"))return 0;if(!mcm_string(row+a.io,id))return -1;return mcm_id_kind(mod,id,index);}
static int mcm_scan(McmArray a,McmSample*out,int diag){McmHeader end;McmSample s={0};if(!mcm_header(a,&s.h))return 0;for(D i=0;i<s.h.num;i++){U row=s.h.data+(U)i*a.stride;D index=0;int k=mcm_row(a,row,&index);if(k<0)return 0;if(k==1){if(s.seen&(1ULL<<index)){if(diag){str("MCM_DUPLICATE_CURRENT ");str(mcm_ids[index]);str("\r\n");}return 0;}s.seen|=1ULL<<index;s.ncurrent++;if(!rd(row+a.vo,&s.value[index],4))return 0;}else if(k==2){if(index>=MCM_MAX_LEGACY||(s.legacy_seen&(1u<<index))||!rd(row+a.vo,&s.legacy_value[index],4))return 0;s.legacy_seen|=1u<<index;s.old++;}}if(!mcm_header(a,&end)||!samebytes((unsigned char*)&s.h,(unsigned char*)&end,16))return 0;*out=s;if(diag){metric("MCM_ROWS=",s.h.num);metric("MCM_CURRENT=",s.ncurrent);metric("MCM_LEGACY=",s.old);}return 1;}
/* Preservation-only cleanup: a legacy value may be removed only if the
   corresponding current row already carries exactly that value in THIS array.
   Aggregate old kill rewards have no one-to-one equivalent; preserve them.
   No automatic balance conversion and no overwriting current settings. */
static int mcm_legacy_safe(const McmSample*s){
 static const int map[24]={39,41,44,46,45,42,40,43,31,30,35,36,27,24,-1,-1,26,28,37,32,29,25,38,-1};
 unsigned count=0;
 for(unsigned i=0;i<24;i++)if(s->legacy_seen&(1u<<i)){
  count++;int j=map[i];
  if(j<0||!(s->seen&(1ULL<<j))||s->value[j]!=s->legacy_value[i])return 0;
 }
 return count==s->old;
}
static int mcm_same_layout(McmArray a,McmArray b){return a.st==b.st&&a.stride==b.stride&&a.mo==b.mo&&a.io==b.io&&a.vo==b.vo;}
/* Cleaner runs only with the menu closed. FBoolProperty ABI from UE4SS dump. */
static int mcm_hidden(void){
 Binding owner=mcm_manager;
 if(!valid_binding(owner))return 0;
 U p=findprop(owner.cls,"UI Visible?");D sz=0,dim=0,off=0;unsigned char meta[4],a=0,b=0;
 if(!p||!rd(p+0x34,&sz,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||!rd(p+0x70,meta,4)||
    sz!=1||dim!=1||off>=owner.size||meta[0]!=1||meta[1]!=0||!meta[3]||
    (meta[3]==255?meta[2]!=1:((meta[3]&(meta[3]-1))||meta[2]!=meta[3]))||
    !rd(owner.obj+off,&a,1)||!rd(owner.obj+off,&b,1)||((a^b)&meta[3])||!valid_binding(owner)||
    !mcm_same_binding(owner,mcm_manager))return 0;
 return !(b&meta[3]);
}
static int mcm_save_array(McmArray*out,int diag,Binding*storage){
 *storage=(Binding){0};
 Binding sub=mcm_subsystem;
 if(!valid_binding(sub))return 0;
 U p=findprop(sub.cls,"MCMSetting"),st=0;D off=0,size=0,dim=0;
 if(!p||!rd(p+0x44,&off,4)||!rd(p+0x34,&size,4)||!rd(p+0x30,&dim,4)||
    !size||size>sub.size||off>sub.size-size||dim!=1)return 0;
 U at=sub.obj+off;
 if(!rd(p+0x70,&st,8))return 0;
 if(object_valid(st)&&derives(q(st+0x10),"ScriptStruct")&&mcm_struct_size(st,size)){
  if(!mcm_resolve(st,at,size,mcm_savekey,out,diag)||!valid_binding(sub)||!mcm_same_binding(sub,mcm_subsystem))return 0;
  *storage=sub;return 1;
 }
 if(size==8){
  U o=0,again=0;if(!rd(at,&o,8))return 0;
  Binding b=capture_binding(o);
  if(valid_binding(b)&&mcm_resolve(b.cls,b.obj,b.size,mcm_savekey,out,diag)&&
     rd(at,&again,8)&&again==o&&valid_binding(b)&&valid_binding(sub)&&mcm_same_binding(sub,mcm_subsystem)){*storage=b;return 1;}
 }
 if(diag){str("MCM_SAVE_STRUCT_REJECT\r\n");prop_list(sub.cls,1,0);}return 0;
}
/* Verified FProperty virtual slots from the exact game dump: Identical 0xc8,
   CopyValuesInternal 0x100, DestroyValueInternal 0x148, InitializeValueInternal 0x160.
   Do not call non-executable or out-of-image pointers. Scratch arrays use the
   engine allocator, and no live array is edited until deep copy and comparison
   of every target has succeeded. */
static U mcm_vfn(U p,D off){U f=q(q(p)+off);return executable(f)&&code_page(f)?f:0;}
static int mcm_ident(U p,U a,U b){U f=mcm_vfn(p,0xc8);return f&&((unsigned char(*)(U,U,U,D))f)(p,a,b,0);}
static int mcm_copy(U p,U dst,U src){U f=mcm_vfn(p,0x100);if(!f)return 0;((void(*)(U,U,U,int))f)(p,dst,src,1);return 1;}
static int mcm_destroy(U p,U dst){U f=mcm_vfn(p,0x148);if(!f)return 0;((void(*)(U,U))f)(p,dst);return 1;}
static int mcm_init(U p,U dst){U f=mcm_vfn(p,0x160);if(!f)return 0;((void(*)(U,U))f)(p,dst);return 1;}
typedef struct {McmArray a;McmSample before;McmHeader backup,clean,probe;int have_backup,have_clean,have_probe,attempted;} McmTx;
static McmTx mcm_tx[3];static McmHeader mcm_defaults_backup;static McmArray mcm_defaults;static int mcm_defaults_ready;
static McmArray mcm_at(McmArray a,U addr){a.addr=addr;return a;}
static int mcm_independent_strings(McmArray a,McmHeader src,McmHeader copy){if(src.num!=copy.num)return 0;for(D i=0;i<src.num;i++){U x=src.data+(U)i*a.stride,y=copy.data+(U)i*a.stride;const D off[2]={a.mo,a.io};for(int j=0;j<2;j++){U px=q(x+off[j]),py=q(y+off[j]);if(d(x+off[j]+8)>0&&(!px||!py||px==py))return 0;}}return 1;}
static int mcm_clone(McmArray a,McmHeader*dst,int*ready){*dst=(McmHeader){0};*ready=0;if(!mcm_init(a.prop,(U)dst)||!mcm_copy(a.prop,(U)dst,a.addr))return 0;McmHeader src,copy;if(!mcm_header(a,&src)||!mcm_header(mcm_at(a,(U)dst),&copy)||src.num!=copy.num||(src.data&&src.data==copy.data)||!mcm_independent_strings(a,src,copy))return 0;/* Never destroy a possibly aliased scratch copy. */*ready=1;return mcm_ident(a.prop,a.addr,(U)dst);}
static int mcm_compact(McmTx*t){McmArray a=mcm_at(t->a,(U)&t->clean);McmHeader h;McmSample checked;if(!mcm_legacy_safe(&t->before)||!mcm_scan(a,&checked,0)||!mcm_legacy_safe(&checked)||!mcm_header(a,&h)||checked.old!=t->before.old)return 0;D dst=0,removed=0;for(D i=0;i<h.num;i++){U src=h.data+(U)i*a.stride;D idx=0;int k=mcm_row(a,src,&idx);if(k<0)return 0;if(k==2){if(!mcm_destroy(a.inner,src))return 0;for(D j=0;j<a.stride;j++)((unsigned char*)src)[j]=0;removed++;continue;}U dest=h.data+(U)dst*a.stride;if(dest!=src){/* The destination has been destroyed/zeroed earlier in this pass. Use the actual reflected struct copy, not a shallow pointer move. */if(!mcm_init(a.inner,dest)||!mcm_copy(a.inner,dest,src)||!mcm_ident(a.inner,dest,src)||!mcm_destroy(a.inner,src))return 0;for(D j=0;j<a.stride;j++)((unsigned char*)src)[j]=0;}dst++;}t->clean.num=dst;return removed==t->before.old;}
static int mcm_verify_retained(McmTx*t){McmArray a=t->a;McmHeader h,b;if(!mcm_header(mcm_at(a,(U)&t->clean),&h)||!mcm_header(mcm_at(a,(U)&t->backup),&b)||b.num!=t->before.h.num||h.num!=b.num-t->before.old)return 0;D dst=0;for(D i=0;i<b.num;i++){U src=b.data+(U)i*a.stride;D idx=0;int k=mcm_row(a,src,&idx);if(k<0)return 0;if(k==2)continue;if(dst>=h.num||!mcm_ident(a.inner,h.data+(U)dst*a.stride,src))return 0;dst++;}return dst==h.num;}
/* Re-resolve the exact target and its storage identity before mutation
   or rollback. A stale pointer is not a valid recovery destination. */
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
 /* Do not begin a new live mutation after the callback lease or
    current context has expired. Rollback deliberately has no lease gate:
    an already-attempted copy must still be restored against exact identity. */
 if(!mcm_hidden()||!mcm_tx_owners_valid()||!mcm_tx_defaults_valid()||!mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup)||!dispatch_followup_ready())return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(!t->before.old)continue;if(!mcm_hidden()||!mcm_tx_owners_valid()||!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->backup)||!dispatch_followup_ready())return 0;t->attempted=1;if(!mcm_copy(t->a.prop,t->a.addr,(U)&t->clean)||!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->clean))return 0;metric("MCM_CLEAN_REMOVED=",t->before.old);}
 /* Verify the whole transaction again after the final live copy. */
 if(!mcm_tx_owners_valid()||!mcm_hidden())return 0;
 for(int i=0;i<3;i++){McmTx*t=&mcm_tx[i];if(t->attempted&&(!mcm_tx_target_valid(i)||!mcm_ident(t->a.prop,t->a.addr,(U)&t->clean)))return 0;}
 return mcm_tx_defaults_valid()&&mcm_ident(mcm_defaults.prop,mcm_defaults.addr,(U)&mcm_defaults_backup)&&dispatch_followup_ready();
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
/* Validate each temporary's reflected owner immediately before destruction.
   A failed or exceptional destructor may already have modified the value.
   Retain uncertain scratch bytes; permanently stop optional migration,
   rather than retrying or silently forgetting an unverified release. */
static int mcm_tx_release_value(int index,McmHeader *value,int *ready){
 if(!*ready)return 1;
 int ok=0;
 __try {
  U prop=index==3?mcm_defaults.prop:mcm_tx[index].a.prop;
  if((index==3?mcm_tx_defaults_valid():mcm_tx_target_valid(index))&&mcm_destroy(prop,(U)value))ok=1;
 }__except(1){ok=0;}
 if(!ok){mcm_clean_failed=1;str("MCM_CLEAN_SCRATCH_RELEASE_QUARANTINED\r\n");return 0;}
 *ready=0;*value=(McmHeader){0};return 1;
}
static void mcm_tx_release(void){
 for(int i=0;i<3;i++){
  McmTx*t=&mcm_tx[i];
  if(!mcm_tx_release_value(i,&t->probe,&t->have_probe)||
     !mcm_tx_release_value(i,&t->clean,&t->have_clean)||
     !mcm_tx_release_value(i,&t->backup,&t->have_backup))return;
  *t=(McmTx){0};
 }
 if(!mcm_tx_release_value(3,&mcm_defaults_backup,&mcm_defaults_ready))return;
}

static void mcm_cleaner(McmSample live){
 if(mcm_clean_failed)return;
 if(!mcm_same_binding(mcm_clean_manager,mcm_manager)||!mcm_same_binding(mcm_clean_sub,mcm_subsystem)||!mcm_same_binding(mcm_clean_actor,mcm_actor)){mcm_clean_done=0;mcm_clean_manager=mcm_manager;mcm_clean_sub=mcm_subsystem;mcm_clean_actor=mcm_actor;}
 if(mcm_sub_matches!=1||mcm_actor_matches!=1||!valid_binding(mcm_subsystem)||!valid_binding(mcm_actor)){mcm_clean_status(1,"MCM_CLEAN_WAIT_ACTORS");return;}
 if(mcm_clean_done&&!live.old){McmHeader p,s;if(mcm_header(mcm_clean_pending_cache,&p)&&mcm_header(mcm_clean_save_cache,&s)&&samebytes((unsigned char*)&p,(unsigned char*)&mcm_clean_pending_header,16)&&samebytes((unsigned char*)&s,(unsigned char*)&mcm_clean_save_header,16))return;mcm_clean_done=0;}
 
 if(!mcm_hidden()){mcm_clean_status(2,"MCM_CLEAN_WAIT_MENU_CLOSED");return;}
 if(live.seen!=MCM_FULL){mcm_clean_status(3,"MCM_CLEAN_WAIT_CURRENT_SETTINGS");return;}
 int diag=mcm_clean_state!=4;McmArray pending,save;McmSample defaults,ps,ss;Binding save_owner;
 if(!mcm_resolve(mcm_manager.cls,mcm_manager.obj,mcm_manager.size,"DefaultSettings",&mcm_defaults,diag)||!mcm_resolve(mcm_manager.cls,mcm_manager.obj,mcm_manager.size,"PendingSettings",&pending,diag)||!mcm_save_array(&save,diag,&save_owner)||!mcm_same_layout(mcm_live,mcm_defaults)||!mcm_same_layout(mcm_live,pending)||!mcm_same_layout(mcm_live,save)||!mcm_scan(mcm_defaults,&defaults,diag)||defaults.seen!=MCM_FULL||defaults.old||!mcm_scan(pending,&ps,diag)||!mcm_scan(save,&ss,diag)){mcm_clean_status(4,"MCM_CLEAN_WAIT_VALIDATED_ARRAYS");return;}
 D total=live.old+ps.old+ss.old;if(total&&(!mcm_legacy_safe(&live)||!mcm_legacy_safe(&ps)||!mcm_legacy_safe(&ss))){mcm_clean_status(8,"MCM_CLEAN_DEFERRED_LEGACY_VALUES_NOT_PROVEN_MIGRATED");return;}if(!total){mcm_clean_pending_cache=pending;mcm_clean_save_cache=save;mcm_clean_pending_header=ps.h;mcm_clean_save_header=ss.h;mcm_clean_done=1;mcm_clean_status(5,"MCM_CLEAN_NO_LEGACY_ROWS");return;}
 mcm_tx_save_owner=save_owner;mcm_tx[0].a=mcm_live;mcm_tx[0].before=live;mcm_tx[1].a=pending;mcm_tx[1].before=ps;mcm_tx[2].a=save;mcm_tx[2].before=ss;metric("MCM_CLEAN_PLAN_TOTAL=",total);
 int ok=0;__try {ok=mcm_tx_apply();}__except(1){str("MCM_CLEAN_TRANSACTION_EXCEPTION\r\n");}
 if(!ok){int restored=mcm_rollback();mcm_clean_failed=1;mcm_clean_status(6,restored?"MCM_CLEAN_ABORTED_ROLLBACK_OK":"MCM_CLEAN_ROLLBACK_FAILED_DO_NOT_SAVE");if(!restored){mcm_clean_unsafe=1;return;}}else{mcm_clean_pending_cache=pending;mcm_clean_save_cache=save;mcm_clean_done=mcm_header(pending,&mcm_clean_pending_header)&&mcm_header(save,&mcm_clean_save_header);mcm_clean_status(7,"MCM_CLEAN_SUCCESS_IN_MEMORY (normal game save only)");}
 if(!mcm_tx_releasable()){mcm_clean_failed=1;str("MCM_CLEAN_SCRATCH_QUARANTINED; target identity unavailable\r\n");return;}
 mcm_tx_release();
}
/* Worker only queues. Reads, preflight and migration run on the game thread. */
static int mcm_poll(void){if(mcm_matches!=1||!valid_binding(mcm_manager)){mcm_status(1,"MCM_MANAGER_PENDING");return 0;}mcm_requested=1;return 1;}
/* Poll separately from rank and language; a replacement manager wakes immediately. */
static Binding mcm_poll_owner;
static U mcm_poll_next;
static int mcm_poll_scheduled(U now){
 if(mcm_matches!=1||!valid_binding(mcm_manager)){mcm_poll_owner=(Binding){0};mcm_poll_next=0;settings_status_publish(0);return mcm_poll();}
 if(mcm_poll_owner.obj!=mcm_manager.obj||mcm_poll_owner.item!=mcm_manager.item||mcm_poll_owner.serial!=mcm_manager.serial){
  mcm_poll_owner=mcm_manager;mcm_poll_next=0;settings_status_publish(0);
 }
 if(now<mcm_poll_next)return 0;
 mcm_poll_next=now+4000;return mcm_poll();
}
static int mcm_job_pending(void){return mcm_requested&&mcm_matches==1&&valid_binding(mcm_manager);}
static int mcm_prepare_job(void){mcm_job=mcm_job_pending();if(mcm_job)mcm_requested=0;mcm_result=0;return mcm_job;}
/* A job was prepared but the callback never ran. Preserve the request. */
static void mcm_cancel_job(void){
 if(mcm_job){mcm_requested=1;str("MCM_JOB_REQUEUED\r\n");}
 mcm_job=0;mcm_result=0;
}
static void mcm_execute(void){if(!mcm_job||!valid_binding(mcm_manager)||mcm_clean_unsafe)return;if(!mcm_layout()){mcm_status(2,"MCM_LAYOUT_PENDING");return;}McmArray observed=mcm_live;McmSample a,b;int diag=mcm_state!=3&&mcm_state!=0;if(!mcm_scan(mcm_live,&a,diag)||a.seen!=MCM_FULL){mcm_status(3,"MCM_SETTINGS_INCOMPLETE_OR_DUPLICATE");return;}
 if(!mcm_scan(mcm_live,&b,0)||a.seen!=b.seen||!samebytes((unsigned char*)a.value,(unsigned char*)b.value,sizeof(a.value))||!valid_binding(mcm_manager))return;
 if(!mcm_policy(a.value)){if(mcm_state!=4){for(int i=0;i<47;i++){str("MCM_REJECT_VALUE ");str(mcm_ids[i]);str("=");dec(a.value[i]);str("\r\n");}}mcm_status(4,"MCM_INVALID_SETTINGS");return;}
 if(!mcm_layout()||!mcm_exact_array(observed,mcm_live))return;
 mcm_cleaner(a);
 if(mcm_clean_unsafe||!mcm_layout()||!mcm_exact_array(observed,mcm_live))return;
 if(!mcm_scan(mcm_live,&a,0)||a.seen!=MCM_FULL||!mcm_scan(mcm_live,&b,0)||a.seen!=b.seen||!samebytes((unsigned char*)a.value,(unsigned char*)b.value,sizeof(a.value))||!mcm_policy(a.value)||!valid_binding(mcm_manager))return;
 if(!mcm_layout()||!mcm_exact_array(observed,mcm_live))return;
 mcm_status(0,"MCM_SETTINGS_READY");for(int i=0;i<47;i++)mcm_candidate_values[i]=a.value[i];mcm_result=1;
}
static void mcm_exception(void){mcm_result=0;mcm_live=(McmArray){0};mcm_status(9,"MCM_GAME_THREAD_EXCEPTION");}
static void mcm_report(void){if(!mcm_job)return;mcm_job=0;if(!mcm_result||!valid_binding(mcm_manager)){settings_status_publish(0);return;}settings_status_publish(1);int changed=0;for(int i=0;i<47;i++)if(mcm_candidate_values[i]!=rates[i])changed=1;if(!changed)return;for(int i=0;i<47;i++)if(rates[i]!=mcm_candidate_values[i]){str("MCM_CHANGED ");str(mcm_ids[i]);str("=");dec(mcm_candidate_values[i]);str("\r\n");rates[i]=mcm_candidate_values[i];}settings_generation++;sync_cooldown=0;export_state(0,0);metric("MCM_SETTINGS_APPLIED=",settings_generation);}
