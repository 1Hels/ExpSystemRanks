/* Independent semantic recognizers for sparse maps. A fresh save may have an
   empty kills map; that is accepted only when a validated nonempty general map
   reports zero total, never paired with a nonzero total or missing general map. */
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
 if(!gcount)return 0;
 if(!kcount)return general==0&&kills==0;
 return general&&general==kills;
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
/* Dynamic discovery accepts a unique pair. When live data contains several
   structurally plausible pairs, a validated reference candidate (also found
   in the current scan, weight/species unique and SID anchors valid) resolves
   the ambiguity; anything else remains fail-closed. */
static int analytics_choose_pair(unsigned pairs,unsigned reference_pairs,int anchors,AnalyticsOffsets candidate,AnalyticsOffsets reference,AnalyticsOffsets*out){
 if(!anchors||!pairs)return 0;
 if(pairs==1){*out=candidate;return 1;}
 if(reference_pairs==1&&analytics_offsets_ok(reference,0x830)){*out=reference;return 2;}
 return 0;
}
