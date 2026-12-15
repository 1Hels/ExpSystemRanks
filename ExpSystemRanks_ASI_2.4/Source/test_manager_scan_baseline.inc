static int scan(U base){U ga=base+profile->gobj, arr=ga+0x10, chunks=q(arr); D max=d(arr+0x10),num=d(arr+0x14),mc=d(arr+0x18),nc=d(arr+0x1c);field("chunks=",chunks);field("num=",num);field("max=",max);field("numChunks=",nc);field("maxChunks=",mc);
if(!chunks||!num||num>max||max>16000000||!nc||nc>mc||mc>1024||((U)nc*65536<num)){str("REJECT array layout\r\n");scan_incomplete=1;hold_xp("invalid object array");return 0;}
Binding found[3]={{0}};D matches[3]={0};D valid=0, candidates=0, failed=0, identified=0; U target=0,targetcls=0; D targetserial=0; U targetitem=0; D targetindex=0; for(D ci=0;ci<nc && (U)ci*65536<num;ci++){U chunk=q(chunks+8ULL*ci);if(!chunk){failed++;continue;}D count=num-ci*65536;if(count>65536)count=65536;for(D off=0;off<count;off+=512){D n=count-off;if(n>512)n=512;if(!rd(chunk+24ULL*off,items,24ULL*n)){failed++;continue;}for(D j=0;j<n;j++){U o=from(items+24*j);if(!o||d(o+0xc)!=ci*65536+off+j)continue;U cls=q(o+0x10);if(!cls||!q(cls))continue;valid++;D sz=d(cls+0x58),flags=d(o+8);if(sz!=0x830){for(int k=0;k<3;k++)if(sz==manager_sizes[k]&&!(flags&0x30)&&q(cls+0x110)!=o){char cn[256];if(name(q(cls+0x18),cn)&&eq(cn,manager_names[k])){matches[k]++;U item=chunk+24ULL*(off+j);found[k]=(Binding){o,cls,item,d(item+0x10),ci*65536+off+j,sz};}}continue;}{if(candidates<100){str("candidate ");hex(o);str(" class=");hex(cls);str(" classFName=");hex(q(cls+0x18));str(" objectFName=");hex(q(o+0x18));str(" flags=");hex(flags);str(" index=");hex(ci*65536+off+j);str("\r\n");}char cn[256]; if(name(q(cls+0x18),cn)){if(candidates<100){str(" className=");str(cn);str("\r\n");}if(eq(cn,"AnalyticsManager") && !(flags&0x30) && q(cls+0x110)!=o){identified++;target=o;targetcls=cls;targetitem=chunk+24ULL*(off+j);targetindex=ci*65536+off+j;targetserial=d(targetitem+0x10);}}}candidates++;}}}field("validObjects=",valid);field("size830Candidates=",candidates);field("failedReads=",failed);field("identified_live=",identified);for(int k=0;k<3;k++){str("MANAGER ");str(manager_names[k]);metric(" matches=",matches[k]);}
 if(failed||!names_ok||q(arr)!=chunks||d(arr+0x14)<num){scan_incomplete=1;str("MANAGER_SCAN_INCOMPLETE; no new binding\r\n");return 0;}
 scan_incomplete=0;int changed=0;
 for(int k=0;k<3;k++){
  Binding next=matches[k]==1&&valid_binding(found[k])?found[k]:(Binding){0};
  if(managers[k].obj!=next.obj||managers[k].item!=next.item||managers[k].serial!=next.serial)changed=1;
  managers[k]=next;
 }
 Binding a={target,targetcls,targetitem,targetserial,targetindex,0x830};
 if(identified==1&&valid_binding(a)){
  if(bound!=target||bounditem!=targetitem||boundserial!=targetserial)changed=1;
  bound=target;boundcls=targetcls;bounditem=targetitem;boundserial=targetserial;boundindex=targetindex;
  if(changed){hold_xp("new binding");reject_count=0;snapshot(target,targetcls,targetserial);}
 }else {bound=0;hold_xp("no unique manager");str("No unique live AnalyticsManager; no snapshot\r\n");}
 str("DONE\r\n");return changed;
}
