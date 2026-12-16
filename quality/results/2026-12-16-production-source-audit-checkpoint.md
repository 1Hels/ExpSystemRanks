# 2026-12-16 — завершение исходного аудита доступных production-путей

## Состояние на начало итерации

- Ветка: `dev/2.6.1-quality-audit`.
- HEAD: `efbe889f0ceb91d5d1bacdf165472320f74f6245` (`T05: record ESR-006/007 Blueprint route and historical Lua replay evidence`).
- Рабочее дерево чистое; HEAD совпадает с `origin/dev/2.6.1-quality-audit`.
- `efbe889` изменяет только `quality/` (5 файлов, +80 строк). Последняя проверенная исходная/тестовая ревизия остаётся `3b3851da0f8fe8fa40c726dee4cfbd8768051d04`, CI run #184 `49672877609`, audit `153001400689`, Windows `153001401554`: 672 PASS / 0 FAIL / 0 ERROR, 99 legacy, 80 historical Lua, четыре бинарника побайтно воспроизведены.
- Новый CI для документарного HEAD не запускался: исходный код, тесты и инвентарь не менялись, повтор неизменного зелёного прогона не даёт нового результата.

## Задача и критерий

- ID: завершение доступной предыгровой ревизии production-путей (A02/A03/A04/A06/A09, Q01–Q04).
- Ожидаемое поведение: найти конкретный воспроизводимый офлайн-дефект либо подтвердить, что оставшиеся доступные пути не содержат нового подтверждённого дефекта.
- Допустимые изменения: только `quality/`-документация, если дефект не подтверждён. Игровой код, баланс, пороги, MCM-политика и интерфейс не меняются.
- Критерий: полное чтение оставшихся production-файлов, проверка конкретных гипотез, отсутствие необоснованных PASS и отсутствие нового runtime-кандидата при незакрытых внешних блокерах.

## Фактически проверено в этой итерации

- `probe.c`: оставшиеся диапазоны 160–499, 500–664, 660–769, 770–959, 959–967. Проверены startup/worker, `state_path_init`/`export_state`, `progression`, `stats`, `frame_recheck`, `manager_scan`/`scan`, `analytics_layout_probe`, `table_select`, `blueprint_probe`, `opaque_set_probe`, `external_layout_probe`, `worker_overrun_sample`, `ESR_StartWithEdition` и завершение worker.
- `ui.inc`: диапазоны 380–560, включая `layout_find`, `layout_read_override`/`layout_write_override`, `layout_identity_retired`, `layout_restore_slot`/`layout_restore_all`, `layout_apply`, `ui_execute`, `icon_import`/`icon_set`/`icon_apply`, `ui_language`.
- `mcm.inc` полностью (1–287): resolver, scan, legacy-safety, clone/compact/verify, transaction/rollback/release, cleaner, scheduled poll, execute/report.
- `metadata_scan.inc` полностью: staged scan, class cache, final header validation, publication.
- `reflection.inc` начало (1–17) совместно с ранее прочитанным остальным файлом; `game_profiles.h`, `platform_profile.h`, `adapter_provenance.h`.
- `named_catalog.inc`: структура и существующая проверка 1470 отсортированных записей и FNV `0x8454a7f2`; ручное чтение всех имён не требуется, таблица уже проверяется исполняемым тестом.
- `locale_table.inc`: 18 языковых таблиц и `locale_choose`/`locale_label_eq`; `EmbeddedOozC.cpp` (границы буферов и возврат результата).
- Малые policy-заголовки: `blueprint_policy.h`, `table_activation.h`, `partial_layout_policy.h`, `opaque_chain_policy.h`, `external_layout_policy.h`, `analytics_layout_policy.h`, `analytics_probe_schedule.h`, `ui_layout_policy.h`, `ui_policy.h`, `steam_tick_policy.h`, `descriptor_policy.h`, `schema_field_policy.h`, `mcm_policy.inc`, `rank_policy.inc`, `xp_gate.inc`, `parameter_guard.inc`, `native_entry.inc`, `text_abi.h`.
- Ранее в этом же аудите полностью проверены `game_log.inc`, `dispatch.inc`, `dispatch_recovery.h`, `rank_retry_policy.h`, `settings_status.h`, `tick_slot_policy.h`, `asi_loader.c`, `ue4ss_loader.c`, `bootstrap_log.h`, `adapter_state.inc`, `text_storage.inc`, `text_lifecycle.inc`, `perf_runtime.inc`, `perf_policy.h`, `load_schedule.h`, `recovery_schedule.h`, `rebind_schedule.h`, `recalc_schedule.h`, `engine_discovery.inc`, `death_reader.c`, `death_policy.inc`, `save_platform_policy.h`.

## Результат ревизии

- Новый воспроизводимый офлайн-дефект не подтверждён. Конкретной гипотезы, для которой можно было бы показать fail-before на старом коде и pass-after на исправленном, в этой итерации не возникло.
- Проверены и не признаны дефектами:
  - `manager_header_valid`/`metadata_scan` extent-проверки: `nc<=mc<=1024`, `(U)nc*65536>=num`, проверка финального заголовка перед публикацией; индексы чанков ограничены.
  - `valid_binding`/`object_registry_header`: полный повтор identity, chunk, serial, class, index, size и exclusion flags; `idx<num`, `idx/65536<nc`.
  - `mcm_header`/`mcm_string`/`mcm_scan`: границы `num/cap/data`, длина и терминатор FString, повторное чтение заголовка, отсутствие частичной публикации.
  - `mcm_tx_apply`/`mcm_rollback`/`mcm_tx_release`: повторная проверка владельцев и target identity; rollback без lease-гейта; при неуверенном освобождении — quarantine, а не повторное разрушение.
  - `layout_read_override`/`layout_write_override`/`layout_restore_slot`: проверка метаданных bool-свойства, перекрытий полей, повторное чтение до/после записи, сохранение внешнего изменения.
  - `icon_set`: static ABI-проверки (Texture offset 0/size 8, bMatchSize offset 8/size 1, 16-байтные zeroed args, tint) и host-тесты `icon_import`/`ui_call`/`icon_image` с отрицательными контролями; остаточный live-ABI риск отмечен как game-only.
  - `named_catalog`/`locale_table`: сортированность, FNV и языковые таблицы уже покрыты существующими тестами; новых расхождений не найдено.

## Нерешённое, но не подтверждённое как дефект

- `mcm.inc:243`: ранний возврат `mcm_cleaner` при `mcm_clean_done&&!live.old` доверяет кэшированным заголовкам `PendingSettings`/`Save`-массивов. Если бы легаси-строка появилась в одном из этих массивов при том же `num`/`cap`/`data` (in-place замена), кэш не инвалидировался бы. Достижимая production-последовательность не продемонстрирована: легаси-ID приходят из старого состояния сохранения до/во время загрузки, меняют `old`/размер и обрабатываются; текущее ядро легаси-ID не добавляет. Запись оставлена как неподтверждённый край, без изменения кода и без теста «на всякий случай».
- `death_reader.c`: отсутствие `fail()` при отдельных отказах `cp`/`parent`/`select_save` может оставить старую диагностику; низкая достижимость, новый дефект не подтверждён.
- `layout_identity_retired`/`valid_binding`: дополнительные чтения повышают стоимость UI/registry-проверок; фактический frametime и поведение в игре не измерялись.
- Реальные UE ABI/сигнатуры `metadata_scan`, `engine_discovery`, `icon_set`, MCM virtual slots и FText остаются непроверенными офлайн; синтетические host-тесты не являются доказательством ABI.

## Ограничения и блокеры

- A07/D01: нет оригинального полного лога Steam 2.1.0 / ESR 2.6 (551 XP) или эквивалентного воспроизведения.
- A08/D02: нет авторитетных сведений о текущем игроке/кампании.
- D03: не подтверждены права распространения NativeDeathReader/OOZ; D04: нет независимой экспертизы безопасности.
- Q05/D05: зависят от допуска и точного кандидата. G01–G05, P02, R01/R02 — NOT RUN.
- ESR-059 (Steam build 27328483) не подтверждён; ESR-006/007/037 открыты до игровых проверок; ESR-058 HOST-PASS, но не CLOSED.

## Дополнение: Windows-хост и остаточные файлы

- Дополнительно прочитаны без изменения кода: `dispatch_ticket.h`, `dispatch_schedule.h`, `analytics_leaf.h`, `analytics_xref.h`, `opaque_code_policy.h`, `opaque_semantic_policy.h`, `death_api.h`, `layout_activation.h`, `time_layout_policy.h`, `win_support.s`, `main.lua`, `build.sh`, `run_tests.sh`, `run_save_audit.sh`, `make_icons.py`, `package_alpha5.sh`. Новый подтверждённый дефект не найден; `win_support.s` (`__chkstk`) и ticket/dispatch-политики соответствуют использованию, сборочные скрипты не создают артефакт в этой итерации.
- Повторно прочитаны `audit_runtime.py`, `audit_coverage.py`, `audit_legacy_coverage.py`, `audit_ownership.py`, `audit_static.py`, `audit_lua_history.py`, `audit_mcm_asset.py`, `verify_vortex_archive.py`, `verify_source_archive.py`, `summarize_game_log.py`, `summarize_perf_log.py`. Текущий exit condition `audit_runtime.py` требует точного инвентаря кейсов; отрицательные контроли покрытия остаются в силе.
- На Windows-хосте (Python 3.15.0, HEAD `4f978af76efcd2a795bf00a585f48b95e5c0e9f9`, последняя проверенная исходная/тестовая ревизия `3b3851d`): `verify_vortex_archive.py --self-test` PASS; `summarize_game_log.py --self-test` PASS; `summarize_perf_log.py --self-test` PASS; `verify_source_archive.py --self-test --commit HEAD` PASS; `audit_mcm_asset.py` PASS (94 регистрации, 47 маршрутов, 3 отрицательных контроля, 24 blob-идентичности). Это проверка инструментов и статических данных, не игра и не UE ABI.
- `verify_source_archive.py` на `4f978af`: 303 ожидаемых файла, 1 713 452 байта; скачанный source ZIP — NOT RUN. Исторические 302/1 690 906 байт относились к `0a87a7b`; рост объясняется последующими отслеживаемыми исходными файлами, не дефект.
- `package_alpha5.sh` и release workflow на ветке аудита не запускались; упаковка по-прежнему запрещена. Windows-проверки не запускали CI (изменён только `quality/`), не создавали runtime-артефакт и не меняли баллы.

## Итог

- Игровой код, тесты, баланс, пороги, MCM, локализация и PDA не менялись.
- Новый runtime-кандидат, Vortex-архив или публичный релиз не создавались.
- Новых баллов нет: 68/100 общего плана, 66/75 (88%) до боевого теста, стадия 4/7 (3/7 этапов завершено).
- Следующая доступная работа требует внешних данных A07/A08/D01–D04 либо нового конкретного воспроизводимого дефекта. Повтор неизменного CI и искусственные проверки без гипотезы не добавлять.
- Рекомендуемый уровень размышлений для следующего запроса: высокий.
