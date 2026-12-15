static int ui_update(U xp,int fresh){
 int ready=ui_job_ready;D tier=0;W buf[64];int n=0;
 if(ready){tier=1;while(tier<8&&xp>=thresholds[tier])tier++;ui_num(buf,&n,xp);buf[n++]=' ';buf[n++]='/';buf[n++]=' ';if(tier<8)ui_num(buf,&n,thresholds[tier]);else{buf[n++]='M';buf[n++]='A';buf[n++]='X';}}
 else buf[n++]=0x2014;
 buf[n]=0;fresh=fresh||ui_last_ready!=ready;
 for(int i=0;i<4;i++)if(!valid_binding(utext[i])){metric("UI_TEXT_BINDING_FAIL_FIELD=",i);return 0;}
 if((fresh||ui_lastlang!=locale_generation)&&(!ui_set(0,utext[0].obj,locales[locale_index].rank)||!ui_set(2,utext[2].obj,locales[locale_index].xp)))return 0;
 static const W pending[]={0x2014,0};
 if((fresh||ui_lasttier!=tier||ui_lastlang!=locale_generation)&&!ui_set(1,utext[1].obj,ready?locales[locale_index].tier[tier-1]:pending))return 0;
 if((fresh||(ready&&(ui_lastxp!=xp||ui_lastgen!=committed_generation)))&&!ui_set(3,utext[3].obj,buf))return 0;
 if(ui_last_ready!=ready){str(ready?"UI_DATA_READY\r\n":"UI_DATA_PENDING\r\n");metric("UI_DATA_AT_MS=",GetTickCount64());}
 ui_last_ready=ready;ui_lastlang=locale_generation;ui_lasttier=tier;ui_lastxp=xp;ui_lastgen=committed_generation;return 1;
}
