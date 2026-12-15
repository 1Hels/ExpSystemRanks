/* The first accepted adapter permanently identifies the process-wide core.
   Repeated calls by the same adapter are idempotent; mixed loaders rejected. */
#include "adapter_provenance.h"
static volatile long core_adapter=-1;
static int adapter_claim(unsigned edition){
 if(edition>ESR_ADAPTER_UE4SS)return 0;
 long expected=-1;
 if(__atomic_compare_exchange_n(&core_adapter,&expected,(long)edition,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 1;
 return expected==(long)edition;
}
static const char*adapter_name(void){
 long edition=__atomic_load_n(&core_adapter,__ATOMIC_ACQUIRE);
 return edition==ESR_ADAPTER_ASI?"ASI":edition==ESR_ADAPTER_UE4SS?"UE4SS":"unknown";
}
