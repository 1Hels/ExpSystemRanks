# ESR 2.6.1 Battle Test 8 — исправление ESR-069 (ProcessEvent + hook UE4SS)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-8`
**Commit SHA:** `8da769c7025dcdfc90299d3745afbc56c02ca1b8` (код `59a2bcc`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 8`
**Статус:** собран и проверен CI; исправляет единственный оставшийся блокер BT7 (ESR-069). GAME-PASS не присвоен.

## Что показал реальный тест Battle Test 7

Приватный лог владельца 617 строк/16091 байт, ASI, GOG 2.1, marker `ESR Native Core 2.6.1 Battle Test 7`:
- **metadata scan исправлен:** ранние пассы 0.36–0.51 с; финальный пасс `130407171` → `UI_PAGE_BOUND_AT_MS=130419484` → `METADATA_PASS_COMPLETE=130419500` (20-секундного обхода больше нет); один reject с `METADATA_COMMIT_REASON=16` до загрузки мира.
- **manager scan исправлен:** `validObjects=0x69501`, `size830Candidates=1`, `identified_live=1`, `MANAGER SaveLoadManager/TimeManager/WorldMapManager matches=1`, `DONE`.
- **MCM и XP/статистика работают:** `MCM_SETTINGS_READY` (291 строка, 47 current, 0 legacy); `ANALYTICS_KNOWN_REFERENCE_PINNED`, `SID_ALL_18_VERIFIED`, `XP_STABLE_SAMPLE` ×3, `XP_STABLE_COMMIT`, `XP_COMBINED` (`total_xp_candidate=26691`, `26727`, `26763`; `kill_xp=6612`, `preview_tier=8`).
- **Блокер:** все вызовы ProcessEvent не выполнялись: `UI_CREATE_FAIL_STAGE=4` (`native_process_call` вернул 0), `UI_RESULT=2`; `rank_probe_result=2`, `RANK_SYNC_REJECT invalid object/result or exception`; нет `LANGUAGE`/виджетов/синхронизации ранга. MCM (без ProcessEvent) и FName работали.

### Причина

В игре глобально загружен UE4SS (`dwmapi.dll` — UE4SS Injection Proxy, `ue4ss/UE4SS-settings.ini`: `HookUObjectProcessEvent = 1`), который ставит inline-hook на первые ≤16 байт `UObject::ProcessEvent`. Строгая проверка `native_entry_ready(1)` требовала точного совпадения первых 80 байт и отклоняла все вызовы. При этом сигнатура ProcessEvent с байта 16 совпадает — в логе `PROCESS_EVENT_MATCH_COUNT=1`, `PROCESS_EVENT_RESOLVED_RVA=0x207F260`; FName (`native_entry_ready(0)`) проходил. Release 2.6 вызывал ProcessEvent напрямую, поэтому работал с тем же UE4SS.

## Исправление ESR-069 (код `59a2bcc`)

- FName (`native_entry_ready(0)`) остаётся строгим (точное маскированное сравнение).
- ProcessEvent (`native_entry_ready(1)`): при несовпадении пролога допускается только:
  1. неизменная маскированная сигнатура с байта 16 до конца (80 байт);
  2. распознанный переход в байтах 0..15: `E9 rel32`, `EB rel8`, `FF 25 disp32` (указатель читается из памяти), `48 B8/B9/BA imm64; FF E0/E1/E2`;
  3. цель перехода ненулевая, не равна точке входа и находится на исполняемой странице (`code_page`).
- Любой другой изменённый/повреждённый пролог, изменение сигнатуры с байта 16, ошибка чтения указателя, неисполняемая/нулевая цель или чужой profile vector — reject (fail-closed).
- `test_native_entry.py` переписан: exact entry обоих профилей; strict FName; положительные E9/EB/FF25/mov-jmp hooks for ProcessEvent; отрицательные контроли (изменённая сигнатура после байта 16, битый/неисполняемый/нулевой target, ошибка чтения указателя, 0xCC-пролог, чужие/out-of-image профили).

## CI

- Dev до кандидата `59a2bcc`: audit run [49835047973](https://github.com/1Hels/ExpSystemRanks/actions/runs/49835047973) jobs `153553056854`/`153553057491` SUCCESS; security run [49835048004](https://github.com/1Hels/ExpSystemRanks/actions/runs/49835048004) jobs `153553056872`/`153553057291` SUCCESS.
- Кандидат BT8:
  - build [49835675570](https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675570) job `153555334514` SUCCESS
  - audit [49835675450](https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675450) jobs `153555334261`/`153555334887` SUCCESS
  - security [49835675587](https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675587) jobs `153555339578`/`153555340255` SUCCESS
  - 672/0/0; `PASS native entry admission...`; 99 legacy invocations; static diagnostics 0 findings; ownership gate PASS; clean rebuild byte identity; marker `ESR Native Core 2.6.1 Battle Test 8`; staging PASS.

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `05abc48c21f3f09497f331f8c1b9918dd1e0dd2d64b8ff445cd48cf769f7203c`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки (нужен вход в GitHub)

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 8.zip`
  - ID `17018380603`, 743 937 байт, SHA256 `d5e6a6a4fe531b046ce193a553123caddce039727c2951d22394bf6e1b8e9cd4`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675570/artifacts/17018380603
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 8.zip`
  - ID `17018535484`, 744 971 байт, SHA256 `a55c1bff177c62d3c4b2b34632229de00eeee244c113b4c876a0affdd43daa78`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675570/artifacts/17018535484
- **Source (отдельно):** `ExpSystemRanks 2.6.1 Battle Test 8 Source.zip`
  - ID `17018630307`, 995 229 байт, SHA256 `4a2bf4d8e5f08a2e9f90b4fc2c7c42cfb1ae0f78c414269301fb9211e5ba344f`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49835675570/artifacts/17018630307
- Локально: `C:\Users\РусланПК\Downloads\ESR-Battle-Test-8\` (ZIP + `.url`).

Проверка скачанных ZIP: SHA256/размеры совпали с CI; ASI/UE4SS имеют `Stalker2/` в корне без обёрток/вложенных ZIP (22/24 файла), PE x64, маркер `ESR Native Core 2.6.1 Battle Test 8`; `verify_vortex_archive.py` PASS (ASI 19/3, UE4SS 21/3); `verify_source_archive.py --commit 8da769c... --archive ...` PASS (304 members / 1 735 266 bytes).

## Что сделать владельцу

1. В Vortex удалить/отключить **Battle Test 7** и установить только **ExpSystemRanks ASI 2.6.1 Battle Test 8.zip** (UE4SS и S2AE можно оставить — BT8 с ними совместим; UE4SS-редакцию ESR не ставить).
2. Проверить, что в логе первая строка `ESR Native Core 2.6.1 Battle Test 8`, `ESR_ADAPTER=ASI` (и SHA256 `ESRNativeCore.dll` = `05abc48c...`, если нужно).
3. Загрузить сохранение, открыть «Статистику» КПД, проверить виджеты ESR, MCM, ранг, смерть/штраф, загрузку сейва.
4. Ожидаемые маркеры BT8: `METADATA_PASS_COMPLETE` с `UI_EARLY=1/1/1`, `DONE`/`STATS_OK`/`XP_STABLE_COMMIT`/`XP_COMBINED` (уже работали в BT7), теперь без `UI_CREATE_FAIL_STAGE=4`; `UI_RESULT=0`, `UI_NATIVE_21_ROW_OK`, `UI_NATIVE_OK`, `UI_LAYOUT_21_OK`, `LANGUAGE ...`, `RANK_SYNC_OK` (если ранг требует синхронизации).
5. Если снова не работает — прислать полный `ExpSystemRanks.log`.

## Ограничения

GAME-PASS не присвоен; нужен реальный бой GOG/Steam ASI/UE4SS. Независимое ревью фикса ESR-069 запрошено отдельным субагентом; при блокирующих замечаниях кандидат будет пересобран. Остаточные риски ревью BT7 (identity-валидация кэшей, lease-окно после второго create) остаются для финальной закалки.


## Независимое ревью фикса ESR-069 (субагент, read-only)

Ревью `59a2bcc` / `native_entry.inc` и `test_native_entry.py`: **блокирующих замечаний нет**. Подтверждены корректность strict-сигнатуры с байта 16, знакового rel32/rel8, RIP-relative `FF 25`, пар регистров mov-jmp, запрета null/self/неисполняемой цели, строгости FName и наличия отрицательных контролей в тестах. Отмечены только low-пробелы покрытия (`B9/E1`, `BA/E2`, отрицательный `EB`, self-target, ненулевой `disp32`, внешняя trampoline-страница вне образа) и остаточный риск: фактическая кодировка hook UE4SS в BT7 не логировалась, поэтому BT8 — первая реальная проверка; при повторном отказе ProcessEvent нужно добавить диагностику первых 16 байт. BT8 остаётся актуальным без пересборки.


## Реальный тест Battle Test 8 — GOG 2.1 ASI: подтверждено владельцем

Приватный лог владельца 526 строк/14823 байт, `ESR Native Core 2.6.1 Battle Test 8`, `ESR_ADAPTER=ASI`, `PROFILE GOG 2.1 layout`; установленный `ESRNativeCore.dll` SHA256 `05abc48c21f3f09497f331f8c1b9918dd1e0dd2d64b8ff445cd48cf769f7203c` (BT8). В игре одновременно активны UE4SS (`HookUObjectProcessEvent=1`) и S2AE; ESR-069 фикс сработал.

Подтверждённые маркеры:
- metadata: ранние пассы 0.36–0.5 с; финальный `METADATA_PASS_BEGIN=131996281` → `UI_PAGE_BOUND_AT_MS=132006062` → `METADATA_PASS_COMPLETE=132006093`; ранние reject `class cache identity changed` (строки 57, 80) восстановились;
- MCM: `MCM_MANAGER_FOUND`, `MCM_SUBTYPE/ACTOR_MATCHES=1`, `MCM_ROWS=291`, `MCM_CURRENT=47`, `MCM_LEGACY=0`, `MCM_SETTINGS_READY`; позже `MCM_CHANGED Death Penalty=220`, `MCM_SETTINGS_APPLIED=1`, `MCM_RECALC_COMMITTED=1`;
- UI: `LANGUAGE ru`, `UI_DATA_PENDING`, `UI_TEXT_READY_BEFORE_ATTACH`, `UI_TEXT_REBOUND_AFTER_ATTACH`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_AT_MS=132007593`, `UI_LAYOUT_PREPASS` ×2, `UI_LAYOUT_21_OK`, `UI_LAYOUT_READY_AT_MS=132008859`, `UI_RESULT=0`, `UI_NATIVE_OK`; при данных `UI_DATA_READY`, `UI_RESULT=0`/`UI_NATIVE_OK` (строки 239–249 и далее);
- manager scan/XP: `validObjects=0x67150`, `identified_live=1`, `MANAGER SaveLoadManager/TimeManager/WorldMapManager matches=1`, `DONE`, `STATS_OK`/`SID_ALL_18_VERIFIED`, `XP_STABLE_SAMPLE` ×3, `XP_STABLE_COMMIT`, `XP_COMBINED` (`total_xp_candidate=26693`; после перезагрузки/ребазы `26691`, `XP_REBASE_CONFIRMED`);
- смерть/штраф/ранг: `MCM_CHANGED Death Penalty=220` → `DEATH_SELECTED_SLOT=0`, `DEATH_COUNT=234`, `DEATH_BINDING_READY`, `XP_COMBINED` с `death_penalty_total=51480` (234×220), `total_xp_candidate=0`, `preview_tier=1`, `rank_before=3`, `actual_game_rank=0`, `target_game_rank=0`, `rank_command_sent=1`, `RANK_SYNC_OK`. Владелец подтвердил: «теперь работает».

Важно: владелец подтвердил, что `Death Penalty=220` выставлен намеренно как один комбинированный тест трёх проверок: (1) работает ли штраф за смерть (`death_penalty_total=51480` при 234 смертях), (2) меняется ли ранг в статистике/UI (`preview_tier=1`, `total_xp_candidate=0`), (3) меняется ли фактический игровой ранг (`rank_before=3` → `actual_game_rank=0`/`target_game_rank=0`, `RANK_SYNC_OK`). Все три результата положительные; это не ошибка настройки, а успешная проверка MCM→штраф→UI→фактический ранг. После теста настройку можно вернуть к 0/обычному значению.

Остаточное наблюдение после закрытия КПК (ESR-070): `UI_PDA_VIEW_CLOSED` → повторные `METADATA_RECOVERY_CAUSE=64`/`METADATA_PASS_BEGIN`/`UI_EARLY_PAGES=0`/`METADATA_PASS_COMPLETE` каждые ~3–6 с (6+ пассов за ~70 с), `PERF ui_search` 14.0 с и 8.0 с CPU за 60-секундные окна; один раз `UI_LAYOUT_RESTORE_RETIRED` ×2 и `UI_RESULT=1`/`UI_NATIVE_PENDING_OR_REJECT`. Исправление — в `2026-12-16-ESR-070-pda-closed-scan-loop.md` (dev, CI ожидается). На BT8 функциональность UI/XP/ранг/MCM подтверждена на GOG 2.1 ASI; матрица Steam/UE4SS ещё требует проверки.
