/* Known game 2.1 regression vectors and diagnostic PE fingerprints. */
typedef struct {unsigned size,stamp,checksum,gobj,gmalloc,fname,process,tick,sid,quest,quest_ins;} GameProfile;
static const GameProfile game_profiles[]={
 {0xb972000u,0x669e7755u,0xa6ccd68u,0xa0ee900u,0x9feb640u,0x1fdcd42u,0x207f260u,0x68feeeu,0xb129778u,0xa2e2590u,0x6afa428u},
 {0xb954000u,0x2b1aeebfu,0xa6b31eeu,0xa0d4980u,0x9fd16c0u,0x1fee8d2u,0x2090df0u,0x68611au,0xb10f588u,0xa2c8610u,0x6b088dcu},
};
static const GameProfile *select_profile(unsigned size,unsigned stamp,unsigned checksum){for(unsigned i=0;i<2;i++)if(game_profiles[i].size==size&&game_profiles[i].stamp==stamp&&game_profiles[i].checksum==checksum)return &game_profiles[i];return 0;}

static int ed_reference_matches(const GameProfile*a,const GameProfile*b){
 return a->gobj==b->gobj&&a->gmalloc==b->gmalloc&&a->fname==b->fname&&a->process==b->process&&a->tick==b->tick&&a->sid==b->sid&&a->quest==b->quest&&a->quest_ins==b->quest_ins;
}
/* A changed PE fingerprint alone is not a reason to reject a matching address
   vector. Unknown vectors require separate ABI preflight and explicit opt-in. */
static const GameProfile *ed_known_layout(const GameProfile *p){
 for(unsigned i=0;i<sizeof(game_profiles)/sizeof(game_profiles[0]);i++)
  if(ed_reference_matches(p,&game_profiles[i]))return &game_profiles[i];
 return 0;
}
