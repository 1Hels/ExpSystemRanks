static int engine_locale=-1;
/* One retained temporary for ambiguous ownership. Do not retry an uncertain
   destructor or overwrite the value, even if discovery finds a new binding. */
static FString language_ret;
static int language_quarantined;
typedef struct {U prop,vt,fieldclass,init,destroy;} LanguageLife;
static int language_life(U f,LanguageLife *l){
 U p=findprop(f,"ReturnValue"),vt=0,fc=0,init=0,destroy=0,flags=0;D size=0,dim=0,off=0;
 if(!p||!rd(p,&vt,8)||!vt||!rd(p+8,&fc,8)||!fc||
    !rd(p+0x34,&size,4)||!rd(p+0x30,&dim,4)||!rd(p+0x44,&off,4)||!rd(p+0x38,&flags,8)||
    size!=16||dim!=1||off||!(flags&0x400)||!(flags&0x80)||
    !rd(vt+0x160,&init,8)||!rd(vt+0x148,&destroy,8)||
    !executable(init)||!code_page(init)||!executable(destroy)||!code_page(destroy))return 0;
 *l=(LanguageLife){p,vt,fc,init,destroy};return 1;
}
static int language_life_same(Binding f,LanguageLife l){
 LanguageLife now;
 return valid_binding(f)&&ui_fn_ok(UF_LANGUAGE)&&language_life(f.obj,&now)&&
        l.prop==now.prop&&l.vt==now.vt&&l.fieldclass==now.fieldclass&&l.init==now.init&&l.destroy==now.destroy&&valid_binding(f);
}
static void ui_engine_language(void){
 if(language_quarantined||!ui_fn_ok(UF_LANGUAGE))return;
 Binding f=uf[UF_LANGUAGE];LanguageLife l;U cdo=ui_cdo(UF_LANGUAGE);
 if(!cdo||!language_life(f.obj,&l)||!language_life_same(f,l))return;
 char lang[64]={0};int valid=0;
 language_quarantined=1; /* outer exception handler retains this slot */
 ((void(*)(U,U))l.init)(l.prop,(U)&language_ret);
 if(!language_life_same(f,l)){str("LANGUAGE_TEMP_QUARANTINED\r\n");return;}
 int called=ui_call(UF_LANGUAGE,cdo,&language_ret);
 FString ret=language_ret;
 if(ret.num<0||ret.cap<0||ret.num>ret.cap||ret.cap>=4096||
    (!ret.data&&(ret.num||ret.cap))||(ret.data&&!ret.cap)){
  str("LANGUAGE_TEMP_QUARANTINED\r\n");return;
 }
 if(called&&ret.data&&ret.num>1&&ret.num<=64){
  W buf[64];if(rd((U)ret.data,buf,(U)ret.num*2)&&buf[ret.num-1]==0){
   valid=1;for(int i=0;i<ret.num;i++){if(buf[i]>127||(i<ret.num-1&&!buf[i])){valid=0;break;}lang[i]=(char)buf[i];}
  }
 }
 if(!language_life_same(f,l)){str("LANGUAGE_TEMP_QUARANTINED\r\n");return;}
 ((void(*)(U,U))l.destroy)(l.prop,(U)&language_ret);
 language_ret=(FString){0};language_quarantined=0;
 if(valid){D next=(D)locale_match(lang);if((int)next!=engine_locale||!ui_locale_generation){engine_locale=(int)next;ui_locale_index=next;ui_locale_generation++;str("LANGUAGE ");str(locales[next].code);str("\r\n");}}
}
