# MCM migration acceptance and remaining owner decisions — 2026-12-15

Test-only revision 5a25c3089815a3aa30e4c7b0af648abb6f171ca0. No gameplay changes, no runtime candidate, no release. Previous interruption left the commit intact; CI status and logs verified on resumption.

## Verified host evidence
Full [CI 49578730120](https://github.com/1Hels/ExpSystemRanks/actions/runs/49578730120), job 152663912470 SUCCESS. Actual production MCM cleaner preservation policy tested through all 24 historical names with three cases per name: 21 matching equivalent removals, 42 missing/mismatched refusals, 9 aggregate refusals. Original array and foreign mod entries retained; scratch cleanup and retained-row identity checked in host fixtures. Existing full 47-setting scan/execute/report, 47 missing, 47 duplicates, 47 invalid, six nonascending, min/max, unchanged/restored values all PASS. Independent 553/0/0, 99 legacy top-level invocations (new cases nested in existing invocation), 80 Lua, all prior gates and clean byte identity PASS. Additional screen 49578730063 both jobs SUCCESS, Cppcheck 8 units 0 findings, ClamAV 4 files 0 detections. Vortex 49578730197 SKIPPED. Core and other three binary hashes unchanged from 06c5952. These are host observations, not in-game migration or expert security certification.

Historical UE4SS 2.4 main.lua lines 1413–1437 list exactly the same 24 old names; lines 1260–1380 show retroactive XP coefficient and sequential threshold command handling. Current 47 defaults agree with pinned MCM_Settings.csv (audit_mcm_asset.py). Historical assets do not prove actual cooked command execution in current version.

## Migration decision matrix (ESR-032)
Existing behavior retained:
- 21 one-to-one names: cleanup only if matching current value already exists; preserve old row on mismatch/absence. This does not migrate a custom value automatically.
- Three aggregate settings XP_KillMutant, XP_KillStalker, XP_UnknownKill: retain, because a single aggregate coefficient does not establish a unique mapping to the detailed new reward categories. No invented scaling or balancing.
- Retain all other mods' rows. No deletion of unmatched custom values; no forced save.
Proposed default: preserve current behavior, notify owner/user of unmatched settings, no automatic overwrite. For actual migration, require explicit mapping and before/after user values, then revalidate whole settings transaction and XP. Owner may choose to keep defaults/current values and retain obsolete entries, or provide an explicit mapping. No silent policy change.

## MCM unavailable (ESR-033)
Existing behavior in settings_status.h and rank admission: defaults_unverified before first verified MCM, last_verified_mcm after lost/expired verification; expiry 12000 ms. XP uses available committed values; rank eligibility uses committed generation, not mandatory verified MCM.
Decision needed:
A. Keep historical fallback including rank synchronization with committed default/last verified values. Preserves no-MCM behavior; risk of rank adjustment using defaults if a delayed MCM later supplies custom rates.
B. Preserve XP and display with provenance but defer actual rank synchronization while settings unverified. Reduces risk of rank changes with unconfirmed settings; permanent no-MCM users would need an explicitly approved behavior. This is a gameplay policy change and needs owner approval and real regression evidence.
Recommendation: preserve current fallback until owner approves a different policy; do not infer missing MCM means permanently absent. No changes applied here.

## Remaining external requirements
1. ESR-004 original Steam 551 freeze: exact full log/build/adapter/mod list; previous historical failures already documented in platform-incident-evidence. Current host raw XP path works; no claim actual original UI/dispatcher compatibility.
2. ESR-042/015/016: trusted actual engine evidence for current player and campaign. No guessed fields or unverified calls.
3. ESR-037: independent expert verification and appropriate source/combined-work distribution authorization. Automated checks already performed do not settle these. Original third-party notices preserved; do not assign a license without rights.
4. Actual Windows/game and performance matrix T01–T12, exact Vortex verification after applicable pre-game gates; no release approval.

Stage 4/7 (3 completed, 43% stage fraction). No new CLOSED IDs. Last fully verified runtime/test SHA 5a25c3089815a3aa30e4c7b0af648abb6f171ca0. Available targeted migration coverage has passed. Next prioritize actual missing evidence and substantive owner decisions, not duplicating existing successful synthetic checks. Do not waive gates merely to create a playable package.

## Final A09 CI evidence — 2026-12-15
Owner selected strict deferred internal game-rank synchronization with fallback XP and ESR display preserved. Exact tested revision 93394478821a51b9aea73dab87ddcb7c8b856eef; CI 49600949197 both jobs SUCCESS, audit 152743793478 logs inspected: prior eligibility admitted unverified defaults (expected negative), new policy default/fresh/expired/lost/restored and actual rank admission/committed generation/UI snapshot PASS; 553/0/0, 99 legacy, 80 historical Lua, reproducible clean builds. Windows smoke 152743792762 SUCCESS. Additional screen 49600949063 both jobs SUCCESS; Cppcheck 8 units 0 findings with positive control, ClamAV 4 files 0 detections with positive control. New core SHA256 8d3e17806649396723223dac6fadbc4df95e77ff49f4b299588cb568c4c48346; other three binary hashes unchanged. No new game tests; exact no-MCM installation behavior, actual native rank synchronization and MCM recovery remain mandatory live tests. The eight computed ESR tiers and XP use existing fallback rates. The four internal ranks do not automatically synchronize without verified MCM under the approved strict mode. Rank observation may remain stale/unknown until verification; no explicit default-only rank sync mode added. This policy gates new jobs, not cancellation of already admitted work. No changes to balance, thresholds, legacy mapping, or native interaction mechanisms. No package or public release. A09 HOST-PASS for owner policy and offline implementation; ESR-032/033 not CLOSED. Weighted total 67→68/100, pretest 65→66/75 =88%, stage 4/7. Remaining A07/A08, D01–D04, Q05/D05 and actual game/performance/release gates unchanged.
