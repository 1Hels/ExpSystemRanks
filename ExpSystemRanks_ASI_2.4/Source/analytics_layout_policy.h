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
