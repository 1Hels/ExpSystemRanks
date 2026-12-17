# ESR-072 этап 2 — экспериментальная динамическая активация layout

**Дата:** 2026-12-17
**Задача:** ESR-072, [Issue #23](https://github.com/1Hels/ExpSystemRanks/issues/23)
**Коммиты:** `abc643bc24af6584f270f09b7efaf96badaf970c` + исправление `1b8d9552037439068a86891d24b9766feb056227` (dev `dev/2.6.1-quality-audit`)
**Статус:** этапы 1–2 в источнике, host/CI проверено; этапы 3–4 открыты. Это не готовая универсальность и не разрешение на релиз.

## Что сделано

- `layout_activation.h`: сохранена прежняя `layout_activation(known)`; добавлена `layout_dynamic_activation(allow_unknown, preflight)`, требующая **одновременно** явного разрешения и успешного read-only ABI preflight. Выделена строгая проверка FName-head; ProcessEvent допускает только распознанный hook-переход с сохранённым хвостом сигнатуры.
- `engine_discovery.inc`: восстановлен явный диагностический opt-in `ESR_ALLOW_UNKNOWN_LAYOUT=1` (как в исторической Alpha 6, но теперь с усиленными проверками) и добавлен `ESR_FORCE_DYNAMIC_LAYOUT=1` для принудительного differential-теста динамического пути на известных сборках. `ed_abi_preflight` теперь hook-aware для ProcessEvent (UE4SS), FName остаётся строгим.
- `probe.c`: при неизвестном векторе и успешном `layout_dynamic_activation` активный layout получает sentinel `layout_profile=&dynamic_profile`; лог пишет `PROFILE DYNAMIC layout (experimental)` и `DISCOVERY_OK; UNKNOWN_LAYOUT experimental activation...` (или `DYNAMIC_LAYOUT forced experiment`), платформа для dynamic передаётся как AUTO (уникальный сейв или явный `DCR_platform.txt`; при неоднозначности — штабная ошибка выбора платформы). Без env-флага неизвестный layout по-прежнему завершается `UNKNOWN_LAYOUT read-only; active ESR disabled`. Известные GOG/Steam профили идут прежним путём.
- `text_lifecycle.inc`: несопоставленный с таблицей активный вектор (dynamic sentinel) проходит через живой FProperty/vtable-резолвер этапа 1 вместо требования версионного профиля.
- `quality/summarize_game_log.py`: метка `PROFILE DYNAMIC layout (experimental)` распознаётся как `Dynamic`.

## Тесты и CI

- Локально (Windows clang): `probe.c` боевая компиляция `-Wall -Wextra -Werror` PASS; `test_layout_activation`, `test_game_profiles`, `test_native_entry.py`, `test_text_lifecycle.py`, `test_worker_init.py` (добавлен сценарий динамической активации: platform_set=0, `layout_profile==&dynamic_profile`), `test_ui_set_continuity.py`, `summarize_game_log.py --self-test` — PASS.
- **Первая попытка `abc643b`:** audit [49943690303](https://github.com/1Hels/ExpSystemRanks/actions/runs/49943690303) SUCCESS, security [49943690366](https://github.com/1Hels/ExpSystemRanks/actions/runs/49943690366) jobs `153937906375` source-screen **FAIL** / `153937906764` binary-screen SUCCESS. Cppcheck нашёл реальную ошибку: preflight передавал в `native_process_hook_ready` длину 96 при маске `native_1_mask[80]`, что давало чтение за границей маски. Дефект исправлен: чтение ProcessEvent ограничено `sizeof(native_1_bytes)` и внутри `native_process_hook_ready` добавлен clamp `n<=sizeof(native_1_mask)` (защита от будущих вызовов).
- **Исправленный `1b8d955`:** audit [49944168889](https://github.com/1Hels/ExpSystemRanks/actions/runs/49944168889) jobs `153939541925`/`153939541534` SUCCESS; security [49944168933](https://github.com/1Hels/ExpSystemRanks/actions/runs/49944168933) jobs `153939541501`/`153939541870` SUCCESS. Host-тесты и статический анализ PASS.

## Ограничения и следующие шаги

- В dynamic-режиме структурные смещения таблиц/quest/map/time пока берутся из проверенной reference-схемы 2.1 и валидируются рантайм-проверками (как в экспериментальном opt-in); **этап 3** — включить динамические probes таблиц/blueprint/opaque/external/time вместо reference-only отказов и убрать зависимость от фиксированных смещений.
- **Этап 4** — реальный differential-прогон forced-dynamic против known на Steam 2.1.1 и GOG 2.1.0 (сравнение XP/ранга/UI/MCM/производительности) и только затем решение о включении dynamic по умолчанию для неизвестных сборок. До этого неизвестные версии без явного env-флага остаются read-only; BT10 остаётся текущим публичным кандидатом.
- Баллы не меняются: 72/100, подготовка 70/75 (≈93%), стадия 4/7.
