# ESR-077: устранение периодических фризов BT17 через кэш разметки MCM (2026-12-18)

**Связь:** ESR-077 P2, [Issue #29](https://github.com/1Hels/ExpSystemRanks/issues/29); отчёт T10/P02 [2026-12-18-bt17-gog-automated-interactive-and-t10.md](2026-12-18-bt17-gog-automated-interactive-and-t10.md). **Статус:** FIXED-SOURCE / локальный игровой PASS; полный CI, BT18 и закрытие T10/P02 впереди. Баллы не пересчитывались.

## Причина

В BT17 `mcm_execute` на каждом 4-секундном poll (`mcm_poll_next=now+4000`) заново вызывает `mcm_layout()` четыре раза; каждый вызов через `mcm_resolve()` заново ищет свойства `AllSettings`, `ModID`, `SettingID`, `IntValue` через `findprop()` и `name()` (движок FName::ToString + alloc/free) и заново читает метаданные. Дополнительно за poll выполняются четыре полных `mcm_scan` по 175 строкам с проверочными чтениями FString. В BT17 внутренние PERF-окна показывали `mcm_job` mean ~155 мс (max ~380 мс) на вызов при 4-секундном периоде; внешний PresentMon подтвердил периодические кадры ~145–178 мс каждые ~4 с (44 кадра >100 мс против 3 у 2.6 и 0 у 2.4). В 2.6 разметка не переразрешалась на каждом poll (`mcm_job` mean ~0.55 мс).

## Исправление (dev, `ExpSystemRanks_ASI_2.4/Source/mcm.inc`)

- Добавлен `McmResolveCache` и быстрый путь в `mcm_resolve`: кэшируются владелец-класс, ключ, указатели property/inner/struct и проверенные смещения/страйп/поля.
- Быстрый путь каждый раз перечитывает и сверяет метаданные кэшированного свойства/структуры/полей через `rd()` и `mcm_struct_size()`, а также `owner_size`; при любом несовпадении или ошибке чтения кэш инвалидируется и выполняется полный `findprop`-резолв (fail-closed семантика и диагностика сохранены). Диагностический режим (`diag!=0`) всегда идёт полным путём.
- Полный путь и все проверки политики/сканирования/очистки/транзакций не ослаблены. Баланс, пороги, имена полей, UI/MCM-контракт не менялись.
- `test_mcm_resolve.py` дополнен проверкой: повторный вызов с неизменными метаданными не вызывает `findprop`; изменение смещения поля вызывает проверенный fallback и полный поиск. Baseline-файл не изменялся.

## Локальная проверка в игре (диагностическая сборка, не для распространения)

Локальная сборка staged core с тем же исходником (clang 19.1.0 + MSVC link, stage `audit`, SHA256 `516f73e23363750ef828842457c50a681ba2283fdc34d7de4330c8a47efbfca9`), временно установлена в GOG 2.1.0 (100/101 профиль, один сейв) на тот же 170-секундный маршрут 8 циклов `P`/`Esc`; после прогона восстановлена BT14 ASI core. Логи/сейвы/S2AE/mods восстановлены.

- **Кадровый прокси:** 9804 кадра, mean 16.7413 мс, p50/p95/p99 = 17/17/18 мс, max 355 мс; >25 мс = 10, >50 мс = 2, >100 мс = 2 (включая стартовый 309 мс и 355 мс на первом открытии КПК/UI). До исправления BT17: 9497 кадров, mean 17.3315, p99 18, max 389; 49/>25 мс, 43/>50 мс, 44/>100 мс. Периодические ~150 мс фризы каждые ~4 с исчезли; профиль сопоставим с 2.6 (mean 16.744, 10/2/0–3 стартовых) и 2.4.
- **Внутренние PERF-окна (60 с):** после стартового окна `mcm_job` 15 вызовов total 21.0 мс max 2.07 мс; 14 вызовов total 17.4 мс max 1.43 мс (BT17: 2.34–2.87 с суммарно, max 380 мс на вызов). Стартовое окно содержит однократный полный резолв/первичную очистку (~275 мс), не повторяется в рабочем маршруте.
- `MCM_SETTINGS_READY`, `MCM_CLEAN_NO_LEGACY_ROWS`, `XP_COMBINED` 236 присутствуют; исключений/ошибок ESR нет.

## Ограничения и следующие шаги

- Host-тесты и полный CI на ревизии с исправлением ещё не выполнены в этом сеансе (локальный clang/lld-link и sanitizer-runtime отсутствуют; запуск через GitHub Actions). После зелёного dev CI собрать кандидат **Battle Test 18** (stage `"Battle Test 18"`), повторить точный GOG-прогон с CI-ядром и внешним elevated PresentMon, проверить MCM/T05 и ASI/UE4SS, обновить отчёт и предрелиз. До этого ESR-077 остаётся OPEN; T10/P02 не PASS.
- Полный T10/P02 (100 загрузок/смертей, активный 2ч+ soak BT17/BT18, 101-профиль без PDA-Shadow, Steam/UE4SS) и полный GAME-PASS остаются незакрытыми; баллы не менялись: 72/100, 70/75, стадия 4/7.


## ?????? CI-?????? (dev `fc27875`) ? FAIL ? ??????????? ????????? ?????

- GitHub Actions run `50242967250` (push `fc278752ae45d8e9271d350b7cd2195cb591e46b`): audit job `154959720738` ? ??? ?Existing regression suite? FAIL; `test_mcm_resolve.py` ?????? 8: `ValueError: substring not found` ? ???? ????????? ???? ?? ??????? ????? `static int mcm_field(`, ? ? ?????? ???????? ??????????? ??????? ???? ????????? ? `__attribute__((unused))`. ???????? ?? ??????????? legacy-????? ? ????????? (`missing`: test_death_parser, test_mcm_legacy_baseline, test_mcm_release.py, test_mcm_save_array.py, test_mcm_transaction, test_mcm_tx_target.py). `audit_runtime.py` ??? ???? ??????: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`. Windows job `154959721075` SUCCESS; security screening run `50242967335` SUCCESS.
- ???????????: ????????? `mcm_field` ?????????? ? ??????? anchor-???? `static int mcm_field(` (????????? `U* prop_out` ? ????? ?? ??????? ???????; ????????? ???? ?? ????????). ????????? ?????? CI ???????.


## ?????? CI-?????? (dev `8b1b705`) ? FAIL ????????? ????? ? ???????????

- GitHub Actions run `50243362716` (push `8b1b705b5b77e90b38e919a09a973f0e25ae4c70`): audit job `154960999529` ? ??? ?Existing regression suite? ????? FAIL; `test_mcm_resolve.py`: ??????????? `candidate.c` ????????? ? `static int mcm_field(`, ??????? ???????? `mcm_prop_field`, ?? ??????????? `mcm_prop_field` ????????? ???? ????? ? `call to undeclared function 'mcm_prop_field'`; `windows-perf-capture` SUCCESS; security screening run `50243362644` SUCCESS.
- ???????????: `test_mcm_resolve.py` ?????? ????????? ???? ??????? ? `static int mcm_prop_field(` (??????? `mcm_field`, `mcm_struct_size`, ??? ? `mcm_resolve`) ?? `static int mcm_layout(`. ???????? runtime-??? `mcm.inc` ?? ??????? ???????????? `8b1b705`; baseline-???? ?? ??????. ????????? CI ???????.
