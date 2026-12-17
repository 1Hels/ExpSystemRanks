# ESR-072 этап 3 — динамические probes и кандидат Battle Test 11

**Дата:** 2026-12-17
**Задача:** ESR-072, [Issue #23](https://github.com/1Hels/ExpSystemRanks/issues/23)
**Коммиты (dev):** `f3818fe` → исправление `e7151e9` → `0a761b7`
**Кандидат:** Battle Test 11, ветка `candidate/2.6.1-battle-test-11`, SHA `4ecf4b46482bccf582920469646288fd75ca3f4d`
**Статус:** этап 3 реализован в источнике, dev CI зелёный; реальный differential-прогон этапа 4 ещё не выполнен. Не готовая универсальность и не разрешение на релиз.

## Что изменено

- `table_activation.h`: добавлена `esr_tables_mode_ex(known, dynamic, confirmed, ...)`; known-профиль сохраняет прежний reference fallback, dynamic-режим активирует все семь таблиц **только** при полном подтверждении и структурной валидности, без reference fallback. Прежняя `esr_tables_mode()` сохранена как обёртка для regression-тестов.
- `external_layout_policy.h`: добавлены `external_observe_ex`/`external_offset_ex`; dynamic-режим требует уникальные структурно валидные кандидаты (quest/map) и два стабильных подтверждения, не возвращает reference-смещения до активации. Known-поведение сохранено.
- `time_layout_policy.h`: добавлена `time_offset_ex`; dynamic-режим возвращает только подтверждённое активное смещение (без reference fallback).
- `probe.c`:
  - `layout_known_mode()` отличает known-профиль от experimental sentinel `&dynamic_profile`; `dynamic_profile` перенесён к глобальным объявлениям, чтобы не пересекать ownership-множество `game_profiles`.
  - `analytics_layout_probe` в dynamic-режиме не пиннит reference, а выполняет динамический поиск четырёх ядерных таблиц с подтверждением; `table_select` использует `esr_tables_mode_ex`.
  - В dynamic-режиме `opaque_set_probe` принимает подтверждённую уникальную пару artifact/anomaly (с проверкой `opaque_chain`, `opaque_rare`, пересечений ключей и `bp_live`) вместо отказа по `0x4e0/0x588`.
  - `external_layout_probe` в dynamic-режиме сканирует quest/map-кандидаты без reference-предусловия; `time_layout_probe` работает без known-only блокировки по `xp_have/hold` и логирует `TIME_LAYOUT_DYNAMIC_UNVERIFIED` при отсутствии подтверждения.
  - В `worker_body` для dynamic-режима: однократный `opaque_code_probe(base,pe)` при старте; после каждого `stats` вызываются `blueprint_probe`, `opaque_set_probe`, `external_layout_probe`, `time_layout_probe`. Известный путь не вызывает эти probes и не меняет поведение.
  - В `worker_initialize` при `ESR_FORCE_DYNAMIC_LAYOUT=1` на известной сборке сохраняется известная платформа (чтобы differential-тест не упирался в AMBIGUOUS-сейвы); для действительно неизвестной сборки платформа остаётся AUTO (уникальный сейв/явный `DCR_platform.txt`).
- Тесты: `test_table_activation.c` (known fallback + dynamic confirmed/negative), `test_external_layout_policy.c` (known + dynamic moved offsets/negative), `test_time_layout_policy.c` (known/dynamic), `test_pending_export.py` (mock-стабы для нового worker_body без изменения expected counts), `quality/audit_runtime.py` (стаб `layout_known_mode` в layout-reference fixture). Legacy-инвентарь 99 вызовов не изменён.

## CI и сохраняемые неудачные попытки

- **`f3818fe`:** security [49946166091](https://github.com/1Hels/ExpSystemRanks/actions/runs/49946166091) SUCCESS, но audit [49946166227](https://github.com/1Hels/ExpSystemRanks/actions/runs/49946166227) job `153946313757` **FAIL**: ownership gate обнаружил пересечение `game_profiles` — worker escape из-за `layout_known_mode()` и game escape в `text_lifecycle_prepare` (address-taking). Это реальное нарушение ownership-контракта; исправлено в `e7151e9` (helper использует sentinel `dynamic_profile`, а не массив `game_profiles`).
- **`e7151e9`:** audit [49946734153](https://github.com/1Hels/ExpSystemRanks/actions/runs/49946734153) jobs `153948210261`/`153948210657` SUCCESS; security [49946734043](https://github.com/1Hels/ExpSystemRanks/actions/runs/49946734043) jobs `153948207826`/`153948207022` SUCCESS.
- **`0a761b7` (финальный dev):** audit [49947395945](https://github.com/1Hels/ExpSystemRanks/actions/runs/49947395945) jobs `153950422457`/`153950421998` SUCCESS; security [49947396033](https://github.com/1Hels/ExpSystemRanks/actions/runs/49947396033) jobs `153950422262`/`153950421845` SUCCESS.
- Локально: `probe.c` `-Wall -Wextra -Werror` PASS; policy-тесты (`test_table_activation`, `test_external_layout_policy`, `test_time_layout_policy`, `test_layout_activation`, `test_game_profiles`) PASS; `test_f7`, `test_pending_export`, `test_worker_init`, `test_worker_overrun`, `test_frame_recheck`, `test_progress_commit`, `test_native_entry`, `test_text_lifecycle` PASS (локальный запуск `test_log_path` нерелевантно упал из-за переноса `__file__` в temp-раннере; CI проверяет штатно).

## Кандидат Battle Test 11

- Ветка `candidate/2.6.1-battle-test-11`, SHA `4ecf4b46482bccf582920469646288fd75ca3f4d`; marker `ESR Native Core 2.6.1 Battle Test 11`.
- CI: build [49947862599](https://github.com/1Hels/ExpSystemRanks/actions/runs/49947862599) job `153952008546` SUCCESS; audit [49947862670](https://github.com/1Hels/ExpSystemRanks/actions/runs/49947862670) jobs `153952009177`/`153952008832` SUCCESS; security [49947862626](https://github.com/1Hels/ExpSystemRanks/actions/runs/49947862626) jobs `153952009573`/`153952010123` SUCCESS. 672/0/0, 99 legacy, ownership/staging/clean rebuild PASS.
- Core SHA256 `8bd52ddbe767000052a6252bcf4bcb5cbc70c80f8370de1c66c784a266f57f90`.
- ZIP скачаны, проверены `verify_vortex_archive` (ASI 19/3, UE4SS 21/3) и `verify_source_archive` (304 members / 1 753 397 bytes); опубликованы в pre-release `battle-test-11` ([страница](https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-11)); публичные URL без авторизации проверены (HTTP 200, размеры/SHA256 совпадают). Локально: `C:\\Users\\РусланПК\\Downloads\\ESR-Battle-Test-11`.
- ASI ZIP: 754 848 байт, SHA256 `980c514c5ecac652b718493a27171e7c85d15eb8e533297a5551e0be18cfa75f`; UE4SS ZIP: 755 884 байт, SHA256 `c8017ee80ca1c57fd812dfebc397bd77b1347567f3ec369410be8a2e12abd159`; Source ZIP: 999 576 байт, SHA256 `03b5c8ef9e539aed89fdc2e61be04b4d9c9ab4d05aaef5fc55810dae5aa54ccf`.

## Как проверять (этап 4, differential)

1. **Обычный запуск BT11 без env-переменных** на Steam 2.1.1 ASI/UE4SS: должен работать как BT10 (`PROFILE STEAM 2.1.1 layout`); у UE4SS `LAYOUT_ABI_PREFLIGHT` теперь может быть `OK` — hook-aware preflight распознал штатный hook ProcessEvent.
2. **Experimental dynamic differential на Steam 2.1.1 ASI:** задать пользовательские переменные окружения `ESR_ALLOW_UNKNOWN_LAYOUT=1` и `ESR_FORCE_DYNAMIC_LAYOUT=1` (и перезапустить Vortex/игру), установить ASI BT11, запустить, открыть/закрыть КПК, изменить настройку MCM как в BT10, прислать `ExpSystemRanks.log`. Ожидаемые маркеры: `PROFILE DYNAMIC layout (experimental)`, `DISCOVERY_OK; DYNAMIC_LAYOUT forced experiment; reference ABI validated at runtime`, `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, `TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED` (или `TIME_LAYOUT_DYNAMIC_UNVERIFIED`), `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `UI_RESULT=0`/`UI_NATIVE_OK`, `XP_STABLE_COMMIT`/`XP_COMBINED`. После теста снять/обнулить env-переменные (флаг срабатывает только при точном значении `1`).
3. Если динамический путь где-то удержит XP/UI — это ожидаемый fail-closed до этапа 4; присылать лог, разбирать конкретный probe. После успешного differential на Steam 2.1.1 и GOG 2.1.0 — решение о включении dynamic по умолчанию для неизвестных сборок.

## Ограничения

- В dynamic-режиме `time_layout_probe` пока использует reference-кандидаты `0x190/0xa8`, подтверждая их метаданными; при отсутствии подтверждения XP удерживается (`TIME_LAYOUT_DYNAMIC_UNVERIFIED`), а не подменяется неверным смещением. Полное динамическое обнаружение перемещённых time-полей остаётся дальнейшей работой, если этап 4 покажет такую необходимость.
- BT10 остаётся проверенным публичным кандидатом с реальными логами Steam 2.1.1 ASI+UE4SS; BT11 — экспериментальный тестовый кандидат. Баллы не меняются: 72/100, подготовка 70/75 (≈93%), стадия 4/7.
