/* Worker-only bounded fast retry after an applied settings generation.
   Never bypass the existing four-snapshot stability gate. */
typedef struct {unsigned generation,attempts;} RecalcSchedule;
static unsigned recalc_interval(RecalcSchedule *s,unsigned generation,unsigned committed){
 if(s->generation!=generation){s->generation=generation;s->attempts=0;}
 return generation!=committed&&s->attempts<12?3:20;
}
static void recalc_attempt(RecalcSchedule *s,unsigned generation,unsigned committed){
 if(generation!=committed&&s->attempts<12)s->attempts++;
}
