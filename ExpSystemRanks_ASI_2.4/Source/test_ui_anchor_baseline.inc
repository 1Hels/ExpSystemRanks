static int ui_auto_discover(void){if(ui_bound()){metadata_page_requested=0;return 1;}if(ui_active_view_conflict)return 0;U arr=image+(profile->gobj+0x10),chunks=q(arr);D num=d(arr+0x14),max=d(arr+0x10),nc=d(arr+0x1c);if(!chunks||!num||num>max||max>16000000||!nc||nc>1024||(U)nc*65536<num)return 0;
 /* Match the proven F7 ownership scan, but amortize it over worker cycles. */
 if(ui_pending_page.obj&&(!ui_page_owner_ok(ui_pending_page.obj)||!valid_binding(ui_pending_page)||!valid_binding(ui_pending_tree)||ui_ptr(ui_pending_page.obj,"WidgetTree")!=ui_pending_tree.obj))ui_pending_reset();
 D budget=4096;U started=perf_clock();
 if(ui_pending_page.obj){if(!ui_anchor_cursor||ui_anchor_cursor>num)ui_anchor_cursor=num;while(ui_anchor_cursor&&budget&&names_ok){D end=ui_anchor_cursor,ci=(end-1)/65536,off=(end-1)%65536+1,n=off<512?off:512;if(n>budget)n=budget;U ch=q(chunks+8ULL*ci);ui_anchor_cursor-=n;budget-=n;if(!ch||!rd(ch+24ULL*(off-n),items,24ULL*n)){ui_pending_reset();metadata_page_requested=1;return 0;}for(D j=n;j>0;j--){U o=from(items+24*(j-1));U outer=0;if(!o)continue;__try{outer=*(volatile U*)(o+0x20);}__except(1){continue;}if(outer==ui_pending_tree.obj)ui_anchor(o);}if(ui_anchor_conflict){str("UI_AUTO_ANCHOR_CONFLICT\r\n");ui_pending_reset();metadata_page_requested=1;return 0;}if(!ui_anchor_cursor&&ui_commit_page())return 1;if(started&&perf_elapsed(started,perf_clock())>=15000)return 0;}if(!ui_anchor_cursor){str("UI_AUTO_ANCHOR_RETRY\r\n");ui_pending_reset();}return 0;}
 if(valid_binding(upage)&&ui_bind_page(upage.obj,num))return 1;if(ui_pending_page.obj)return 0;
 /* Without a proven active view, only a complete metadata pass may
    identify a unique page. Never bind the first page found in the registry. */
 if(valid_binding(ui_active_view)&&!ui_active_view_conflict){
  U page=ui_ptr(ui_active_view.obj,"StatisticPage");
  if(page&&ui_bind_page(page,num))return 1;
  if(ui_pending_page.obj)return 0;
 }
 metadata_page_requested=1;return 0;
}

