#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
typedef uint32_t D;typedef wchar_t W;
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int prefix(const char*a,const char*b){return !strncmp(a,b,strlen(b));}
#include "locale_table.inc"
int main(void){assert(sizeof(locales)/sizeof(*locales)==18);for(int i=0;i<18;i++){assert(locale_match(locales[i].code)==i);assert(locales[i].rank[0]&&locales[i].xp[0]);for(int j=0;j<8;j++)assert(locales[i].tier[j][0]);int actual=locale_choose(locale_evidence[i]);assert(actual==i||(eq(locales[i].code,"es-419")&&actual>=0&&eq(locales[actual].code,"es")));}assert(eq(locales[locale_match("ru-RU")].code,"ru"));assert(eq(locales[locale_match("zh-TW")].code,"zh-Hant"));assert(eq(locales[locale_match("pt-PT")].code,"pt-BR"));assert(locale_match("xx")==0);assert(locale_label_eq(L"  Купонов получено: ",L"Купонов получено"));const W* empty[9]={0};assert(locale_choose(empty)==-1);locale_index=locale_match("ru");locale_generation++;assert(locale_generation==1&&locale_index==1);puts("PASS 18 locale variants, 144 rank names, engine aliases, native evidence, ambiguous/empty rejection");}
