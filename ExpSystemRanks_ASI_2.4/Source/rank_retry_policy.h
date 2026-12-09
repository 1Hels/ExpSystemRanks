#ifndef ESR_RANK_RETRY_POLICY_H
#define ESR_RANK_RETRY_POLICY_H
typedef struct {unsigned pending,fast_attempts;} RankRetry;
/* Worker-only state. Three expedited retries, then ordinary periodic sync.
   UI-only jobs must not clear a pending rank confirmation. */
static inline unsigned rank_retry_result(RankRetry *r,int attempted,int success){
 if(!attempted)return 0;
 if(success){r->pending=0;r->fast_attempts=0;return 0;}
 r->pending=1;
 if(r->fast_attempts>=3)return 0;
 r->fast_attempts++;return 20;
}
#endif
