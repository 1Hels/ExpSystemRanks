#include <assert.h>
#include <stdio.h>
#include "rank_retry_policy.h"
int main(void){
 RankRetry r={0};
 assert(rank_retry_result(&r,1,0)==20&&r.pending);
 assert(rank_retry_result(&r,0,1)==0&&r.pending);
 assert(rank_retry_result(&r,1,0)==20);
 assert(rank_retry_result(&r,1,0)==20);
 assert(rank_retry_result(&r,1,0)==0&&r.pending);
 assert(rank_retry_result(&r,1,1)==0&&!r.pending&&!r.fast_attempts);
 assert(rank_retry_result(&r,1,0)==20);
 puts("rank retry policy OK");return 0;
}
