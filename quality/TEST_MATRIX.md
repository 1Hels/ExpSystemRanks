# ESR — история проверок и матрица регрессии

## Исторические результаты (не переносить PASS на новый SHA)

| ID | Версия / источник | Фактический результат | Ограничение / отрицательные события |
|---|---|---|---|
| HIST-01 | 2.5 RC2 / RELEASE-2.5.md, runtime 6924f5b1ffed | 4 комбинации GOG/Steam ASI/UE4SS startup/reload PASS; XP 24835 GOG, 534 Steam; Steam ASI pawn→commit 3.64s | Fresh kills/active death не проверены во всей матрице; UE4SS ABI preflight unverified |
| HIST-02 | 2.5 GOG log ExpSystemRanks.log | XP 25185→25193; MCM_SETTINGS_READY; повторные commit после reload; rollback 25239→25199 | RANK_PROBE_REJECT candidates or XP not ready, MCM pending; промежуточные ошибки не считать окончательным отказом |
| HIST-03 | 2.5 Steam log ExpSystemRanks(2).log | XP 1449; ANALYTICS pair count 2; reference reader может работать | многократный RANK_PROBE_REJECT tick slot missing or ambiguous, UI не подтверждён |
| HIST-04 | 2.5 release, Steam, ExpSystemRanks(6).log / (7).log | 18022 / 1393 XP, TICK_CHAIN_EXTERNAL, UI_NATIVE_OK, MCM_SETTINGS_READY | Только эти сохранения, не доказательство всех установок |
| HIST-05 | 2.5.1 Alpha2, GOG, ExpSystemRanks(4).log | 1393→1397, reload 1361→1359, UI_NATIVE_OK, MCM ready | Журнал 5644+ строк: нагрузка/диагностика, не полный тест |
| HIST-06 | 2.5.1 Alpha2, Steam ExpSystemRanks(5)/(8).log | 18022 / 1393 XP, UI_NATIVE_OK, MCM ready | Отдельные конфигурации, не все 47 настроек |
| HIST-07 | 2.5.1 Alpha3/4, Steam (9)/(10).log | 1393 XP, MCM ready, known external Tick | Долгая инициализация на части тестов; Alpha4 допускает ранний UI |
| HIST-08 | 2.5.1 Alpha5 Steam 20261211-003436 | 1393 XP; early load context, MCM ready, UI row data ready | no unique manager/missing source/waiting context до восстановления |
| HIST-09 | 2.5.1 Alpha6 Steam 20261211-004600 | XP 1393→1391 при reload; MCM ready; layout-on-mount=1 дважды; 31/46ms согласно RELEASE-2.6 | нет отдельной UE4SS матрицы Alpha6 |
| HIST-10 | 2.5.1 Alpha6 GOG 20261211-010059, 010451 | XP 26693→26691; 8 MCM changes; 3 kills +80, death 233→234, rollback; layout-on-mount=1; rank 3→2 (010451) | логи накопительные, не считать несколькими независимыми запусками; конфигурация владельца |
| HIST-11 | 2.6 GOG 20261211-012407, 013231, 165954 | XP 26693 / 26691; MCM ready; repeated layout-on-mount=1 | invalid snapshot и missing source в ходе загрузок; полный Steam/UE4SS 2.6 matrix отсутствует |
| HIST-12 | 2.6.1 Alpha1 SHA 82348623634b, CI 49122365989 | tests, PE x64, packaging PASS | нет real game acceptance |
| HIST-13 | 2.6.1 Alpha2 SHA 0ae54017c2b0, CI 49390259683 | existing tests + dispatch publication/quarantine tests PASS | нет real game acceptance; current independent audit |
| HIST-14 | 2.6 Steam new game report | XP 551 затем frozen, 5 candidate pairs, tick signature reject (со слов пользователя) | REPORT, полного лога нет |
| HIST-15 | 2.4 UE4SS works, 2.5 ASI / 2.6 ASI & UE4SS fail (сравнительный bug report) | контрольный сценарий для воспроизведения regression | REPORT, четыре оригинальных лога не предоставлены в текущем доступном наборе |

## Обязательная матрица следующего кандидата
Каждая строка — самостоятельный тест, по умолчанию BLOCKED/NOT RUN для Alpha2. Вести фактические результаты в отдельном журнале, не менять историю. Все четыре комбинации GOG ASI, GOG UE4SS, Steam ASI, Steam UE4SS; сначала GOG. На чистом наборе, затем с типичным набором модов и PDA Ready, затем проблемная конфигурация.
- T01 startup, missing dependency, duplicate loader, exact profile/unknown executable; no false success.
- T02 save load old campaign, no PDA open, delayed pawn and managers; four stable frames; no phantom 0 XP.
- T03 brand-new game, zero kills, first 1/2/6/10 kills, repeated matching totals; compare to source counts.
- T04 all 18 mutants, six NPC bands, named/unclassified/zombie/phantom, headshot, stealth, knife, grenade, main/side, artifact, anomaly, location/hub/region, blueprint, repair, coupons, time; exact delta and rollback. Current special mutants fixed 4/50/100/100.
- T05 all 47 MCM IDs, min/max/invalid/duplicates/missing, batch thresholds, custom prior values, restart, change while PDA open, MCM missing, late subsystem.
- T06 8 GAMMA levels and 4 real ranks up/down, threshold changes, rank query/command rejection.
- T07 death penalty off/on, death, older save, multiple campaigns, same pawn transient zero, selected campaign identity, invalid CRC.
- T08 PDA before XP, ready after XP, open/close, change money/blueprints, localization, resize/height, reload, destruction, duplicate/partial mount, icon updates, other PDA mods.
- T09 worker fault injection: torn map, invalid pointer, duplicate set, missing source, wrong SID, delayed manager, stale item, file write failure, timeout, Tick restore failure, running callback; no incorrect XP.
- T10 focus/minimize, main menu and back, 100 save reloads/deaths, prolonged 2h+ scenario, 10k text updates; CPU time, frame times p95/p99, private bytes slope, live object counts, log size, no deadlock/crash. Compare equal settings with 2.4/2.6, thresholds after baseline measurement.
- T11 user reports: reproduce Steam XP 551, Tick signature rejection, both editions MCM pending, 2.4→2.5 regression, prior missing widgets; exact source and outcome.
- T12 distribution: exact SHA, CI run, archive root Stalker2, x64, required loader/core/DCR/MCM/icons, source separately, hash, stable ExpSystemRanks.log; independent security/license gate.

## Current acceptance
Runtime Alpha2 not accepted. No game execution in the host audit environment. CI verifies compile and host tests, not Windows integration. All negative findings and attempted fixes must remain visible.

## Earlier 2.2–2.4 source evidence recovered
- ASI 2.2.1 TEST_RESULTS.txt: 18022 reference XP, 50 zero samples, 47 MCM IDs, 4097 text slots, cleaner mock rollback, actual small synthetic save decoder; three xml compressed vectors (5,345,280 bytes each); Windows runtime not tested.
- ASI 2.2.3 COMPATIBILITY_TEST/TEST_RESULTS: exact Steam/GOG PE identities and quest xrefs, direct or two previously observed Steam jump destinations, unknown refused. Compile/offline PASS, runtime not tested.
- UE4SS 2.0.2 changelog: early unique statistics page, 250 ms callback, +90 once; eight offline suites, actual hidden page/runtime unverified.
- UE4SS 2.2 TEST_RESULTS: production icon mock eight tiers, XP, no redundant imports, rank decrease/increase, failed import recovery, setter retry, bounded retries, recreated PDA and missing/ambiguous Icon safety; not actual marshaling/rendering.
- UE4SS DeathReader TEST_RESULTS/INTEGRATION_TESTS: 12 upstream compressed streams (dickens 10,192,446 / xml 5,345,280 bytes), cross-codec same output, no independent plaintext reference, malformed fuzz safety not established, actual Windows integration not tested; synthetic 7 cases PASS.
- Source differential: old ASI 2.4 at f9e913747cbe vs Alpha2 0ae54017: mcm_policy.inc, rank_policy.inc, locale_table.inc, named_catalog.inc, death_policy.inc, xp_gate.inc, text_storage.inc, EmbeddedOozC.cpp identical; mutant_reward, npc_reward, weight and species arrays, default thresholds identical. Actual combined arithmetic unchanged. This is not a full UE4SS differential runtime test. It demonstrates many weaknesses predate shared core; do not falsely attribute all to 2.5.

## Audit run records
- AUDIT-01 96c50854e7eb, CI 49397837595: 24 PASS / 7 FAIL / 0 harness errors; legacy suite pass; rejection.
- AUDIT-02 8977fb2b3b17, CI 49398359704: same runtime, strengthened export and memory tests, 24 PASS / 7 FAIL / 0 errors; rejection. Full per-case results committed. 
- Both original game EXEs match exact 2.1 profiles and original static Tick/FName/ProcessEvent heads; live detours not established. Local release 2.6 ASI archive CRC, SHA256 and PE checked independently. Alpha2 archive only CI-verified in accessible evidence; no Windows acceptance.

- AUDIT-03 e7372cc368f3 CI 49400727939: 38 PASS / 2 FAIL / 0 harness errors, old suite PASS; compile blocked by missing lld-link. Evidence in quality/results/49400727939.json. No runtime release.

- AUDIT-04 f4b3075ebd56 CI 49400997849: 38 PASS / 2 FAIL / 0 harness errors, existing suite PASS, Windows native cross-compile PASS, no runtime artifact. Archived live AMP fixture now recovered for ESR-025; new validation pending CI.

- AUDIT-05 2814d61e82bd CI 49401606178: 45 PASS / 1 FAIL / 0 errors; old suite PASS; x64 compile PASS. Historical fixture matches all 18 entries, all pair swaps rejected, unreadable species and stale numeric IDs rejected, relocated IDs accepted. FText resource growth remains failed. See quality/results/49401606178.json. No real game run, no release.

- FText static audit: exact original GOG/Steam EXEs, registration/constructor/vtable/init/destroy/convert recovered; proposed bounded owned temporary. Historical stable unique-slot invariant intentionally replaced with 8192 successful updates plus quarantine preservation; retain former evidence. Native/Blueprint integration and real memory measurement remain BLOCKED.

- AUDIT-06 245212ea0722 CI 49404111734: 55 PASS / 0 FAIL, old suite and x64 compile PASS. FText mock lifecycle verified, real UE memory/ownership BLOCKED. Packaging workflow 49404111572 also ran because host gate turned green; resulting artifacts NOT accepted; no link distributed. Audit-only branch packaging skipped explicitly from fab98455493c. ESR-043 new callback generation fault added, next replay pending.

- AUDIT-07 064b66c95e3b CI 49404810305: 63 PASS / 0 FAIL / 0 errors (one baseline negative reproduced as expected). Existing suite PASS; native Windows x64 cross-compile PASS; package workflow 49404810374 skipped. ESR-043 fail-before/pass-after captured. No live game acceptance. See quality/results/49404810305.json.

- ESR-028 local negative control on parent 3be667d4bc0e: extracted ESR_Start + mocked worker return, clang ASan/UBSan. FAIL (false accepted start after worker exit; 1 thread). Candidate host replay added to existing suite; CI and Windows runtime not yet verified.

- ESR-028 candidate `2e31ed49bad4`: local replay of extracted production startup admission, status publication and exit wrapper (manual transfer from exact source; clang ASan/UBSan, mocked WinAPI and worker body) PASS: pending vs ready, duplicate admission, deferred and immediate worker return, path, pin and thread failures, common log path. This is not a full checkout test or real Windows worker run. Audit CI 49407204456 requested; game acceptance BLOCKED; Vortex workflow 49407204097 skipped. Initial candidate d2dbab09b293 had an unused baseline fixture variable identified by source review and corrected in 2e31ed49bad4; not a runtime failure.

- ESR-028 `2e31ed49bad4` CI 49407204456 / job 152072483941: inspected job log; baseline negative reproduced, deferred/immediate worker failure, single admission, readiness, path/pin/thread failures PASS; existing suite, independent audit, native Windows x64 cross-build PASS. Game acceptance BLOCKED; Vortex workflow skipped. No new runtime distribution.
- ESR-038 candidate: actual dispatch function baseline/candidate replay added to legacy suite. Static source confirms reset on admission; expected baseline repeated 2s and candidate 2/4/8/16/16s. CI pending, no host execution claimed for this candidate yet. ESR-010 not fixed.

- ESR-038 `6c2bddb4baa7` CI 49408398948/job 152076686868: fail-before/pass-after as recorded in DEFECT_REGISTER; existing suite, independent audit, native Windows x64 PASS. Package workflow skipped. Game tests BLOCKED.
- ESR-041 candidate: loader tests added; no local/CI PASS asserted before execution. Existing core and XP formulas unchanged.

- ESR-041 `283df5b31ee8` CI 49409319579/job 152080076648: inspected actual log, baseline missing-core diagnostic gap reproduced, both adapter tests PASS, independent audit 63 PASS/0 FAIL/0 ERROR, legacy suite and Windows x64 PASS. Vortex workflow skipped; game integration BLOCKED.
- ESR-044 candidate: startup baseline/candidate replay added to legacy suite. CI pending, no host execution claimed yet. Export I/O failures remain explicitly blocked where pending cannot be written.

- ESR-044 `512d4e5ad2b1` CI 49409669180/job 152081191826: exact old/new initialization replay PASS (historical defect reproduced), independent audit 63/0/0, legacy suite and native Windows x64 PASS. No game acceptance; Vortex skipped.
- ESR-045 candidate: test_dispatch_followups.py added; deadline and context checks do not forcibly abort running call; CI pending. ESR-010 remains OPEN.

- ESR-045 `8371a321bfa3` CI 49410021672/job 152082447839: FAIL existing suite because baseline mock GetTickCount64 unused under -Werror; actual follow-up replay did not execute. Independent audit 63/0/0 and x64 cross-build PASS, Vortex skipped. Correct the unused test mock only; retain negative history.

- ESR-038 sampling-aware queue lease candidate: expanded actual poll and claim tests, separate queued versus execution deadlines. No host/game PASS claimed before execution; game timings and ESR-010 remain open.

- ESR-042 context consensus candidate: old/new actual context selection and admission replay added; no result asserted before CI. Battle Test 1 withdrawn from recommendation; no packaging during ongoing audit.

- ESR-042 `ec1fba4d1561` CI 49476878650: baseline mismatch reproduced; new context tests, legacy suite, independent audit 64/0/0 and x64 cross-build PASS; actual game authority blocked. No package.
- ESR-032 candidate: old native transaction test/source preserved as separate negative replay; new tests must refuse unmatched legacy settings and preserve prior deep-copy/rollback positive cases with equal current counterparts. CI pending; no claim of game migration.

- ESR-032 `cf4e2bcfb6f5` CI 49477159386: baseline removal reproduced; preservation gate and original deep-copy/rollback controls PASS, independent audit 64/0/0 and x64 PASS. Game migration blocked. Vortex skipped.
- ESR-046 candidate: explicit state-file writer and old actual export negative replay; new independent audit controls for callback diagnostic isolation and actual write failure retry. CI pending; no parallel sampling introduced yet.

- ESR-046 `1437b262f4ac`: CI 49477566824, negative old export replay and EXP-01/02/03 PASS; independent audit 67/0/0 and x64 PASS. ESR-010 ownership inventory `f3bc448a0b3a`, CI 49477758984: 79 worker functions, 132 game functions, 23 shared globals, no indirect worker calls in AST closure; conservative analysis only. ESR-047 candidate UI snapshot and locale handoff: CI pending; no parallel sampling introduced.

- ESR-047 `e9d551e8eef3` CI 49478264250: actual negative old UI and positive snapshot/locale replay PASS, independent audit 67/0/0, x64 PASS; ownership inventory 18 shared globals, no direct mutable intersection among previous five. ESR-048 bounded callback log queue candidate: CI pending.

- ESR-048 first CI 49478605672: FAIL existing regression suite (baseline test mock had candidate-only unused symbols under -Werror); independent 67/0/0 and ownership inventory ran. Fix baseline fixture conditional, preserve historical function and assertions; rerun required.

- ESR-048 CI 49478764000 PASS (first fail documented above); actual host two-thread queue, independent 67/0/0, x64. ESR-010 raw-only overrun candidate: CI pending; no claim of game recovery. No package.

- ESR-010 initial CI 49479099306/job 152317882839 FAIL: startup fixture's extraction boundary accidentally included new overrun function; independent audit 67/0/0, AST ownership gate PASS, x64 cross-build PASS. Narrow fixture back to lifecycle functions; retain original baseline. Re-review also found completion may occur after deadline between worker polls: add actual callback completion timestamp and stale-result replay, rerun.

- ESR-010 `f37e19942956` CI 49479316067 PASS: old starvation reproduced, actual overrun/late completion and AST ownership gate PASS, independent 67/0/0, x64 PASS. ESR-021 external readers candidate: CI pending; no live performance or atomic frame claim.

- ESR-021 external `e7ca90ffdc90` CI 49479561063 PASS; old/new payload replay, 67/0/0, ownership and x64 PASS. Frame-wide changed-candidate recheck: CI pending; no runtime package, performance unverified.

- ESR-021 frame `307cbe912147` CI 49479798048 PASS actual frame and independent 71/0/0, AST gate and x64. ESR-029 native entry candidate: original head/masked tail and fail-closed wrapper, CI pending; compatibility with unverified detours requires exact evidence. No package.

- ESR-029 `80ad5df25c68` CI 49480427905 PASS; independent 72/0/0, AST, x64. ESR-031 tracked row cleanup and ambiguity candidate: CI pending; no package.

- ESR-031 `ccb5e70647fc` CI 49480842890 PASS, 72/0/0, AST, x64. ESR-030 source discovery slice candidate: CI pending; no claim complete reflection optimization or game latency. No package.

- ESR-030 `5c7fa5aabc80` CI 49481175836 PASS, 72/0/0, AST, x64. ESR-033 settings provenance / stale owner candidate: CI pending; no rate or rank policy change. No package.

- ESR-033 `dbf72c563874` CI 49481444747 PASS, 72/0/0, AST, x64; provenance/stale owner tested. ESR-036 pinned compressed corpus and stale sample correction candidate: CI pending; no package.

- ESR-036 `71b9b14f5cd3` CI 49481813412 PASS: 154 truncations, 4096 raw mutations, 3 compressed vectors, 96 malformed streams; 72/0/0, AST and x64. No fuzz-safety or game claim. ESR-029 reflected stack parameter candidate pending CI.

- ESR-029 parameter guard `93d2e59378d8` CI 49482605392 PASS, 72/0/0, corpus/AST/x64. ESR-030 automatic metadata slices candidate pending; no claim of F7/performance closure.

- ESR-030 metadata first CI 49483013381 FAIL baseline fixture (synthetic Pawn overlapped ClassPrivate). Fix mock offset, not old function or assertions. Independent audit/corpus/ownership/x64 passed; full gate still red pending rerun.

- ESR-034 provenance candidate: actual adapter admission, loader edition handoff, export metadata tests added; preserve format 1. No package; CI pending.

- ESR-030 staged `7b8bc48fe354` CI 49483251544 PASS after fixture correction; ESR-034 `ff7d23801a38` CI 49483381929 PASS, independent 75/0/0, corpus/AST/x64. ESR-031/042 active view and unique page fallback candidate pending CI.

- Active page selection: new actual metadata_commit duplicate-page and unique-page controls; CI pending. No package.

- ESR-031 OpenViews `0a16a567cc7f` CI 49483862012 and ambiguous/unique metadata page control `7087b85b86cd` CI 49484006233 PASS; independent 75/0/0, corpus/AST/x64. No package.
- ESR-039 new actual sparse-map→stats→progression→export fixture `54fb0bcde69b` CI 49484456511 FAIL: Python syntax error in newly added extraction list (extra closing parenthesis); no result on new independent tests, existing suite/corpus/ownership/x64 passed. Correct syntax only, rerun mandatory. No production change.

- ESR-039 `c5051a33728beac0b3d1664a16e9a6ecfd9c08de` CI 49484758221 SUCCESS: 151 independent PASS /0 FAIL /0 ERROR incl. 76 new actual analytics path checks, legacy/corpus/ownership/x64 pass. Vortex 49484758232 skipped. First harness failure retained. Runtime unchanged from 0a16a567cc7f. Full pre-game acceptance remains incomplete; checkpoint quality/results/2026-12-15-continuous-audit.md.

- ESR-031 mount replay candidate: actual prior/current ui_execute fault injection and recovery added; CI pending. No package.

- ESR-014/031 layout lifecycle: old/current actual layout_apply and ui_commit_page test, replaced box/page and partial setter failure. CI pending. No package.

- ESR-031 mount `96d41bf7d974` CI 49486019690 PASS: 19 injected stages and old/new failure replay, 151/0/0, corpus/AST/x64. Candidate page/anchor replay pending; no package.

- ESR-014/031 `c7e5e25101b0` CI 49486235947 and `29f506cab757` CI 49486463761 PASS (actual baseline/current layout, page admission and anchor controls, 151/0/0, corpus/AST/x64). ESR-042/033/045 stale completion candidate: CI pending. No package.

- ESR-042/033/045 `33e2fa34ac1a8a6aa6443f2e63d8bbcc3b368f31` CI 49486788787 PASS: actual old/new dispatcher completion, MCM report and UI marker; 151/0/0, corpus/AST/x64, Vortex 49486788881 skipped. Four successive lifecycle runs passed. Five baseline policy blobs remain identical. Pre-game acceptance still incomplete; see quality/results/2026-12-15-pda-dispatch-audit.md.

- ESR-030 F7 staged diagnostic request candidate: actual scheduling replay, no legacy live-mutating full walk. Detailed diagnostic dump no longer invoked; actual timing unmeasured. CI pending. No package.

- ESR-030 F7 first CI 49488292764 FAIL: 15 unused diagnostic helpers under -Werror; new scheduling, 151/0/0 and corpus/AST passed. Explicit per-helper unused annotation; retest mandatory. No package.

- ESR-039 historical differential candidate: exact ASI 2.4/2.6 shared/current production progression/reward, common six identical policies, fixed valid-input corpus. Historical game/UE4SS Lua equivalence not inferred. CI pending.

- ESR-030 F7 `7305f0178c7d` CI 49488592102 PASS incl x64 after unused-helper correction; old/new scheduling and 151/0/0, corpus/AST. ESR-031 traversal completeness candidate: CI pending. No package.

- ESR-039 historical differential first CI 49488840647 FAIL: 218/0/2, current 67 new cases pass; two historical fixtures failed compilation due to extraction of prefix declaration and neighboring definitions. Correct exact extraction; no runtime edit. Retest mandatory.

- ESR-031 staged registry anchor fallback candidate: actual old/new growth/replacement/read/expiry and complete-only replay. CI pending. No package.

- ESR-039 historical actual progression 352/0/0 confirmed CI 49489311255; 201 new checks on ASI 2.4, shared 2.6 and current (67 each). Full CI red because ESR-031 anchor mock order bug, no candidate accepted. Traversal old/new test PASS. Fix mock symmetry and extraction boundary; add fixture trigger; retest.

- `9800f1f08fa9` CI 49489569400 full PASS, 352/0/0 and actual traversal/fallback replay. ESR-005/006/012/013 full 47-setting publication and 10k UI update fixture added, CI pending. No package.

- ESR-037/040 audit-only binary/asset provenance and same-toolchain clean rebuild candidate; CI pending. License approval and independent security verification separately BLOCKED. No package.

- `1d319fcb59b5` CI 49489945755 PASS: full 47-setting actual scan/execute/report and 10000 UI updates with mock setter, independent 352/0/0. ESR-039 cross-component MCM/analytics/PDA replay 30 proposed checks pending CI. No package.

- ESR-037/040 first binary inventory CI 49490085873 failed at contiguous UTF-16 filename assertion; 352/0/0 and x64 passed. Explicit diagnostic log marker + existing actual-path test retained. Asset/rebuild gate not run. Retest pending.

- CI 49490474412 (ee25e41): 382/0/0; binary/asset checks PASS, deterministic rebuild FAIL (four distinct hash pairs). Follow-up /Brepro, same environment two clean builds; require full equality.

- ESR-040 `d5b3622b9615c161f2e358063c5f6420e9d26a48`, CI 49490938982/job 152357166538 SUCCESS: 382/0/0, existing suite, sanitizer corpus, AST ownership, x64, binary/asset inventory and all four SHA256 pairs identical after /Brepro. Same toolchain only. LICENSE/SECURITY BLOCKED; Vortex 49490939030 skipped. Exact hashes and T01–T12 outstanding coverage in quality/results/2026-12-15-historical-distribution-audit.md. No game acceptance or package.

- ESR-042 PDA owner consensus candidate: old/current actual UI owner selection with the same production context consensus. CI pending; no claim of LocalPlayer authority or game acceptance.

- ESR-039 actual historical UE4SS 2.4 Lua arithmetic/rank replay candidate added, pinned source blob; mock frame and penalty provider only. CI pending; full historical UE4SS runtime differential still not proven.

- ESR-042 PDA owner CI 49502313679 PASS; ESR-039 historical Lua CI 49502619818 PASS (67/67 separate, 382/0/0 independent). ESR-014 reversible geometry candidate added (original active override, external change, restore retry/retirement), icon context follow-up; CI pending. Missing exact reflected state refuses height mutation, potential visual tradeoff. No package.

- ESR-014 reflected override boundary host test added; checked setter size and null-profile guard corrected during source review. CI pending.

- ESR-014 first CI 49503333924 FAIL: stale parameter-guard fixture missing UF_CLEAR_HEIGHT. Other gates PASS. Update synthetic fixture and add clear argument positive/negative controls; retest.

- ESR-033 rank/MCM ordering candidate: same-job MCM validation defers rank write; read-only query and subsequent normal admission tested. Actual old/new payload replay pending. Unverified-MCM fallback policy remains open.

- ESR-014 pending geometry claim no longer prevents card mount; retains restoration state. ESR-042 icon owner old/new replay added. CI pending.

- ESR-014 CI 49503663986 SUCCESS after stale fixture correction, reflected override + restoration lifecycle; ESR-033 CI 49503787293 SUCCESS old/new same-job rank/MCM admission. Both full gates 382/0/0, historical Lua 67, corpus/AST/x64/rebuild. Add exact prior detach negative replay and historical Lua console handler checks. CI pending.

- Audit checkpoint `2a703444b1fcf62e447476fe9d78ce3d6170dbbc`, CI 49504222725/job 152402104504 SUCCESS: 382/0/0, historical Lua 80/80 separately, actual prior geometry detach negative and restoration, rank/MCM ordering, icon owner and nonblocking mount, corpus/AST/x64/provenance/rebuild PASS. Vortex 49504222735 skipped. Exact hashes, negative attempts and open gates: quality/results/2026-12-15-geometry-context-lua-audit.md. No game acceptance or package.

- ESR-017/005 exact MCM FString identity candidate: actual old/new row classification and read stability test, malformed identities rejected, valid foreign/current/legacy retained. CI pending; no engine timing claim.

- ESR-017/005 CI 49505934583 SUCCESS; actual old/new identity stability tests. ESR-017 menu-visibility gate candidate: old/new reader controls, recheck per live copy. CI pending, actual transaction loop fault replay next.

- ESR-017 exact migration/rollback target revalidation candidate; actual deep-copy fixture now resolves synthetic AllSettings and tests identity change before rollback. Multi-target orchestration replay next. CI pending.

- ESR-017 multi-target old/new migration and rollback orchestration host replay added, including both negative baselines and positive/failure controls. CI pending.

- ESR-017 CI 49506370454 and 49506725161 SUCCESS (visibility reader and exact rollback target, full gates). ESR-005/017 checked metadata/live-layout revalidation candidate: actual old/new resolver, valid zero offset and read faults; existing full setting publication fixture checks lost metadata and recovery. CI pending.

- ESR-017 CI 49506894177 PASS actual old/new three-array orchestration; added final whole-transaction confirmation, late changes and exact save-array resolver replay. CI pending.

- Audit checkpoint `ea711e55827726c70dff9e1adc030fa38b8afbeb`, CI 49507632055/job 152413793892 SUCCESS: 382/0/0, historical Lua 80/80, actual MCM identity/visibility/metadata/save-storage/three-array apply and rollback old/new replays, full 47-setting failure recovery, corpus/AST/x64/provenance/rebuild PASS. Vortex skipped. Exact hashes, intermediate successful CI and remaining gates in quality/results/2026-12-15-mcm-transaction-integrity.md. No game acceptance or package.

## ESR-030 final staged registry header admission candidate
At immediate parent 88a738c5683d the actual metadata_scan_step validates the full object-array header at entry but checks only pointer/count before publishing. Candidate rechecks final extent, max/chunk bounds and capacity before publication. Added actual immediate-parent/candidate replay with final-only malformed max, zero/excess chunk counts, excess max and count beyond chunk capacity, and recovery on valid observations. Existing bounded growth and ambiguity tests retained. No authority claim, no new native calls, no package. CI pending; negative replay and correction not yet host-verified.

- ESR-030 `c8fa9df9d89e61bc1c649dbff8410f164828cff8` CI 49509206747/job 152419226498 SUCCESS: immediate-parent actual malformed final header admission/invalid-growth deferral and candidate rejection/recovery replay PASS; existing suite, independent 382/0/0, historical Lua, corpus/AST/x64/provenance/rebuild PASS. Native core SHA256 2aa2ac6add9bd31326633e3fe3af8772cd1c1365aeb53909bf9491059b0dcad0 (two clean builds identical). Vortex 49509206913 skipped. No game acceptance.

## ESR-031 checked reflected UI pointer candidate
At c8fa9df9d89e actual ui_ptr conflates unreadable offset with zero, wraps offset+8 on unsigned overflow, reads pointer once and only checks bare object addresses. Candidate uses captured owner and child bindings, checked metadata, subtraction bounds, repeated property identity/metadata and pointer observation, and final binding validation. Actual previous/current UI pointer tests include failed offset, wrap, invalid size/dim, changed pointer/property/owner/child and valid recovery. No new native entry or property offsets, no XP change; added validation has unmeasured runtime cost. Early PDA owner/WidgetTree authority policy unchanged. CI pending. No package.

## ESR-007/037 historical MCM authoring and cooked asset provenance
Recovered exact archived 2.0/2.1 graph (blob d89272cd15a9) and settings CSV (6490be710151). Source inspection found 47 ExecuteConsoleCommand nodes and 47 distinct prefixes (39 XP, seven thresholds, death penalty), with no missing/extra relative to CSV. Pinned checks compare all 47 native IDs/defaults and six cooked resource hashes across both archived releases and current ASI/UE4SS trees. Current native loader does not reintroduce the old Lua console handlers. This is static provenance, not proof of exact Blueprint cook or execution, and ESR-007 game behavior remains blocked. No runtime edits; CI pending.

- ESR-031 `376513718d30b658a18f0a759012e40ec85be569`, CI 49509645414/job 152420730727 SUCCESS: actual old UI pointer failure cases reproduced; checked metadata/extent and stable binding failure/recovery PASS, independent 382/0/0, corpus/AST/x64/provenance/rebuild PASS. Native core SHA256 f472358f3fe5a4aca59606ea5ed5182f4cc2ceed3e9c2c80477dbccaccc9666a (two clean builds identical). Vortex 49509645413 skipped. No game acceptance.

## ESR-031 independent re-review: distinguish confirmed early null from failed view owner observation
Previous candidate ui_ptr deliberately returns zero for every rejected read. The live page-owner gate still treated zero as the early WidgetTree-not-assigned exception. Source re-review found that failure could therefore admit a page despite torn/unreadable owner property. Candidate exposes checked observation separately from pointer convenience wrapper and requires success before accepting stable early null or matching tree. Exact immediate-parent/candidate actual owner/reader replay includes valid early null, wrong tree, conflicting active view, failed offsets/width/pointer, changed pointer, invalid target and missing property. Early confirmed-null path preserved; unknown-property fallback rejected; real-game early UI and extra reads remain unmeasured. CI pending. No new native entry or runtime package.

- ESR-007/037 `433ca3b55a94b7b690e4e7faabef5e8b079a0fa5`, CI 49509975991/job 152421896516 SUCCESS: pinned historical graph/CSV/default/command/cooked resource check and all pre-existing host gates passed. No Blueprint execution claim.

## ESR-021/029/031 generic UObject validation candidate
Actual reflection object_valid at 58e39a04b315 uses d(index) zero fallback, does not bound chunk index by header or check serial and stable repeated registry/object observations. Candidate checks all reads, complete header capacity, current chunk/item/serial/class/index twice, accepts valid index and serial zero, deliberately permits CDO/class observations without asserting live-instance flags. Actual old/new host boundary fixture: failed index, impossible chunk extent, changed serial/chunk/class/slot/final header, failed serial and recovery. No new layout offsets, no ABI proof; this adds reads on generic reflection/native admission paths and live cost remains unmeasured. CI pending. No package.

- ESR-031 `58e39a04b3155a9b6e211a480430008b2198d22f`, CI 49510197795/job 152422648021 SUCCESS: actual old failed WidgetTree read admission and candidate stable early null / rejected uncertainty replay PASS. Independent 382/0/0, historical MCM 47 commands/defaults and 24 asset identities, corpus/AST/x64/provenance/rebuild PASS. Native core SHA256 29b42db0441b1df5406669b5be4f72f92e8673c07e5a4863725d9dd7eadc99e9; Vortex 49510197776 skipped. No game acceptance.

## ESR-029 console default-object admission follow-up
The console rank command validated raw CDO class and pointer once but did not check current registry membership or repeat owner/CDO/class identity after parameter validation. Candidate uses the existing checked generic object validator and repeats exact owner/CDO/class before admission, without new native calls, flags, or offsets. Actual immediate-parent/current command admission replay with invalid/stale CDO and changed owner/CDO/class, valid recovery. Actual Unreal dispatch remains game-blocked; no rank policy change. CI pending. No package.

- ESR-021/029/031 `8066da4e074e9ec305f319382a9a3818096d66f7`, CI 49510480411/job 152423621972 SUCCESS: exact baseline negative generic-object validator and corrected production validator replays PASS; independent 382/0/0; historical Lua/MCM, sanitizer corpus, ownership, x64, provenance and reproducible clean rebuild PASS. Core SHA256 e5e4f223e71b79feb53d28292fd814036214f55913de35b5492b96b7b1746ca4. Vortex 49510480425 skipped.
- ESR-029 `2ddf9805523b02b650a0337e62f4cacd89aa324b`, CI 49510625189/job 152424119000: existing regression suite, independent actual-code acceptance, historical Lua and historical MCM steps reported SUCCESS; remaining stages in progress at checkpoint. Complete job log unavailable (404 before completion); no full CI success or binary hash claimed. Vortex 49510625266 skipped.

- ESR-029 exact candidate 2ddf9805523b02b650a0337e62f4cacd89aa324b, CI 49510625189/job 152424119000 completed SUCCESS. Full log confirms baseline CDO rejection gap and corrected production replay PASS, 382/0/0, historical Lua/MCM, sanitizer corpus, ownership, x64, provenance and same-toolchain reproducibility PASS. Native core SHA256 66dad615715bf08dbf907bd306764d841938779241f61a37a6e6615bd4b09651. Vortex skipped. Supersedes pending checkpoint; no game acceptance.

## ESR-030/038 recovery cause-transition pacing candidate
The actual recovery_due scheduler resets the next attempt on every cause/context transition, including transient clear/reappearance, defeating the intended backoff. Preserve original immediate admission and one expedited wake within each 3-second window; subsequent transitions do not reset an outstanding retry. A clear does not discard the expedited-wake cooldown. Existing stable-state and context-wake regression tests unchanged. Added pinned immediate-parent/current production function replay over 36,000 synthetic 100ms polls per scenario: alternating cause, clear/reappear and alternating context; also test deferred retry and fresh failure after quiet. This is a deliberate scheduling guard (3s chosen to match existing active-context base retry), not measured FPS or game latency. Manual F7 and independent one-shot hints are not covered by this scheduler-only fixture. CI pending. No package.

## ESR-026/038 continuous-pending sampling cadence candidate
Actual load_interval renews its fast burst on every readable/unreadable context transition. The worker's explicit context wake (load.next=0) can additionally bypass load_due's sampling interval. Candidate latches one fast burst per continuous pending episode, resets after committed/nonpending observation, and retains last admitted sample time so explicit wake cannot grant repeated attempts within current interval (500/300/2000ms). Added exact previous/current helper replay of 36,000 synthetic 100ms polls including the worker's wake assignment, grace expiry, fresh pending after commit, normal and MCM pacing. No engine invocation or actual timing claim. Deliberate trade-off: a distinct genuine reload during already-unresolved pending does not renew the fast burst; normal 2s recovery remains, pending-to-ready latency requires game measurement. Existing load/overrun tests retained. CI pending. No package.

- ESR-030/038 `6593bdee228f7d48260e3a6f7e734a97300b80d4` CI 49512218639/job 152429625444 SUCCESS: actual baseline/candidate recovery replay: alternating cause 36000→1201, clear/reappear 18000→1201, alternating context 36000→1201 admissions per 36000 synthetic polls. Existing scheduler controls, 382/0/0, historical Lua/MCM, sanitizer corpus, ownership, x64, provenance and reproducible clean builds PASS. Core SHA256 ce50151b5181947dad6df7f88bdf55465d2d885afe9495bc3e25260a8716501d. Vortex 49512218643 skipped. Not game performance evidence.

## ESR-030 manager scan post-slice/final header follow-up
Independent review found the same incomplete extent validation in the separate source-manager scan, at both post-slice and final commit. Share its existing exact header layout checks across initial and repeated observations; preserve previous valid bindings on rejection and ordinary growth behavior. Pinned immediate-parent actual function replay for malformed maximum/chunk extents at both phases, impossible growth and normal recovery. No new native entry or offsets, no balance change, CI pending. No package.

- ESR-026/038 `5ac4e3561648088b1fee6ead0a035b93ccc7a45d` CI 49512505037/job 152430610028 SUCCESS: actual old/current load scheduling replay 18000→1817 admissions, 17925→0 late fast polls during one synthetic hour of continuous pending/context flapping; original cadence and overrun tests PASS. Independent 382/0/0, historical Lua/MCM, sanitizer corpus, ownership, x64, provenance and same-toolchain reproducibility PASS. Core SHA256 942eecc765c61ebdbbbee2c4e90bab62790c57b04581a7ccba17ffd8bb1cea5f. Vortex 49512505066 skipped. Real loading latency unmeasured.

- ESR-030 `e67b0f59439338f17f94f1b2d0327100604cf8a2` CI 49512751108/job 152431472093 SUCCESS: exact prior/current manager scan post-slice/final header replay, retained binding and valid recovery, full host CI PASS; Vortex skipped. No game acceptance.

## ESR-030/038 combined automatic discovery admission candidate
The worker ORs independent metadata/rank recovery decisions; a one-shot readiness hint can wake rank recovery independently of the metadata scheduler. Individual backoff tests do not prove a shared admission floor. Added a 3s post-completion floor on automatic new metadata passes (not ongoing slices or explicit F7); the rank due decision waits for the same floor. Exact prior/current worker admission block replay uses actual recovery scheduler and synthetic alternating external rank-due input, complete/reject, continuation, F7 and name-unavailable cases. This deliberately does not measure frequency of rank hints in game or engine latency. First discovery and explicit F7 retained; possible additional wait <=3s for automatic new pass after completion. CI pending. No package.

## Additional compiler static diagnostics gate (offline review)
Added path-sensitive Clang static analyzer for the actual own C translation units (probe, death reader, ASI and UE4SS loader) with the Windows x64 target and matching freestanding build flags. All diagnostics retained in a commit-keyed JSON artifact; any diagnostic or analyzer failure is non-green and requires review. This complements actual-function tests; excludes third-party OOZ C++ and cannot establish Windows/Unreal ABI or independent security/license approval. No production code change; CI pending. No package.

- ESR-030/038 combined admission `5e6cdc6fad084d3428caba832d1bd728960e5642`, CI 49514153145/job 152436293195 SUCCESS: actual previous/current admission block with synthetic independent rank-due input produced 18001→1200 automatic starts per 36000 polls. Continuation/F7/reject/name-loss controls, independent 382/0/0, historical Lua/MCM, sanitizer corpus, ownership, x64, provenance and reproducible rebuild PASS. Core SHA256 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5. Vortex skipped. No game timing claim.

## Acceptance harness case-inventory guard
Previous audit_runtime exit condition counted only emitted FAIL/ERROR; a missing case or empty successful output could silently reduce coverage. Pin the exact 382 case-ID multiplicities (188 distinct IDs) from successful CI 49514153145, with its commit/job reference. Each run must emit cases; full inventory must match, even if a duplicated case masks a missing case in the total. New negative controls on observed results reject omission, substitution, duplication, and empty streams. This checks inventory, not semantic completeness or engine correctness. Future added/removed cases need explicit reviewed manifest update. No production changes. CI pending.

- Compiler static diagnostics `0f683f0a54b41a6073ebab734939cd85b2164a3d` CI 49514347208/job 152436972702 SUCCESS: probe.c, death_reader.c, asi_loader.c and ue4ss_loader.c each exit=0, findings=0. Other host gates PASS; core SHA unchanged 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5. This is not a third-party decoder or independent security audit.

## Historical Lua acceptance inventory guard
The archived Lua replay previously checked process exit and printed case count but did not require the reviewed individual case IDs. Pin 80 distinct IDs from CI 49514347208/job 152436972702; validate exact coverage and process exit and record commit-keyed JSON. Omission, replacement, duplicate and empty-stream negative controls added. Runtime and historical Lua source unchanged; CI pending. No package.

- C acceptance coverage guard `ec784cf47ebeecdb56addc70156699f8de54da40`, CI 49514644464/job 152438007353 SUCCESS: exact 382 case multiplicities, omission/replacement/duplicate/empty negative controls PASS, 382/0/0 and all other gates including compiler static diagnostics PASS. Core unchanged 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5. Vortex skipped.

## Strict sanitizer exit policy for legacy regression runner
Many historical ASan/UBSan fixture executables use default recoverable UBSan behavior; subprocess check=True alone does not ensure a diagnostic fails the suite. Previous verified job 152438007353 contains no actual sanitizer diagnostic. Set halt_on_error=1 for all legacy fixtures, preserve leak detection and add test-only signed-overflow control verifying old recoverable mode exits successfully with diagnostic and strict mode exits nonzero. Existing independent runtime and save parser suites already enforce strict UBSan; no production code or decoder sanitizer scope change. CI pending. No package.

- Historical Lua case inventory `5b30715ff01088cf55e72f58a0a1a4eff3253a25`, CI 49514905799/job 152438898991 SUCCESS: exact 80 cases, omission/replacement/duplicate/empty negative controls, 382/0/0 and all other host gates PASS. Core unchanged 475d3a00436e6819763574d468b6d79030c989570c3e5a547e8d33b4449f61a5.
- Strict sanitizer policy `a509ff2e703f7b11e289fea1549454b95be2e5ab`, CI 49515100331/job 152439571190 SUCCESS: old recoverable diagnostic and strict failure control PASS; full legacy suite and all host gates PASS. No game acceptance.

## ESR-030/031 UI anchor extent validation follow-up
Immediate parent 5a1c26291011f1fe7fd2b52c6c0613ee0719f9a7 retains malformed intermediate anchor slices and accepts malformed final registry extent (capacity/count/chunk limits) with unchanged chunk pointer and count. Apply identical existing extent rules to initial, post-slice and final observations before publishing any page anchors. Exact immediate-parent function replay and candidate with 5 malformed extent modes at both boundaries, positive recovery, existing growth/duplicate/replaced-chunk/expiry tests retained. No new offsets, engine call or balance changes. CI pending. No package.

## ESR-029/031 reflected field inheritance traversal follow-up
Actual findprop used zero-return q() and broke out of the current property list on unreadable name, self-link or 512-entry cap, then searched base class as if absence had been proved. A derived field may be hidden by that failure. Preserve first matching derived field and ordinary confirmed inheritance; reject unreadable list head/name/link, self-link or nonempty tail at the existing cap. No guessed layout or changed field precedence. Exact immediate-parent replay demonstrates six erroneous inherited matches; positive derived/base/empty/not-found cases and recovery. No game ABI claim. CI pending. No package.

- ESR-030/031 UI anchor header `6b2e92199d3fd5e312877a249f876f6b07e8e7c0`, CI 49519465118/job 152454804796 SUCCESS: exact previous/current malformed intermediate/final header and valid recovery replay; independent 382/0/0, historical Lua/MCM, strict sanitizer, ownership/static, x64, provenance and reproducibility PASS. Core SHA256 ff0f3dcc468283ec6ebe00b073d38311043bc860dc345cefe37baa488d90cc78. Vortex skipped.
- ESR-029/031 property traversal `ac78ab4ec5ff4f2ebf59414d6231ad991336b20d`, CI 49519607607/job 152455303493 SUCCESS: six negative inherited-field selections reproduced and corrected; positive derived/base/empty/not-found/recovery cases, full host gates PASS. Core SHA256 5a2c3f0ec7b2638bfba919eeea5a1676baed451a8c6cef6d6a1183d3e51b3edd. Vortex skipped.

## ESR-029/031 UI text method inheritance follow-up
The separate UI method lookup also treats unreadable/truncated/cyclic lists as confirmed absence and may fall through to a base SetText after a named override with incompatible/unreadable parameter metadata. Preserve confirmed inheritance and valid matching derived method; refuse unknown list or incompatible named override. Exact previous/current method lookup replay (13 negative cases), no invocation or new native ABI assumption. A real valid derived override with unsupported layout will now defer text update rather than use a different inherited method; requires game acceptance. CI pending. No package.

## ESR-018 name admission state evidence (test-only)
Separate recoverable pre-call guard failures and invalid output with safe mocked ownership from the intentionally permanent latch after uncertain ownership or modeled exception. Replay exact current name() with local function stubs, no real game process, no native engine calls; valid conversion, missing allocator/vtable, unknown entry, invalid lengths/terminator/read, absent output, changed allocator/free entry, latch and retry controls. Synthetic exception branch is not actual Windows SEH. No automatic re-enable after uncertain ownership, no new ABI assumptions. True fault recovery, ownership of engine strings and exact original failure remain unresolved. CI pending. No package.

## ESR-031 UI target uniqueness after complete tree walk
Even when traversal succeeds, named-child and icon selection treated unresolved names/class relationships as evidence that no other matching child exists. Exact prior/current target selection fixture covers unresolved node, name, class, class link/cycle; preserve known nonmatching type, exact unique target, no ambiguity and optional image fallback. New selection returns no candidate on incomplete observation rather than modifying an uncertain UI target. Additional checked reads may increase UI cost and unresolved names defer optional layout/icon changes; real game acceptance and performance still required. CI pending. No package.

- ESR-029/031 method lookup `8c7eb183515eb9518d065ad49179900e8b8ecbc7`, CI 49519990657/job 152456641090 SUCCESS: 13 negative old/current inherited-method scenarios and positive controls PASS, all host gates PASS. Core SHA256 fcf2032262dc60f027615319cfbe5744875ba83d002c2ca54d3aab1c3f90a3b6. Vortex skipped.
- ESR-018 test-only `c0b1899a65fe1bfab228b15d7cba1a21da45baea`, CI 49520181981/job 152457298606 SUCCESS: actual name admission with stubbed boundaries, temporary rejection/recovery and latched uncertain ownership/modeled exception PASS. Core unchanged; real Windows SEH not tested. No package.
- ESR-031 target selection `c1779321a72c8bb348ef7a80b5c3b1acf0f3183c`, CI 49520362507/job 152457939614 legacy suite FAIL. Source review found stale layout lifecycle fixture extraction: its state-only slice now includes the new selector helper and misses its mocked boundary dependencies. Stop state-only slice before selector; no assertion removed, selector tested separately. Full first-job log pending at time of fixture correction; verify actual failure and rerun. No runtime source change in correction.
- ESR-042 additional historical evidence: UE4SS(20261125-181634).log DCP 2.2 at 21:16:06 and 21:16:16 enumerates two GameInstance objects, each field result successful=0, one PlayerController and one PlayerState. Thus enumeration alone does not establish active GameInstance authority. No raw log, addresses or object identifiers copied. Need actual active world linkage and LocalPlayers/Controller/Pawn identity evidence, not an arbitrary first instance. No change to authority policy.

- CI 49520362507/job 152457939614 confirmed FAILURE from test_ui_layout_lifecycle.py generated candidate.c: undeclared objname, eq and rd at lines 58–60 after helper was accidentally included in state-only extraction. Independent 382/0/0, other host gates and native compile/rebuild PASS on that SHA, but no acceptance. Corrected fixture extraction only in 5f4244e2f39abdd66cdd56b6220147c00929ead0. Retest CI 49520754874/job 152459329115 full SUCCESS: actual old/new widget target selection, original layout tests and all host gates PASS. Core SHA256 e5f8ca3996720ec139ddfebc2a27406a530fc8e51d2d2f904c35386ea911ca7a. No game acceptance or runtime package.

## ESR-031 tracked row retirement follow-up
Immediate parent 30da08dcad0f374985ff87857d2298d1d764f286 discarded pending/stale row bindings when valid_binding returned false; ui_remember_stale also treated uncertain mounted identity as safe to forget, or overwrote an uncertain stale row. Existing layout retirement proof already distinguishes unreadable identity from stable different registry occupant. Reuse that predicate for row claims, preserve uncertainty and allow confirmed retirement, then normal cleanup after recovery. Actual immediate-parent replay with synthetic temporary invalidity and confirmed retirement, original removal/reparent/detach/retry scenarios retained. Existing retirement evidence itself has separately tested mocked boundaries. No new layout assumption; actual lifecycle/GC and possible deferred mount need game verification. CI pending. No package.

## ESR-031 tracked row parent observation follow-up
The tracked-parent reader used zero-default offset reads and accepted null Slot from a single observation, or null Parent from a single observation. A failed offset read could appear as a confirmed detached row and discard a still-live row claim. Reuse existing checked pointer layout predicate; repeat property identity/offset and pointer observations for both row and slot, including confirmed null, and revalidate both bindings. Exact immediate-parent replay tests six cases (two failed offsets, transient null Slot/Parent, changed property identity), normal attached and detached observations, recovery; previous cleanup and identity regressions retained. No change to layout or removal semantics. CI pending. No package.

## ESR-014/031 retirement evidence extent validation
The retirement predicate previously checked the initial index/count and chunk pointer, but omitted capacity/maxChunks and repeated extent validation before accepting a different occupant. Shared existing object_registry_header rules now validate both observations, including valid index. Exact immediate-parent replay with seven malformed initial/final extent scenarios plus normal stable changed occupant, old occupant, and prior torn observation controls. This affects both old row claims and geometry restoration; unreadable or malformed registry stays pending. No new layout assumption. CI pending. No package.

## ESR-031/042 PDA owner outer-chain admission follow-up
Existing page-owner gate still used zero-return q/d for initial owner pointers, flags and class default object; failure reading flags/CDO could be admitted as non-template, and outer/class chain was not rechecked after WidgetTree observation. Require checked reads, repeat original page/tree/view/class/CDO and exclusion flags before final admission, preserve confirmed early null path and existing active-view policy. Exact prior/current replay adds nine scenarios (failed flags/CDO, changed outer/class/CDO, changed flags) with unchanged valid early-null and normal observations. No additional field offsets; current actual local-player authority remains unproven. Additional checked reads may add overhead, measure in game. CI pending. No package.

## ESR-023 central binding extent and identity follow-up
Central valid_binding checked initial count/chunk count but not full capacity/maxChunks, and final observation checked only chunk/item/serial. Unchanged readable old metadata could be admitted when extent shrank or object class/index/size/exclusion flags changed after first read. Move existing shared object_registry_header helper to probe before valid_binding (same predicate, reused by generic object and retirement readers), use complete initial/final extent and repeated identity/size/flags. Exact immediate-parent replay adds 11 negative scenarios plus valid zero serial and recovery. Update existing isolated extraction fixtures and independent binding mock for full header; preserve all original assertions and 382-case inventory. Extra reads may affect frame time; no atomicity claim or new ABI assumption. CI pending. No package.

## 2026-12-15 lifecycle and binding audit — exact host results
- d96671946d8981c8d845e956c91144902c7c56b2 CI 49523285756/job 152468151815 full SUCCESS: ESR-031 uncertain row identity discarded/overwritten reproduced; live recovery and proven retirement PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 7d640f2bc07504741e6d641cb66d3cfffb9636aab97fe3184b724c3430268a05. Vortex skipped; no game acceptance.
- 2fcc9c70f3103accd8362e68a37a48854ba7ca25 CI 49523465271/job 152468776366 full SUCCESS: ESR-031 six uncertain parent/slot observations reproduced; checked repeated metadata and stable null recovery PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 99226a2d857323fe07199add98ed340b3db95e0a7935b19241aaeaf3bb2e5816. Vortex skipped; no game acceptance.
- 77afc95c08e08f73dc9ce19f2521a2476732d7c7 CI 49523596244/job 152469247057 full SUCCESS: ESR-014/031 seven malformed registry retirement observations reproduced; full extent and confirmed retirement PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 a7205fdd3973c49a2914e0908d7ef9e463ffddf4766882066e34dc99e39bd65c. Vortex skipped; no game acceptance.
- 706ffb35b61b50adafba8dc035c1cd459525c593 CI 49523775504/job 152469870170 full SUCCESS: ESR-031/042 nine owner chain/flags/CDO observations reproduced; normal and early null recovery PASS; 382/0/0, historical Lua/MCM, strict sanitizers, ownership/static, x64, provenance and identical rebuild PASS. Core SHA256 5598e607a2239d4c8df7e082e1c4dadffa756626b4021b4d804ecfe4d7796ad5. Vortex skipped; no game acceptance.
- ESR-023 f9bb57dbcdd682beb31f5a118eda2234b444094b CI 49524055334/job 152470859508 full SUCCESS: exact prior/current binding replay, 11 negative cases, valid zero serial and recovery PASS; all host gates PASS. Core SHA256 c1fea2876a5f99b5fcf49cfe982c0308c8ec027e73eb098f4b3843668e4bfbbd. Vortex skipped; no game acceptance.

## ESR-042/033 context transition invalidation
Immediate parent 02d1de233b88a8f22acde255fcd261daccf8fa8e load_context_poll clears death binding and holds XP on lost/replaced context but retains last_actual_rank and verified settings provenance, including a direct transition between live pawns. A new complete XP frame can expose the old observed rank before a fresh query. Invalidate observed rank and settings verification on changed context before publishing pending; preserve configured rates and optional-MCM policy. Actual immediate-parent context replay: direct replacement, loss, stable same owner, reacquisition. Original context consensus tests retained. No proof of local-player authority. CI pending. No package.

## ESR-024/044 pending export retry while player unavailable
Immediate parent worker skips XP sampling without context. hold_xp attempts pending file publication on context loss, but if the write/rename fails and context remains absent, the old ready file can persist without retry. Add paced pending publication admission to idle worker independent of XP sampling, at most once per 2s after the first retry; no overwrite of ready state when committed and not held, no attempts without state path. Preserve immediate existing hold export and actual writer failure retry. Exact immediate-parent worker block replay with stubbed writer outcome, no-context recovery, synthetic 36000 polls persistent failure, ready/missing-path controls. This does not fix a permanently inaccessible path or a blocked worker before initialization/while callback running; those remain explicit limitations. CI pending. No package.

## ESR-016/042 final context validation before XP commit
Immediate parent progression publishes and updates committed XP, then invokes commit_player_context(), which can fail its own final live-context validation silently. Move this existing check before publication and committed XP mutation; require success, otherwise hold and restart four-frame confirmation without changing prior XP. The actual preceding/current progression and actual preceding/current commit helper are replayed together using the independent production writer mock, a synthetic failure at final context check, initial and already-ready failure, recovery. Does not prove atomicity after the last successful observation or campaign identity. Existing XP formulas, death and thresholds unchanged, independent case inventory unchanged. CI pending. No package.

- CI 49525694458/job 152476512671 (fbbddac3b3c882c574333b54d13eda46e1634bc6) FAILURE in new prior_rank fixture under -Werror: unused load_ui_owner and dispatch_rank_context_ready. Existing independent 382/0/0, historical Lua/MCM, sanitizer corpus, static, x64/rebuild PASS, but full acceptance not granted. Add positive owner/rank admission assertion exercising those two helpers; no warning suppression or production change in fixture fix. Parallel CI 49525816541 legacy suite also red before later tests; retain actual logs. Retest pending.

- CI 49526085387/job 152477857394 (cb6fabd1dbaed11ca8d6500aefc71e65909b3c41) FAILURE: context transition and pending-export replays now both PASS (actual baseline negative and new recovery/1800 per 36000 polls); XP commit fixture compile fails with duplicate locales/death_binding/death_adjust/mutant_reward because extraction matched a forward declaration rather than function body. Use exact same anchored function-definition regex as independent audit, not first string occurrence. No production source change or assertion removal. Independent 382/0/0 and all other gates PASS but full candidate not accepted; retry pending. CI 49525816541/job 152476934912 also confirmed earlier unused helper failure; preserve all failed attempts.

## ESR-016 diagnostic commit marker consistency
Final context validation now occurs after stable-frame confirmation but before XP publication. Move existing XP_STABLE_COMMIT diagnostic from confirmation helper to the successful progression commit branch so a rejected final context cannot emit a false commit marker. Preserve exact marker name, four-frame policy, and XP_COMMIT_AT_MS. Pin previous xp_gate alongside prior progression/commit helpers; extend actual replay to require zero commit markers for rejected initial commit, one on confirmed recovery and two after subsequent recovery. No change in reward or gate formula. CI pending. No package.

- CI 49526437390/job 152479080196 (89f3330ca77e8d90d14303c056af09bfa3edc30a) full SUCCESS: actual old/new context rank, pending export and final context commit replays PASS, 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static and x64/reproducibility PASS. Core SHA256 ec4846da40511cdcde9e24a163585d20d94b90d950da05671a25745011be2f7d. Vortex skipped.
- CI 49526605136/job 152479669200 (50d47710501b56d5bc22f76b59a14fad3cf8bd7e) existing regression suite SUCCESS including marker replay, independent acceptance step FAILURE. Source review: exact historical shared xp_gate blob guard correctly rejects the diagnostic relocation. Preserve exact historical gate blob d5f7927a68e89a7ae3f6d3448fb2a03653e6ac6e in test_progress_gate_baseline.inc; use that for prior versions. Current gate must match historical bytes after removal of precisely one old log statement; reject any other difference. No formula change, no repinning or disabling policy guard. Full CI log to be checked; retest pending. Earlier CI 49525995691/job 152477548125 confirmed unused helpers failure as in 49525694458. No game acceptance.

## 2026-12-15 context commit audit — exact evidence
- CI 49526605136/job 152479669200 confirmed FAILURE: historical gate hash protection rejected `xp_gate.inc` diagnostic relocation. Legacy tests including commit marker passed, static/compile/rebuild passed; core SHA256 fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c. No full candidate acceptance on that run.
- CI 49526935939/job 152480835779, 2505e4e23aff5ae7926fd62703f68b21890dbdc7, full SUCCESS: actual old/new context rank, pending export, final XP commit with marker counts and four-frame recovery PASS. 382/0/0 independent, 80 historical Lua, MCM 47 commands/24 asset identities, strict sanitizers, ownership/static, x64, provenance and same-toolchain reproducibility PASS. Core SHA256 fc8c96e115b2dc25a83be721eb740116c359ad672e1e476e9422902360cbf68c. Exact historical gate retained (d5f7927a68e89a7ae3f6d3448fb2a03653e6ac6e), current gate differs only by removal of one diagnostic statement. Independent historical versions run archived gate, current runs current gate. Other balance policy files unchanged by Git blob comparison. Vortex skipped; no game acceptance.

## ESR-016/015/033 pending confirmation source continuity
Immediate parent 9f169bdd9456a44856075f53fc506d5b6d577344 compares only nine numeric pending frame fields and XP/kills. Equal numerical totals can bridge changes of settings_generation, campaign ID, or death penalty clamped to zero. Track confirmation-local settings generation, death enabled/base/total and campaign ID (only when enabled). Reset pending count on provenance change; preserve existing confirmed-ready incremental calculation, four-frame count and all reward formulas. Actual exact old/new progression replays for unchanged totals with settings generation, selected campaign and clamped penalty changes; death-disabled identity change control. Does not establish selected disk campaign belongs to live pawn; no speculative campaign identifier or changed settings policy. CI pending. No package.

## ESR-042 ambiguous versus absent controller hints
Immediate parent 901185fa45c866e4204ac861e49e92dfb1283830 load_candidate conflates invalid/unreadable binding, failed Pawn read, failed capture and invalid offset with absence, allowing another live hint to be selected despite uncertainty. Checked tri-state observation: zero/confirmed retired controller or stable null Pawn permits fallback; uncertain identity, bounds, failed/torn read or non-null unvalidated pawn rejects all selection until recovery. Reuse existing retirement proof and final controller validation; no new layout assumptions. Exact old/new context replay five negatives, stable null and proven retirement positive controls, existing direct change/early/stale rank tests. May defer readiness until successful metadata refresh; measure live costs. Not a proof of local-player authority. CI pending. No package.

## ESR-015/016 selected campaign transition while XP ready
After pending continuity correction, an already-ready XP frame with a changed selected death campaign ID and equal/increasing numeric totals still commits immediately because only decrease/hold requires four samples. With death penalty enabled before and after the change, enter the existing four-frame hold on selected campaign ID change. Preserve same-campaign normal gains, disabled death behavior, and existing zero-kill live-pawn guard; disk selection is not evidence of live campaign authority. Exact immediate-parent replay confirms equal/increasing totals case and same-campaign gain control. CI pending. No package.

## ESR-018/029 name admission continuity before native call
Immediate parent fb66f1072e5bcc85dd69a87b69c35e079e8f313e reads allocator chain before the disabled/profile guard and does not repeat it after native entry validation. A synthetic allocator/vtable/free-entry change during preflight reaches the call, then trips the post-call ownership latch. Move disabled/null guards first, require checked and repeated allocator identities before call, preserve existing conservative post-call latch and ownership logic. Clarify exception message applies to name calls. Exact old/new function replay demonstrates change-before-call, checked-read failure and disabled guards; existing transient output and modeled exception cases retained. No claim of atomicity or real exception recovery, and no new native offsets or ABI assumptions. CI pending. No package.

## 2026-12-15 confirmation continuity and name admission — exact host results
- 901185fa45c866e4204ac861e49e92dfb1283830 CI 49528573601/job 152486509059 full SUCCESS: actual old/new pending confirmation provenance, settings/campaign/clamped penalty and disabled death control PASS; 382/0/0, historical Lua/MCM, sanitizer/ownership/static/x64/rebuild PASS. Core SHA256 21cd8b183f1b5e3826eed4da3c64a251fdca6a29161c5135ea2bddc4c1fa259c. Vortex skipped.
- 4a3e315997d948911202094448d1fded446ca8e5 CI 49528813225/job 152487357041 full SUCCESS: actual uncertain competing hint old/new replay, five negatives and stable null/retired controls PASS; all host gates PASS. Core SHA256 298b4841ac72135efca88bf6e783aa32f76ffe201233ac29dd53777d02d4ff04. Vortex skipped.
- fb66f1072e5bcc85dd69a87b69c35e079e8f313e CI 49529148630/job 152488545223 full SUCCESS: actual selected campaign transition with equal/increasing XP, same-campaign gain control PASS; all host gates PASS. Core SHA256 2e436575c0fa2978e4c2d578bb2e28da7baf4cee4a3e0de3b5e0c2f86e2143b0. Vortex skipped.
- ESR-018/029 26fcefb9c5c1354cb13ea4b84c794447f489272d CI 49529465390/job 152489664423 full SUCCESS: exact old/new name preflight replay and earlier corrections PASS; 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 bf6a7f1b44fb0a84861b4a3075ab09d44ee016a3b451cccdbb4b83f01fbf3f6a. Vortex skipped. No game acceptance.

## ESR-010/038 late completion is not successful recovery
Immediate parent 9fd717a1eb5c90aef6e4ed304933525a3ea17836 dispatch_poll rejects late/overrun/stale-context results but resets dispatch_failures on every DONE with successful restoration. Thus repeated late callbacks never gain bounded failure pacing. Retain the existing 2/4/8/16s backoff on stale completion; reset only on timely current-context DONE. Preserve running ownership, no forced cancellation, restore quarantine, existing rank retry policy. Exact prior/current dispatch admission/backoff/poll replay five consecutive late completions and healthy reset; update earlier assertions explicitly to distinguish rejected completion from healthy recovery. No real-game timings or claim of recovery from genuinely hung engine call. CI pending. No package.

## ESR-010/017 MCM transaction lease admission
Immediate parent 78f8b1a7f760370a716ebf6d17ab4bea5b033942 can start live migration after deep-copy/compaction overruns the callback lease; subsequent copies can also continue after expiry. Require existing context/deadline follow-up gate after preparation, immediately before each new live copy, and before successful completion. Do not gate verified rollback or scratch release on the deadline. The existing cleaner's conservative failure latch and rollback behavior remain (a rejected pre-write transaction may disable optional cleanup for this session; settings are not converted). Actual exact-parent/current transaction orchestration replay: expiry during clone, first live copy, final live copy; expected zero/one/three writes and reverse verified rollback; healthy control and old visibility/identity failure tests retained. No guarantee that a single native call returns or that scratch preparation itself is bounded by the lease. CI pending. No package.

- CI 49532359879/job 152499702368 (78f8b1a7f760370a716ebf6d17ab4bea5b033942) FAILURE in new prior_late fixture under -Werror: unused expected delay array in prior branch. Existing independent 382/0/0, historical Lua/MCM, strict sanitizer corpus, ownership/static and x64/rebuild PASS; core SHA256 a2cdd599e37848d734240268a4d227676417c5734b0eccddf97c884ae05a51aa. No full candidate acceptance. Explicitly mark oracle array unused in the prior branch without suppressing warnings or altering runtime. Retest pending.

## ESR-010/024 overrun pending publication retry
Immediate parent 07fc119538868eb069efa8f8668d2cf5b565aec3 only invokes pending_export_retry in idle worker. During a running overrun, if initial pending write fails and samples remain pending without another hold_xp call, the old ready file may remain indefinitely. Use same worker-owned deadline and helper in overrun path after execution-deadline admission; no additional native engine calls, no cancellation, no overwrite of ready data. Exact prior/current worker_overrun_sample with actual pending helper and synthetic writer/sample boundaries; 36000 polls persistent failure, recovery, no duplicate successful pending writes or ready overwrite. Actual writer failure tests remain in independent audit. Does not guarantee progress if worker itself blocked or filesystem permanently inaccessible. CI pending. No package.

## ESR-010/031 PDA callback lease boundaries
Immediate parent 7094c10f8bd3bf2591a1361885b73c4a9980b964 ui_execute may begin another creation, attach a row, style it or start optional icon/layout work after earlier engine calls exhaust the callback lease. Apply existing deadline/context follow-up predicate at major new-work boundaries: after cleanup, before second creation, before live attach, before vertical slot styling and post-attach success, before mounted update and each optional layout/icon stage. Keep verified tracked-row cleanup available after partial attach and preserve completed mount if only optional work must be deferred. Exact prior/current ui_execute replay: expiry after first creation, on attach, during icon work, recovery and existing per-stage failure controls. This does not preempt a single already-running native call or guarantee all subcalls are bounded. CI pending. No package.

## ESR-043/010 actual-thread ticket contention coverage
Add test-only pthread contention of the existing production ticket_claim/ticket_next/ticket_phase helpers, with two competing callback claimants and one publisher/canceller. Historical untagged CAS (same operation as archived Alpha2 exact admission fixture) negative control: 1000 deterministic interleavings with delayed callback across replacement; current: 12000 rounds, 4000 stale-generation replacements, 4000 simultaneous claims, 4000 cancel-vs-claim races; exactly one winner, acquire/release-protected payload and completion, no stale claim. Sanitizers ASan/UBSan, not ThreadSanitizer or actual Unreal/Windows concurrency. No production changes. CI pending. No package.

## 2026-12-15 callback lease and concurrency — exact host results
- 1897e4a80b4d774ea120a0cdc85946f1e27b2705 CI 49532626981/job 152500608348 FAILURE at same unused `expected` array as 49532359879; later legacy MCM tests not reached. Independent 382/0/0 and all other gates passed, core SHA256 083f56c6c59f50b50ddf3dd10ed18af3a51c81fa3800dccafee0c46de7072a90. Prior test-only correction retained.
- 07fc119538868eb069efa8f8668d2cf5b565aec3 CI 49532703845/job 152500879783 full SUCCESS: actual late completion backoff and MCM live lease prior/current negatives reproduced, 2/4/8/16/16s, timely reset, verified reverse rollback, healthy controls PASS; independent 382/0/0, all other host gates PASS. Core unchanged from 1897e4a80b4d. Vortex skipped.
- 7094c10f8bd3bf2591a1361885b73c4a9980b964 CI 49532815447/job 152501269549 full SUCCESS: actual overrun pending retry baseline negative/current PASS, 1800 attempts/36000 polls, recovery and no cancellation; ownership gate PASS, independent 382/0/0 and other gates PASS. Core SHA256 7d157ec24662eb39e910ab3919ab90f093046195008938c420376901f302cbb3. Vortex skipped.
- 2cc493727b2fa8e9dad6a4f2415d330c3e93aa77 CI 49533063284/job 152502140145 full SUCCESS: actual PDA lease baseline and corrected creation/attach/cleanup/optional layout replay PASS, ownership and independent 382/0/0 and other host gates PASS. Core SHA256 e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5. Vortex skipped.
- ESR-043/010 0da86f2f5577f34230fd100299fe83727f925184 CI 49533431171/job 152503411886 full SUCCESS: 1000 historical untagged CAS real-thread replacement negatives, 12000 current rounds, exact production ticket helpers, stale/cancel/claim and payload assertions PASS. All previous replays, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 e1c11c97cb3f3096699a6d542106b4325a4012c7988423469667efaec2dd63e5 (same runtime as 2cc493727b2f). Vortex skipped. No game acceptance.

## ESR-018/031 language temporary lifetime
Immediate parent 189c1d29330c2b91046fc103adedea7f41d76f46 uses unconditional finally destructor for language FString, even on changed property/entry/binding or malformed return. Use checked metadata and repeated exact lifetime observations; retain a single static slot on uncertain ownership/exception and disable future language queries (last locale preserved), recycle only after verified synchronous destruction. Existing FText path not changed. Exact prior/current replay 10000 successful cycles, five uncertainty cases and failed read/call controls. Conservative trade-off: language may stop updating for session after ambiguous release; no proof of actual UE allocator ABI or Windows SEH. CI pending. No package.

## ESR-017/032 MCM scratch release ownership
Immediate parent e720d032f76facfc5cbac2d20fe764960c43d639 mcm_tx_release unconditionally discards scratch claims even when a reflected destructor refuses or throws; only checks owners before the whole release sequence. Validate each ready temporary against exact live target, clear its claim only after successful destruction, stop and latch optional cleaner on any uncertainty, retain remaining scratch. No deadline gate for release, no change to migration or rates. Actual prior/current orchestration replay: 10 successful destroys in order, first destroy failure, target identity loss between destroys, defaults identity loss after nine destroys. Real native destructor and exception behavior not proved; bounded retention intentionally preferred to unsafe retries. Existing transaction fixture now provides exact owner before direct release. CI pending. No package.

- Source review of test_mcm_tx_target.py found old extraction stop at mcm_tx_release would include the new release_value helper outside its transaction-only mock. Move stop to release comment, retaining exact apply/rollback body and existing assertions; new release replay independently covers that helper. Test-only. CI pending.

## ESR-018/031 language allocation read gate follow-up
Immediate parent 346c8c5e329444871882305c3b47d98e4c17b0ce verifies FString header and property identity but still destroys a non-null allocation when its payload read fails. Require checked bounded reads of claimed characters (at most 4095, 64-char chunks; one character for allocated empty string), preserve semantic rejection for unused language, repeat header identity before destruction. Unreadable allocation retains single quarantine slot; no claim that readable allocation proves ownership. Exact previous/current failed-read replay, old unconditional destructor baseline and 10000 successful cycles retained. Existing mock failed-call with readable allocation still releases. CI pending. No package.

## ESR-027/029 explicit FText metadata reads
Immediate parent 924c1c345ebb98fe9e10a133821f1454970f6ae5 text_property_ok and text_lifecycle_prepare use value-returning reads for expected zero offsets and null next-property links. Failed reads can satisfy those tests. Require checked reads of property vtable/class/dimension/size/offset, return flags, string input metadata and setter argument/list link. No new expected layouts or ABI addresses. Exact prior/current property and lifecycle functions replay both existing profiles with synthetic native body/registry boundaries; three missing-read negative cases plus wrong-size/offset/identity/list controls, actual release admission and recovery. Independent existing exact-byte ABI test retained with checked metadata mock (same IDs), actual ui_set 8192-cycle tests unchanged. CI pending. No package.

- Source review of FText lifecycle test found missing mock for existing native_entry_ready(1). Add explicit successful process-entry stub; exact-entry byte guard continues to be independently tested by test_native_entry.py, and no production code is changed. CI pending.

## 2026-12-15 temporary ownership — exact host results
- e720d032f76facfc5cbac2d20fe764960c43d639 CI 49534694992/job 152507826367 full SUCCESS: actual language lifetime baseline negative/current replay, 10000 balanced cycles, changed metadata/malformed output rejected. Independent 382/0/0 and all other gates PASS. Core SHA256 656280e591524cd2e9304eef1785f716b5f28836a9dfc2e2cb19e89c71b49d6a. Vortex skipped.
- 9e18d2316f69e97b9c8d1218a696295faf598c0d CI 49534844813/job 152508359671 FAILURE: prior transaction-only extraction included new release helper, undeclared mcm_destroy/mcm_clean_failed/str. Other gates PASS. Core SHA256 f55d97f8c2be2ef2be02ffb87fb6a515cd9dfba553540e8dec41757c16a39a7f. No acceptance. Test-only extraction correction on 346c8c5e329444871882305c3b47d98e4c17b0ce.
- 346c8c5e329444871882305c3b47d98e4c17b0ce CI 49534951979/job 152508729935 full SUCCESS: actual scratch release negative and per-value identity/read refusal, ten successful releases; independent 382/0/0 and all other gates PASS. Core unchanged from 9e18d2316f69. Vortex skipped.
- 924c1c345ebb98fe9e10a133821f1454970f6ae5 CI 49535305499/job 152509905604 full SUCCESS: actual language unreadable allocation negative/current replay PASS; independent 382/0/0 and all other gates PASS. Core SHA256 64827d3ecfee9c7bfd6f739409fbe7339e651e144751205003984dd560a1ad22. Earlier language test's descriptive 'refused read/call release' label now only applies to readable failed-call control; explicit failed-read test supersedes it and requires quarantine. Vortex skipped.
- e1b5e65a381d586eb92170190e5a093c41efeaf2 CI 49535558783/job 152510798933 FAILURE: new FText lifecycle mock omitted native_entry_ready declaration, other gates PASS. Core SHA256 f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f. Test-only stub added on 71385d05d0e7.
- ESR-027/029 71385d05d0e77ffeb6a554b38605861edb24764b CI 49535616721/job 152511001258 full SUCCESS: actual FText lifecycle old/new replay both profiles, explicit zero-offset and property-list reads, release identity/read rejection and recovery PASS. All previous replays, independent 382/0/0, 80 historical Lua, MCM, strict sanitizers, ownership/static/x64/reproducibility PASS. Core SHA256 f5c5b0cf178c7b0359b9dede3ccb43965ee644aad744754199bdf0c966617c1f. Vortex skipped. No game acceptance.

## ESR-027/031 post-conversion FText setter admission
Immediate parent 89380c915482b7494d3e040a09d1d0386c444805 ui_set validates destination only before conversion, then unconditionally invokes saved setter if converted. Retain original widget/method/converter Binding identities; recheck current lease, original identities, method selection and existing lifecycle ABI before setter. Release remains independent of lease/target, but requires original converter binding. No changed layout assumptions or new native entry addresses. Actual immediate-parent/current ui_set replay with modeled destination/release rejection and 8192 normal updates; actual lifecycle helper tested with expired lease, lost widget/method/converter and changed method. Existing historical property fixtures, independent actual ui_set lifecycle and exact ABI inventory retained. Additional verification may increase game-thread cost; real performance and ownership unproved. CI pending. No package.
