static int ui_anchor_reject(const char *why){
 str("UI_AUTO_ANCHOR_REJECT ");str(why);str("\r\n");ui_pending_reset();metadata_page_requested=1;return 0;
}
static int ui_anchor_step(U now){
 U arr=image+profile->gobj+0x10;unsigned char hdr[32];
 if(!rd(arr,hdr,32))return ui_anchor_reject("array read");
 U chunks=from(hdr);D max=u32(hdr+16),num=u32(hdr+20),mc=u32(hdr+24),nc=u32(hdr+28);
 if(!chunks||!num||num>max||max>16000000||!nc||nc>mc||mc>1024||(U)nc*65536<num)return ui_anchor_reject("array layout");
 if(!ui_anchor_chunks){
  ui_anchor_chunks=chunks;ui_anchor_limit=ui_anchor_cursor=num;ui_anchor_started=now;
  for(D i=0;i<1024;i++)ui_anchor_seen[i]=0;
  ui_pending_sample=ui_pending_panel=ui_pending_artifact=(Binding){0};ui_anchor_conflict=0;
 }
 if(chunks!=ui_anchor_chunks||num!=ui_anchor_limit||now-ui_anchor_started>60000||!names_ok)return ui_anchor_reject("registry extent or expiry");
 D budget=4096;U started=perf_clock();
 while(ui_anchor_cursor&&budget){
  D end=ui_anchor_cursor,ci=(end-1)/65536,off=(end-1)%65536+1,n=off<64?off:64;if(n>budget)n=budget;
  U ch=0;
  if(!rd(chunks+8ULL*ci,&ch,8)||!ch||(ui_anchor_seen[ci]&&ui_anchor_seen[ci]!=ch)||!rd(ch+24ULL*(off-n),items,24ULL*n))return ui_anchor_reject("chunk change/read");
  ui_anchor_seen[ci]=ch;
  for(D j=n;j>0;j--){
   U o=from(items+24*(j-1));if(!o)continue;
   U outer=0;D idx=0;
   if(!rd(o+0x20,&outer,8)||!rd(o+0xc,&idx,4)||idx!=end-n+j-1)return ui_anchor_reject("object metadata");
   if(outer==ui_pending_tree.obj){if(!object_valid(o))return ui_anchor_reject("candidate identity");ui_anchor(o);if(ui_anchor_conflict)return ui_anchor_reject("anchor conflict");}
  }
  ui_anchor_cursor-=n;budget-=n;
  if(started&&perf_elapsed(started,perf_clock())>=15000)return 0;
 }
 if(ui_anchor_cursor)return 0;
 for(D ci=0;ci<=(ui_anchor_limit-1)/65536;ci++){U ch=0;if(!ui_anchor_seen[ci]||!rd(chunks+8ULL*ci,&ch,8)||ch!=ui_anchor_seen[ci])return ui_anchor_reject("chunk replaced before commit");}
 if(!rd(arr,hdr,32)||from(hdr)!=chunks||u32(hdr+20)!=ui_anchor_limit)return ui_anchor_reject("registry changed before commit");
 if(ui_commit_page())return 1;
 return ui_anchor_reject("incomplete or rejected candidates");
}
static int ui_auto_discover(void){
 if(ui_bound()){metadata_page_requested=0;return 1;}if(ui_active_view_conflict)return 0;
 U arr=image+profile->gobj+0x10;D num=d(arr+0x14);
 if(ui_pending_page.obj&&(!ui_page_owner_ok(ui_pending_page.obj)||!valid_binding(ui_pending_page)||!valid_binding(ui_pending_tree)||ui_ptr(ui_pending_page.obj,"WidgetTree")!=ui_pending_tree.obj))ui_pending_reset();
 if(ui_pending_page.obj)return ui_anchor_step(GetTickCount64());
 if(valid_binding(upage)&&ui_bind_page(upage.obj,num))return 1;
 if(ui_pending_page.obj)return 0;
 if(valid_binding(ui_active_view)&&!ui_active_view_conflict){
  U page=ui_ptr(ui_active_view.obj,"StatisticPage");
  if(page&&ui_bind_page(page,num))return 1;
  if(ui_pending_page.obj)return 0;
 }
 metadata_page_requested=1;return 0;
}

