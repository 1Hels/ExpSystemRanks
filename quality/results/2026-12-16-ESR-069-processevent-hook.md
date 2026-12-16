# ESR-069 — ProcessEvent guard отклоняет легитимный hook UE4SS (BT7: UI/ранг не работают, XP работает)

**Дата:** 2026-12-16
**Кандидат:** Battle Test 7, `candidate/2.6.1-battle-test-7`, SHA `5f0d522708e7e51a762debd34e5d34590069b411` (код `a8bed6f`).
**Среда:** GOG 2.1, `ESR_ADAPTER=ASI`, `ESR Native Core 2.6.1 Battle Test 7`; приватный лог 617 строк/16091 байт. В игре глобально установлен UE4SS (`dwmapi.dll` — UE4SS Injection Proxy, `ue4ss/UE4SS-settings.ini`: `HookUObjectProcessEvent = 1`), а также S2AE (`winmm.dll`).

## Что реально произошло в BT7 (важно)

- **Metadata scan исправлен:** ранние пассы 0.36–0.5 с; финальный пасс `METADATA_PASS_BEGIN=130407171` → `UI_PAGE_BOUND_AT_MS=130419484` → `METADATA_PASS_COMPLETE=130419500`; один reject с `METADATA_COMMIT_REASON=16` (функция) до загрузки мира, затем успешная публикация. 20-секундного `ui_walk` больше нет.
- **Manager scan исправлен:** `validObjects=0x69501`, `size830Candidates=1`, `identified_live=1`, `MANAGER SaveLoadManager/TimeManager/WorldMapManager matches=1`, `DONE`; ниже `STATS_OK`/`SNAP`/`XP_STABLE_SAMPLE` → `XP_STABLE_COMMIT` → `XP_COMBINED`.
- **XP работает:** `total_xp_candidate=26691`, далее `26727`, `26763`; `kill_xp=6612`, `core_xp=18867/18803/18839`, `preview_tier=8`, `XP_COMBINED`; MCM (`MCM_SETTINGS_READY`, 291 строк, 47 current, 0 legacy) работает.
- **Но UI/ранг/язык не работают из-за ProcessEvent:** каждый UI job — `UI_CREATE_FAIL_STAGE=4`, `UI_CREATE_HAD_FIRST=0`, `UI_CREATE_AFTER_A=0`, `UI_RESULT=2`, `UI_NATIVE_PENDING_OR_REJECT`; каждый rank probe — `rank_probe_result=2`, `RANK_SYNC_REJECT invalid object/result or exception`; маркера `LANGUAGE` нет. `UI_CREATE_FAIL_STAGE=4` в `ui_create` означает, что `native_process_call()` вернул 0.

## Причина (CODE, высокая уверенность)

`native_entry_ready(1)` в `native_entry.inc` требовал точного совпадения первых 80 байт `UObject::ProcessEvent` с эталоном. UE4SS при `HookUObjectProcessEvent = 1` ставит inline-detour на первые ≤16 байт пролога. Сигнатура ProcessEvent с байта 16 и далее остаётся исходной — это подтверждается самим логом BT7: `PROCESS_EVENT_MATCH_COUNT=1`, `PROCESS_EVENT_RESOLVED_RVA=0x207F260` (скан `ed_resolve` проверяет шаблон с anchor=16), а `native_entry_ready(0)` для FName работает (все имена/metadata разрешаются). Но точное сравнение пролога байт 0..15 падало, поэтому `native_process_call()` отказывал **во всех** вызовах ProcessEvent: Create, GetRank, GetCurrentLanguage, SetText. MCM работает, потому что читает/пишет память без ProcessEvent. Release 2.6 вызывал ProcessEvent напрямую и поэтому работал с тем же UE4SS.

## Исправление

- FName (`native_entry_ready(0)`) остаётся строгим: точное сравнение маскированных байт.
- ProcessEvent (`native_entry_ready(1)`): если точное сравнение не прошло, допускается изменённый 16-байтный пролог **только при**:
  1. байты 16..79 (маскированная сигнатура) строго совпадают с эталоном;
  2. пролог распознан как переход на исполняемую память: `E9 rel32`, `EB rel8`, `FF 25 disp32` (косвенный переход по указателю, читаемому из памяти), `48 B8/B9/BA imm64; FF E0/E1/E2`;
  3. цель ненулевая, не равна самой точке входа и `code_page(target)` подтверждает исполняемую страницу.
- Нераспознанный/повреждённый пролог, изменение сигнатуры с байта 16, нечитаемая/неисполняемая/нулевая цель, чужие profile vector — по-прежнему reject (fail-closed).
- `test_native_entry.py` расширен: exact entry для обоих профилей; strict FName; принятие E9/EB/FF25/mov-jmp hook с исполняемой целью для ProcessEvent; отказ при изменённой сигнатуре после байта 16, невалидной/нулевой/неисполняемой цели, ошибке чтения указателя, нераспознанном прологе (0xCC), чужих/out-of-image profile.

## Статус

REPORT/REPRO по приватному логу BT7; CODE; исправление и HOST-PASS ожидаются; кандидат Battle Test 8 — после полного CI. ESR-069 не CLOSED до реального боя. [Issue #20](https://github.com/1Hels/ExpSystemRanks/issues/20).
