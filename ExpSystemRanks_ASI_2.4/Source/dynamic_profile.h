#ifndef ESR_DYNAMIC_PROFILE_H
#define ESR_DYNAMIC_PROFILE_H
/* Runtime-resolved address vector. The core never compiles known executable
   profiles or PE fingerprints into activation: test reference vectors stay in
   test-only fixture headers outside the production include graph. */
typedef struct {unsigned size,stamp,checksum,gobj,gmalloc,fname,process,tick,sid,quest,quest_ins;} GameProfile;
#endif
