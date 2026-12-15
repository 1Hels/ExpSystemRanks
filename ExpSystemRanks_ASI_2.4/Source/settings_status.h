#ifndef ESR_SETTINGS_STATUS_H
#define ESR_SETTINGS_STATUS_H
/* Worker-owned provenance. No rate or rank-policy change here. A missing
   manager cannot prove MCM is absent rather than not initialized yet. */
enum {SETTINGS_DEFAULTS_UNVERIFIED=0,SETTINGS_VERIFIED_MCM=1,SETTINGS_LAST_VERIFIED=2};
typedef struct {unsigned source,ever;unsigned long long verified_at;} SettingsStatus;
static int settings_note(SettingsStatus*s,int verified,unsigned long long now){
 unsigned old=s->source;
 if(verified){s->ever=1;s->source=SETTINGS_VERIFIED_MCM;s->verified_at=now;}
 else s->source=s->ever?SETTINGS_LAST_VERIFIED:SETTINGS_DEFAULTS_UNVERIFIED;
 return old!=s->source;
}
static int settings_expire(SettingsStatus*s,unsigned long long now){
 if(s->source==SETTINGS_VERIFIED_MCM&&now>=s->verified_at&&now-s->verified_at>=12000)return settings_note(s,0,now);
 return 0;
}
static const char*settings_source_name(const SettingsStatus*s){
 return s->source==SETTINGS_VERIFIED_MCM?"verified_mcm":s->source==SETTINGS_LAST_VERIFIED?"last_verified_mcm":"defaults_unverified";
}
#endif
