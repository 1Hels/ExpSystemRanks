# ESR-073 — forced-dynamic BT11: виджеты появились, но пустые (нет звания/опыта)

**Дата:** 2026-12-17
**Дефект:** ESR-073 (P2, экспериментальный dynamic-режим), [Issue #25](https://github.com/1Hels/ExpSystemRanks/issues/25)
**Код исправления (dev):** `0f08728e6eee02d93410cb775cf926482dc3031d`
**Кандидат:** Battle Test 12, ветка `candidate/2.6.1-battle-test-12`, SHA `a041320a01543cf3921da6d448d1b1b3bf474b62`
**Статус:** исправлено в источнике, dev CI зелёный, BT12 собран/проверен/опубликован pre-release; реальный forced-dynamic лог BT12 ещё не получен. Не CLOSED.

## Наблюдение владельца

«Виджеты появились, но они были пустые, без звания и опыта». Приватный лог Steam 2.1.1 ASI (599 строк, 09:19:14): установленный Core SHA256 `8bd52ddbe767000052a6252bcf4bcb5cbc70c80f8370de1c66c784a266f57f90` = **BT11**, `ESR_ADAPTER=ASI`, **`PROFILE DYNAMIC layout (experimental)`**, `DISCOVERY_OK; DYNAMIC_LAYOUT forced experiment; reference ABI validated at runtime` (запуск с `ESR_ALLOW_UNKNOWN_LAYOUT=1` + `ESR_FORCE_DYNAMIC_LAYOUT=1`).

Лог показывает: UI смонтирован (`UI_NATIVE_21_ROW_OK`, `UI_LAYOUT_21_OK`, `UI_RESULT=0`, `UI_NATIVE_OK`), но данных нет (`UI_DATA_PENDING`, `UI_ROW_MOUNT_DATA_READY=0`, нет `UI_DATA_READY`, нет `XP_STABLE_COMMIT`/`XP_COMBINED`), `XP_WAIT_REASON table layout or external ABI pending`. Fail-closed сработал (неверные значения не показаны, краша нет), но dynamic-путь не смог подтвердить раскладку.

## Причина (CODE, подтверждена логом)

1. **Неоднозначность dynamic-аналитики:** dynamic-скан нашёл уникальные weight/species (`0x280`/`0x190`), но **4 валидных kill-pair**: general `0x2f0`/`0x648`, kills `0x340`/`0x698`, все с total=9 → `ANALYTICS_KILL_PAIR_COUNT=4`, `ANALYTICS_LAYOUT_AMBIGUOUS` на каждой попытке (backoff 2/4/8/16/30 с). Среди пар была валидированная reference-пара `0x2f0`/`0x340`, но политика принимала только `pairs==1`. В результате `analytics_layout_mode` не становился 1; `table_select` оставался pending; `blueprint_probe`/`opaque_set_probe` (завязаны на `analytics_layout_mode==1`) не запускались.
2. **Time-слот native-менеджера:** `SaveLoadManager` не имеет отражённых float-полей (`TIME_METADATA_FIELDS=0`/`TIME_REFERENCE_FIELDS=0`), поэтому dynamic time-probe давал `TIME_LAYOUT_DYNAMIC_UNVERIFIED` и `time_offset_ex` возвращал 0 для этого менеджера; `TimeManager.Realtime` при этом подтвердился (`0xa8`).
3. Внешние quest/map в dynamic-режиме уже подтвердились (`EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, quest `0x398`, map `0x180`).

## Исправление (`0f08728`)

- `analytics_layout_policy.h`: добавлена `analytics_choose_pair(pairs, reference_pairs, anchors, candidate, reference, &out)` — при нескольких валидных парах, если среди них есть reference-кандидат и `sid_anchors`/weight/species валидны, выбирается reference-пара после двух подтверждений; иначе fail-closed. `probe.c` логирует `ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED`, далее обычный `ANALYTICS_DYNAMIC_ACTIVE`.
- `blueprint_probe` и `opaque_set_probe`: при нескольких валидных парах выбирают reference-кандидата (`0x5d8/0x140`, `0x4e0/0x588`) с логами `BLUEPRINT_LAYOUT_REFERENCE_DISAMBIGUATED`/`OPAQUE_CHAIN_REFERENCE_DISAMBIGUATED`; уникальная смещённая пара по-прежнему принимается как dynamic.
- `time_layout_probe`: в dynamic-режиме для native-менеджера с `fields==0` и валидным float-чтением reference-слот подтверждается двумя стабильными наблюдениями (`TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_PENDING` → `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED`); `TimeManager` по-прежнему требует metadata-подтверждения.
- `test_analytics_offsets.c`: добавлены проверки `analytics_choose_pair` (unique, reference-disambiguation, negative controls).

## CI

- Dev audit [49991671103](https://github.com/1Hels/ExpSystemRanks/actions/runs/49991671103) jobs `154096559040`/`154096559555` SUCCESS; security [49991671070](https://github.com/1Hels/ExpSystemRanks/actions/runs/49991671070) jobs `154096559448`/`154096559058` SUCCESS. Локально: `probe.c` `-Wall -Wextra -Werror` PASS, `test_analytics_offsets`, `test_pending_export`, `test_worker_init` PASS.
- Кандидат BT12: build [49992084597](https://github.com/1Hels/ExpSystemRanks/actions/runs/49992084597) job `154097917088` SUCCESS; audit [49992084555](https://github.com/1Hels/ExpSystemRanks/actions/runs/49992084555) jobs `154097917284`/`154097917046` SUCCESS; security [49992084712](https://github.com/1Hels/ExpSystemRanks/actions/runs/49992084712) jobs `154097917412`/`154097917758` SUCCESS. 672/0/0, 99 legacy, ownership/staging/clean rebuild PASS; marker `ESR Native Core 2.6.1 Battle Test 12`; Core SHA256 `c62c8972b43d30c36916847e582ec82f1cfeb5e8c456aa1fd174c6c995fa269b`.

## Кандидат Battle Test 12

- Ветка `candidate/2.6.1-battle-test-12`, SHA `a041320a01543cf3921da6d448d1b1b3bf474b62`.
- ZIP проверены (`verify_vortex_archive`: ASI 19/3, UE4SS 21/3; `verify_source_archive`: 304 members / 1 755 491 bytes) и опубликованы в pre-release `battle-test-12` ([страница](https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-12)); публичные URL без авторизации проверены (HTTP 200, размеры/SHA256 совпадают). Локально: `C:\\Users\\РусланПК\\Downloads\\ESR-Battle-Test-12`.
- ASI ZIP: 755 146 байт, SHA256 `16e1156bcb7988030d1d4c1b0b99cd546d8b0c84c22ed754484a893b32920796`; UE4SS ZIP: 756 181 байт, SHA256 `d3c6d8463ad02e2503637bbad805230e0cab9574f270b9f0557c376fce7fbd70`; Source ZIP: 1 000 215 байт, SHA256 `ff2f6cfc11d8e0d99739ed7588bfd8215134651c0c7532c023530fa1725ec93f`.

## Что проверить на BT12

1. Установить ASI BT12 (Steam 2.1.1), оставить пользовательские env-переменные `ESR_ALLOW_UNKNOWN_LAYOUT=1` и `ESR_FORCE_DYNAMIC_LAYOUT=1`, перезапустить Steam/Vortex и игру.
2. В логе ожидаются: `ESR Native Core 2.6.1 Battle Test 12`, `PROFILE DYNAMIC layout (experimental)`, `ANALYTICS_KILL_PAIR_COUNT=4`, `ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED`, `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_LAYOUT_REFERENCE_DISAMBIGUATED`/`BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED`, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `UI_DATA_READY`, `UI_RESULT=0`, `UI_NATIVE_OK`, `XP_STABLE_COMMIT`/`XP_COMBINED`; виджеты со званием и опытом должны заполниться.
3. После проверки снять env-переменные, чтобы вернуться к обычному known-профилю. Если снова будет hold — прислать лог; разобрать конкретный неподтверждённый probe.
4. Обычный known-профиль BT12 (без env) остаётся регрессионно тем же; dynamic для неизвестных сборок по умолчанию пока не включается до завершения этапа 4.

Баллы не меняются: 72/100, подготовка 70/75 (≈93%), стадия 4/7.


## Реальный лог BT12 Steam 2.1.1 ASI — обычный known-профиль (2026-12-17)

- Приватный лог `ExpSystemRanks.log` (396 строк, 11 784 байта, mtime 09:49:41): установленный `ESRNativeCore.dll` SHA256 `c62c8972b43d30c36916847e582ec82f1cfeb5e8c456aa1fd174c6c995fa269b` = **BT12** (`a041320`), `ESR_ADAPTER=ASI`, `PROFILE STEAM 2.1.1 layout`, `DISCOVERY_OK all addresses resolved; reference verified`.
- В логе **обычный known-профиль**, не forced dynamic: нет `PROFILE DYNAMIC layout (experimental)`, `ANALYTICS_KNOWN_REFERENCE_PINNED`, `TABLE_LAYOUT_REFERENCE_FALLBACK`; пользовательские env-переменные `ESR_ALLOW_UNKNOWN_LAYOUT`/`ESR_FORCE_DYNAMIC_LAYOUT` в системе не заданы (проверено `User`/`Machine` окружение). Это подтверждает, что forced-dynamic тест BT12 ещё не запускался; лог — регрессия known-профиля BT12.
- Known-профиль BT12 отработал штатно: discovery все сигнатуры, `LAYOUT_OBJECT_ARRAY_OK`, `LAYOUT_ABI_CLASS_BACKLINKS=128`/`REJECTS=0`/`LAYOUT_ABI_PREFLIGHT_OK`; ранние metadata reject `candidate identity changed before publish` (commit reason 31/19) при загрузке восстановились, финальный пасс `XP_MCM_DISCOVERED_AT_MS=185585843`/`METADATA_PASS_COMPLETE`; managers 1/1/1 (`validObjects=0x5B7F5`, `identified_live=1`, `DONE`); `MCM_SETTINGS_READY`, `LANGUAGE ru`, `MCM_ROWS=175→0→48`, `MCM_CURRENT=47`, `MCM_LEGACY=0`, `MCM_CLEAN_NO_LEGACY_ROWS`; `SID_ALL_18_VERIFIED`, `XP_STABLE_SAMPLE=1..3`, `XP_STABLE_COMMIT`, `XP_COMBINED` 534 (`death_penalty_total=0`, `kill_xp=71`, `core_xp=234`, `preview_tier=1`, `next_threshold=2000`, `main_quests=1`, `locations=6`, `regions=1`).
- UI: `UI_PAGE_BOUND_AT_MS=185681171`, `UI_PAGE_BOUND_DATA_READY=1`, `UI_DATA_READY`, `UI_TEXT_READY_BEFORE_ATTACH`, `UI_TEXT_REBOUND_AFTER_ATTACH`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_AT_MS=185682046`, `UI_ROW_MOUNT_DATA_READY=1`, `UI_LAYOUT_21_OK`, `UI_LAYOUT_READY_AT_MS=185683218`, `UI_RESULT=0`, `UI_NATIVE_OK`; далее многократные открытия/закрытия КПК с повторной привязкой, cause=64 нет; конец — штатная потеря контекста при выходе.
- **Итог:** BT12 known-профиль ASI Steam 2.1.1 — PASS (регрессия после ESR-073 fix не затронута); **forced-dynamic BT12 всё ещё NOT RUN**, ESR-073 остаётся открытым до лога с `PROFILE DYNAMIC layout (experimental)` и `ANALYTICS_DYNAMIC_ACTIVE`/`TABLE_LAYOUT_DYNAMIC_ACTIVE`/`UI_DATA_READY`/`XP_COMBINED`.
