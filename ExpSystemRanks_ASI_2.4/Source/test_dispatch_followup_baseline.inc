static void dispatch_followups(U started){U next;
 if(queued_mcm){if(dispatch_context_ready()){__try {mcm_execute();} __except(1) {mcm_exception();}}else mcm_cancel_job();}
 next=perf_clock();dispatch_job_us[1]=perf_elapsed(started,next);started=next;
 if(queued_language&&dispatch_context_ready()){__try {ui_language();} __except(1) {str("LANGUAGE_QUERY_EXCEPTION\r\n");}}
 next=perf_clock();dispatch_job_us[2]=perf_elapsed(started,next);started=next;
 if(queued_ui&&dispatch_context_ready()){__try {ui_execute();} __except(1) {ui_exception();}}
 next=perf_clock();dispatch_job_us[3]=perf_elapsed(started,next);
}
