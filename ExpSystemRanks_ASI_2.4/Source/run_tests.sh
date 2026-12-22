#!/bin/sh
# Portable logic, mocked engine transaction and original OOZ decoder tests.
# Optional argument: directory containing upstream xml.kraken, xml.mermaid, xml.selkie.
set -eu
cd "$(dirname "$0")"
b=$(mktemp -d); trap 'rm -rf "$b"' EXIT
# All legacy sanitizer replays must fail on the first diagnostic. The
# negative control below demonstrates the default UBSan recovery behavior
# and verifies the stricter environment before real tests run.
export UBSAN_OPTIONS=halt_on_error=1
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
clang -O1 -g -fsanitize=undefined test_sanitizer_gate.c -o "$b/test_sanitizer_gate"
UBSAN_OPTIONS=halt_on_error=0 "$b/test_sanitizer_gate" >"$b/ubsan-prior.log" 2>&1
grep -q 'runtime error: signed integer overflow' "$b/ubsan-prior.log"
if "$b/test_sanitizer_gate" >"$b/ubsan-strict.log" 2>&1; then
 echo "FAIL sanitizer gate: UBSan diagnostic returned success"; exit 1
fi
grep -q 'runtime error: signed integer overflow' "$b/ubsan-strict.log"
echo "PASS sanitizer gate: prior recoverable UBSan error reproduced; strict run returns failure"

for f in test_combined test_gate test_rank_policy test_mcm test_death_policy test_locale test_text_storage test_game_profiles test_tick_slot test_recalc_schedule test_save_platform test_layout_activation test_schema_field test_analytics_xref test_analytics_leaf test_analytics_layout test_analytics_offsets test_analytics_probe_schedule test_blueprint_policy test_opaque_code_policy test_opaque_semantic_policy test_descriptor_policy test_opaque_chain_policy test_table_activation test_partial_layout_policy test_external_layout_policy test_time_layout_policy test_rank_retry_policy test_rebind_schedule test_perf_policy test_dispatch_schedule test_ui_policy test_load_schedule test_ui_layout_policy test_recovery_schedule test_dispatch_recovery; do
 cc -O2 "$f.c" -o "$b/$f"; "$b/$f"
done
cc -O2 -DPRIOR test_recovery_flap.c -o "$b/test_recovery_flap_prior"
"$b/test_recovery_flap_prior"
cc -O2 test_recovery_flap.c -o "$b/test_recovery_flap"
"$b/test_recovery_flap"
cc -O2 -DPRIOR test_load_flap.c -o "$b/test_load_flap_prior"
"$b/test_load_flap_prior"
cc -O2 test_load_flap.c -o "$b/test_load_flap"
"$b/test_load_flap"
python3 test_tick_runtime.py
python3 test_dispatch_publish.py
clang -O1 -g -fsanitize=address,undefined -pthread -DPRIOR test_dispatch_ticket_threads.c -o "$b/test_ticket_threads_prior"
"$b/test_ticket_threads_prior"
clang -O1 -g -fsanitize=address,undefined -pthread test_dispatch_ticket_threads.c -o "$b/test_ticket_threads"
"$b/test_ticket_threads"
python3 test_rank_mcm_order.py
python3 test_dispatch_retry.py
python3 test_dispatch_completion.py
python3 test_dispatch_followups.py
python3 test_log_path.py
python3 test_bootstrap.py
python3 test_no_known_profiles.py
python3 test_worker_init.py
python3 test_context.py
python3 test_ui_owner.py
python3 test_ui_icon_owner.py
python3 test_export_baseline.py
python3 test_pending_export.py
python3 test_ui_snapshot.py
clang -O1 -g -fsanitize=address,undefined -pthread test_game_log.c -o "$b/test_game_log"
"$b/test_game_log"
python3 test_worker_overrun.py
python3 test_external_snapshot.py
python3 test_frame_recheck.py
python3 test_progress_commit.py
python3 test_native_entry.py
python3 test_name_state.py
python3 test_language_lifetime.py
python3 test_text_lifecycle.py
python3 test_ui_set_continuity.py
python3 test_parameter_guard.py
python3 test_ui_cleanup.py
python3 test_ui_mount.py
python3 test_ui_layout_lifecycle.py
python3 test_ui_layout_boundary.py
python3 test_ui_page.py
 python3 test_findprop.py
 python3 test_ui_method.py
 python3 test_ui_selection.py
 python3 test_ui_ptr.py
 python3 test_ui_page_owner.py
 python3 test_object_valid.py
 python3 test_binding_extent.py
python3 test_ui_walk.py
python3 test_ui_anchor.py
python3 test_active_view.py
python3 test_manager_scan.py
python3 test_metadata_scan.py
python3 test_f7.py
python3 test_metadata_admission.py
python3 test_mcm_status.py
python3 test_mcm_string.py
python3 test_mcm_hidden.py
python3 test_mcm_resolve.py
python3 test_mcm_save_array.py
python3 test_mcm_tx_target.py
python3 test_mcm_release.py
clang -O1 -g -fsanitize=address,undefined test_mcm_legacy_baseline.c -o "$b/test_mcm_legacy_baseline"
"$b/test_mcm_legacy_baseline"
clang -O1 -g -fsanitize=address,undefined test_mcm_transaction.c -o "$b/test_mcm_transaction"
"$b/test_mcm_transaction"
for f in EmbeddedOozC.cpp ooz/kraken.cpp ooz/bitknit.cpp ooz/lzna.cpp; do
 g++ -O2 -DNDEBUG -msse4.1 -c "$f" -o "$b/$(basename "$f").o"
done
cc -O2 -c test_death_parser.c -o "$b/test_death_parser.o"
g++ "$b/test_death_parser.o" "$b/EmbeddedOozC.cpp.o" "$b/kraken.cpp.o" "$b/bitknit.cpp.o" "$b/lzna.cpp.o" -o "$b/test_death_parser"
"$b/test_death_parser"
if [ "$#" -gt 0 ]; then
 g++ -O2 -msse4.1 test_ooz_vectors.cpp "$b/EmbeddedOozC.cpp.o" "$b/kraken.cpp.o" "$b/bitknit.cpp.o" "$b/lzna.cpp.o" -o "$b/test_ooz_vectors"
 "$b/test_ooz_vectors" "$1/xml.kraken" "$1/xml.mermaid" "$1/xml.selkie"
fi
