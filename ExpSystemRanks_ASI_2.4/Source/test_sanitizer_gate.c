/* Test-only negative control: deliberately undefined signed arithmetic.
   Never linked into the game or used by the production build. */
#include <limits.h>
int main(void){
 volatile int v=INT_MAX;
 volatile int one=1;
 volatile int result=v+one;
 (void)result;
 return 0;
}
