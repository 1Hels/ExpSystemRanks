#ifndef ESR_UI_POLICY_H
#define ESR_UI_POLICY_H
/* A widget may exist before a valid XP sample. Never display zero or a stale
   save's XP as a confirmed value during HOLD; readiness transitions repaint. */
static inline int esr_ui_ready(int xp_have,int hold){return xp_have&&!hold;}
static inline int esr_ui_values_dirty(int previous,int ready,unsigned long long previous_xp,unsigned long long xp,unsigned previous_generation,unsigned generation,unsigned previous_locale,unsigned locale){
 return previous!=ready||previous_locale!=locale||(ready&&(previous_xp!=xp||previous_generation!=generation));
}
#endif
