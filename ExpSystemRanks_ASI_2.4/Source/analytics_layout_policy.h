/* Independent semantic recognizers for nonempty sparse maps.
   Candidate selection never changes production reads in Alpha 10. */
static int analytics_weight_index(unsigned v){
 static const unsigned w[]={5,10,15,20,25,27,30,35,40,50,55,60,65,70,75,80,85,90};
 for(unsigned i=0;i<18;i++)if(w[i]==v)return (int)i;
 return -1;
}
static int analytics_unique(unsigned *seen,unsigned id,unsigned limit){
 if(id>=limit||id>=32||(*seen&(1u<<id)))return 0;
 *seen|=1u<<id;return 1;
}
static int analytics_pair(unsigned long long general,unsigned long long kills,unsigned gcount,unsigned kcount){
 return gcount&&kcount&&general&&general==kills;
}

typedef struct {unsigned weight,species,general,kills;} AnalyticsOffsets;
static int analytics_offsets_ok(AnalyticsOffsets a,unsigned size){
 unsigned v[]={a.weight,a.species,a.general,a.kills};
 for(unsigned i=0;i<4;i++){
  if(v[i]<0x28||(v[i]&7)||v[i]>size||size-v[i]<80)return 0;
  for(unsigned j=0;j<i;j++)if(v[i]>=v[j]?v[i]-v[j]<80:v[j]-v[i]<80)return 0;
 }
 return 1;
}
static int analytics_offsets_equal(AnalyticsOffsets a,AnalyticsOffsets b){
 return a.weight==b.weight&&a.species==b.species&&a.general==b.general&&a.kills==b.kills;
}
static AnalyticsOffsets analytics_reference(void){return (AnalyticsOffsets){0x280,0x190,0x2f0,0x340};}
