/* All seven tables are activated together, never as a partial mix.
   Known profiles keep the validated reference fallback. Dynamic experimental
   layouts require all seven tables confirmed and structurally valid; no
   reference fallback is permitted for an unknown ABI. */
typedef struct {unsigned weight,species,general,kills,artifacts,rare,anomalies,blueprints,catalog;} ESRTableLayout;
static int esr_tables_valid(ESRTableLayout t,unsigned size){
 unsigned v[]={t.weight,t.species,t.general,t.kills,t.artifacts,t.rare,t.anomalies,t.blueprints,t.catalog};
 for(unsigned i=0;i<9;i++){
  if(v[i]<0x28||(v[i]&7)||v[i]>size||size-v[i]<80)return 0;
  for(unsigned j=0;j<i;j++){unsigned a=v[i],b=v[j];if((a>b?a-b:b-a)<80)return 0;}
 }
 return 1;
}
static int esr_tables_mode_ex(int known,int dynamic,int confirmed,ESRTableLayout t,unsigned size){
 if(known)return confirmed&&esr_tables_valid(t,size)?1:2;
 if(dynamic&&confirmed&&esr_tables_valid(t,size))return 1;
 return 0;
}
static inline int esr_tables_mode(int known,int confirmed,ESRTableLayout t,unsigned size){
 return esr_tables_mode_ex(known,0,confirmed,t,size);
}
