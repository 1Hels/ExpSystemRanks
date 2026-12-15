static void pending_export_retry(U *next,U now){
 if((xp_have&&!hold)||exported==1||!statepath[0]){*next=0;return;}
 if(now<*next)return;
 *next=now+2000;export_state(0,0);
}
