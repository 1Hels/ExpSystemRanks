#ifndef ESR_DEATH_API_H
#define ESR_DEATH_API_H
/* Stable Windows x64 C ABI. Result is caller-owned; error string is borrowed
   until the next reader call. The reader is used by one worker only. */
typedef struct {unsigned int active,count,deaths,known; unsigned char id[16];} DeathSample;
_Static_assert(sizeof(DeathSample)==32,"DeathSample ABI size");
_Static_assert(__builtin_offsetof(DeathSample,id)==16,"DeathSample ABI offset");
#if defined(_WIN32) && defined(DCR_BUILD_DLL)
#define DCR_API __declspec(dllexport)
#elif defined(_WIN32)
#define DCR_API __declspec(dllimport)
#else
#define DCR_API
#endif
DCR_API int esr_death_read(const unsigned short*,DeathSample*);
DCR_API const char* esr_death_error(void);
DCR_API void esr_death_reset(void);
DCR_API void esr_death_set_platform(int);
#endif
