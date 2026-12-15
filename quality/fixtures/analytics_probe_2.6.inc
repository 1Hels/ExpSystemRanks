static void analytics_layout_probe(U o,D serial){
 if(analytics_layout_obj!=o||analytics_layout_serial!=serial){analytics_layout_done=0;analytics_confirmations=0;analytics_retry=0;analytics_misses=0;analytics_layout_mode=0;analytics_layout_obj=o;analytics_layout_serial=serial;}
 if(analytics_layout_done)return;
 U now=GetTickCount64();if(now<analytics_retry)return;
 analytics_retry=now+2000;
 /* During initial load, avoid repeatedly scanning all fields when the
    known reference kill table is still empty. Unknown layouts never use it. */
 D ready_count=0;int populated=0;
 if(layout_profile&&analytics_layout_mode==2)populated=snapmap(o,analytics_live.kills,16,&ready_count)&&ready_count>0;
 if(!analytics_probe_ready(layout_profile!=0,analytics_layout_mode,populated))return;
 D localids[18]={0},wc=0,wo=0,sc=0,so=0;
 D go[264],ko[264],gc[264],kc[264];U gt[264],kt[264];unsigned gn=0,kn=0;
 char a[128];
 str("ANALYTICS_LAYOUT_BEGIN\r\n");
 for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,16,&count)||count!=18)continue;
  D tmp[18]={0};unsigned seen=0;int ok=1;
  for(D i=0;i<slots;i++)if(active(i)){
   unsigned char*e=entries+i*16;int j=analytics_weight_index(u32(e+4));D id=u32(e);
   if(j<0||!analytics_unique(&seen,(unsigned)j,18)||!sid(image,id,a)){ok=0;break;}tmp[j]=id;
  }
  for(unsigned i=0;i<18;i++)for(unsigned j=0;j<i;j++)if(tmp[i]==tmp[j])ok=0;
  if(ok&&seen==0x3ffff){wc++;wo=off;for(unsigned i=0;i<18;i++)localids[i]=tmp[i];field("ANALYTICS_WEIGHT_CANDIDATE=",off);}
 }
 if(wc==1)for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,12,&count)||count!=18)continue;
  unsigned seen=0;int ok=1;
  for(D i=0;i<slots;i++)if(active(i)){
   D id=u32(entries+i*12);unsigned j=0;while(j<18&&localids[j]!=id)j++;
   if(!analytics_unique(&seen,j,18)){ok=0;break;}
  }
  if(ok&&seen==0x3ffff){sc++;so=off;field("ANALYTICS_SPECIES_CANDIDATE=",off);}
 }
 for(D off=0x28;off+80<=0x830;off+=8){
  D count;if(!snapmap(o,off,16,&count)||!count)continue;
  unsigned seen=0;int general=count<=14,kill=1;U sum=0,total=0;
  for(D i=0;i<slots;i++)if(active(i)){
   unsigned char*e=entries+i*16;D id=u32(e),v=u32(e+4);
   if(v>0x7fffffff){general=kill=0;break;}
   if(general&&!analytics_unique(&seen,id,14))general=0;
   if(id==1)total=v;
   if(kill&&(!v||!sid(image,id,a)))kill=0;
   sum+=v;
  }
  if(general&&(seen&2)&&gn<264){go[gn]=off;gt[gn]=total;gc[gn++]=count;}
  if(kill&&off!=wo&&kn<264){ko[kn]=off;kt[kn]=sum;kc[kn++]=count;}
 }
 unsigned pairs=0,reference_pairs=0;D gp=0,kp=0;
 for(unsigned i=0;i<gn;i++)for(unsigned j=0;j<kn;j++)if(go[i]!=ko[j]&&analytics_pair(gt[i],kt[j],gc[i],kc[j])){
  AnalyticsOffsets pair={wo,so,go[i],ko[j]};
  if(wc!=1||sc!=1||!analytics_offsets_ok(pair,0x830))continue;
  if(analytics_offsets_equal(pair,analytics_reference()))reference_pairs++;
  pairs++;gp=go[i];kp=ko[j];str("ANALYTICS_KILL_PAIR general=");hex(gp);str(" kills=");hex(kp);str(" total=");dec(gt[i]);str("\r\n");
 }
 metric("ANALYTICS_WEIGHT_COUNT=",wc);metric("ANALYTICS_SPECIES_COUNT=",sc);metric("ANALYTICS_KILL_PAIR_COUNT=",pairs);
 AnalyticsOffsets candidate={wo,so,gp,kp};
 int anchors=wc==1&&sc==1&&sid_anchors(localids[3],localids[4],localids[7]);
 int unique=anchors&&pairs==1&&analytics_offsets_ok(candidate,0x830);
 analytics_retry=now+analytics_retry_ms(&analytics_misses,unique);
 if(unique){
  str(analytics_offsets_equal(candidate,analytics_reference())?"ANALYTICS_LAYOUT_REFERENCE_MATCH\r\n":"ANALYTICS_LAYOUT_REFERENCE_DIFFERENT\r\n");
  if(analytics_confirmations&&analytics_offsets_equal(candidate,analytics_pending))analytics_confirmations++;
  else{analytics_pending=candidate;analytics_confirmations=1;}
  if(analytics_confirmations>=2){
   /* Stage a validated candidate; production selects all tables atomically. */
   if(analytics_offsets_ok(candidate,0x830)){
    analytics_live=candidate;analytics_layout_mode=1;analytics_layout_done=1;
    str("ANALYTICS_DYNAMIC_ACTIVE\r\n");
   }else{analytics_layout_mode=0;str("ANALYTICS_LAYOUT_MOVED_UNVERIFIED\r\n");}
  }
 }else{
  analytics_confirmations=0;str("ANALYTICS_LAYOUT_AMBIGUOUS\r\n");
  if(layout_profile&&anchors&&reference_pairs==1)str("ANALYTICS_REFERENCE_CORROBORATED_AMBIGUITY\r\n");
  metric("ANALYTICS_RETRY_DELAY_MS=",analytics_retry-now);
 }
 if(!analytics_layout_mode&&layout_profile){
  analytics_live=analytics_reference();analytics_layout_mode=2;
  str("ANALYTICS_REFERENCE_FALLBACK\r\n");
 }
 str("ANALYTICS_LAYOUT_END\r\n");
}
