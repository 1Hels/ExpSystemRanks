#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
typedef uint32_t D;typedef uint64_t U;typedef void*H;
static H logf=(H)1;
static _Thread_local D thread_id=1;
static D GetCurrentThreadId(void){return thread_id;}
static char sink[8*1024*1024];static size_t used;
static int WriteFile(H f,const void*s,D n,D*w,void*o){
 (void)o;assert(f==logf&&thread_id==1);assert(used+n<sizeof(sink));memcpy(sink+used,s,n);used+=n;sink[used]=0;*w=n;return 1;
}
#include "game_log.inc"
static void *producer(void*unused){
 (void)unused;thread_id=2;
 for(unsigned i=0;i<10000;i++){str("G:");str("one");str("\r\n");}
 game_log_end();return 0;
}
int main(void){
 worker_log_thread=1;thread_id=2;str("game ");str("line\r\n");assert(!used);
 thread_id=1;str("worker\r\n");game_log_drain();assert(!strcmp(sink,"worker\r\ngame line\r\n"));
 used=0;sink[0]=0;thread_id=2;
 for(unsigned i=0;i<GAME_LOG_CAP+5;i++)str("queued\r\n");
 str("partial");game_log_end();thread_id=1;game_log_drain();
 assert(strstr(sink,"GAME_LOG_LINES_DROPPED=6\r\n")&&game_log_head==game_log_tail);
 used=0;sink[0]=0;thread_id=2;
 for(unsigned i=0;i<GAME_LOG_LINE+1;i++)str("x");str("\n");str("next\r\n");
 thread_id=1;game_log_drain();assert(!strcmp(sink,"next\r\nGAME_LOG_LINES_DROPPED=1\r\n"));
 used=0;sink[0]=0;pthread_t t;assert(!pthread_create(&t,0,producer,0));
 for(unsigned i=0;i<2000;i++){game_log_drain();sched_yield();}
 assert(!pthread_join(t,0));game_log_drain();assert(game_log_head==game_log_tail);
 unsigned lines=0,drops=0;char *line=sink;
 while(*line){char*end=strchr(line,'\n');assert(end);*end=0;
  if(!strcmp(line,"G:one\r"))lines++;
  else {unsigned n=0;assert(sscanf(line,"GAME_LOG_LINES_DROPPED=%u",&n)==1);drops+=n;}
  line=end+1;
 }
 assert(lines+drops==10000);
 puts("PASS actual callback log queue: fragment isolation, saturation, partial/oversize loss accounting, concurrent producer/consumer");
 return 0;
}
