/* Single-producer (claimed callback), single-consumer (XP worker).
   The callback never performs disk I/O or waits for the worker. Complete
   lines only; loss under pressure is bounded and explicitly counted. */
#define GAME_LOG_CAP 256u
#define GAME_LOG_LINE 1024u
typedef struct {D len;char data[GAME_LOG_LINE];} GameLogLine;
static GameLogLine game_log_ring[GAME_LOG_CAP];
static U game_log_head,game_log_tail,game_log_dropped;
static GameLogLine game_log_partial;
static int game_log_oversize;
static D worker_log_thread;
static void game_log_drop(void){__atomic_add_fetch(&game_log_dropped,1,__ATOMIC_RELAXED);}
static void game_log_push(void){
 U head=__atomic_load_n(&game_log_head,__ATOMIC_RELAXED);
 U tail=__atomic_load_n(&game_log_tail,__ATOMIC_ACQUIRE);
 if(game_log_oversize||head-tail>=GAME_LOG_CAP)game_log_drop();
 else{
  GameLogLine *line=&game_log_ring[head%GAME_LOG_CAP];line->len=game_log_partial.len;
  for(D i=0;i<line->len;i++)line->data[i]=game_log_partial.data[i];
  __atomic_store_n(&game_log_head,head+1,__ATOMIC_RELEASE);
 }
 game_log_partial.len=0;game_log_oversize=0;
}
static void game_log_write(const char*s){
 for(;*s;s++){
  if(game_log_partial.len<GAME_LOG_LINE)game_log_partial.data[game_log_partial.len++]=*s;
  else game_log_oversize=1;
  if(*s=='\n')game_log_push();
 }
}
static void game_log_end(void){
 if(game_log_partial.len||game_log_oversize){game_log_drop();game_log_partial.len=0;game_log_oversize=0;}
}
static void worker_log_raw(const char*s,D n){
 D w=0;if(logf!=(H)-1)WriteFile(logf,s,n,&w,0);
}
static void game_log_drain(void){
 U tail=__atomic_load_n(&game_log_tail,__ATOMIC_RELAXED);
 U head=__atomic_load_n(&game_log_head,__ATOMIC_ACQUIRE);
 for(unsigned i=0;i<GAME_LOG_CAP&&tail!=head;i++,tail++){
  GameLogLine *line=&game_log_ring[tail%GAME_LOG_CAP];
  worker_log_raw(line->data,line->len);
  __atomic_store_n(&game_log_tail,tail+1,__ATOMIC_RELEASE);
 }
 U drops=__atomic_exchange_n(&game_log_dropped,0,__ATOMIC_ACQ_REL);
 if(drops){
  char out[64]="GAME_LOG_LINES_DROPPED=";char rev[24];D n=23,k=0;
  do{rev[k++]=(char)('0'+drops%10);drops/=10;}while(drops);
  while(k)out[n++]=rev[--k];out[n++]='\r';out[n++]='\n';worker_log_raw(out,n);
 }
}
static void str(const char*s){
 if(worker_log_thread&&GetCurrentThreadId()!=worker_log_thread){game_log_write(s);return;}
 D n=0;while(s[n])n++;worker_log_raw(s,n);
}
