# ESR-077: устранение периодических фризов BT17 через кэш разметки MCM (2026-12-18)

**Связь:** ESR-077 P2, [Issue #29](https://github.com/1Hels/ExpSystemRanks/issues/29); отчёт T10/P02 [2026-12-18-bt17-gog-automated-interactive-and-t10.md](2026-12-18-bt17-gog-automated-interactive-and-t10.md).
**Статус:** исправление в источнике, dev CI PASS, кандидат **Battle Test 18** собран и проверен; игровое подтверждение на GOG 2.1.0 ASI на равном маршруте с внешним elevated PresentMon — периодические ~4-секундные фризы устранены. ESR-077 остаётся **OPEN** до выполнения полного критерия закрытия (100 загрузок/смертей, активный 2ч+ soak BT18, Steam/UE4SS T10); T10/P02 **не PASS**. Баллы не пересчитывались: 72/100, 70/75 (≈93%), стадия 4/7.

## Причина

В BT17 `mcm_execute` на каждом 4-секундном poll (`mcm_poll_next=now+4000`) заново вызывает `mcm_layout()` четыре раза; каждый вызов через `mcm_resolve()` заново ищет свойства `AllSettings`, `ModID`, `SettingID`, `IntValue` через `findprop()` и `name()` (движок FName::ToString + alloc/free) и заново читает метаданные. Дополнительно за poll выполняются четыре полных `mcm_scan` по 175 строкам с проверочными чтениями FString. В BT17 внутренние PERF-окна показывали `mcm_job` mean ~155 мс (max ~380 мс) на вызов при 4-секундном периоде; внешний PresentMon подтвердил периодические кадры ~145–178 мс каждые ~4 с (44 кадра >100 мс против 3 у 2.6 и 0 у 2.4). В 2.6 разметка не переразрешалась на каждом poll (`mcm_job` mean ~0.55 мс).

## Исправление (dev, `ExpSystemRanks_ASI_2.4/Source/mcm.inc`)

- Добавлен `McmResolveCache` и быстрый путь в `mcm_resolve`: кэшируются владелец-класс, ключ, указатели property/inner/struct и проверенные смещения/страйп/поля.
- Быстрый путь каждый раз перечитывает и сверяет метаданные кэшированного свойства/структуры/полей через `rd()` и `mcm_struct_size()`, а также `owner_size`; при любом несовпадении или ошибке чтения кэш инвалидируется и выполняется полный `findprop`-резолв (fail-closed семантика и диагностика сохранены). Диагностический режим (`diag!=0`) всегда идёт полным путём.
- Полный путь и все проверки политики/сканирования/очистки/транзакций не ослаблены. Баланс, пороги, имена полей, UI/MCM-контракт не менялись.
- `test_mcm_resolve.py` дополнен проверкой: повторный вызов с неизменными метаданными не вызывает `findprop`; изменение смещения поля вызывает проверенный fallback и полный поиск. Baseline-файл не изменялся.
- В `mcm_field` сигнатура сохраняет anchor `static int mcm_field(` и принимает `U* prop_out`; `mcm_prop_field` вынесен в отдельную функцию, используемую полным и кэшированным путём.

## Dev CI: падения и исправления тестового среза (история сохранена)

- **Первый прогон `fc27875` (CI `50242967250`):** audit job FAIL на `test_mcm_resolve.py` — `ValueError: substring not found` (anchor `static int mcm_field(` не совпал из-за `__attribute__((unused))`); каскадно пропущены legacy-тесты. `audit_runtime.py` при этом прошёл: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`; windows job SUCCESS; security screening `50242967335` SUCCESS. Исправлено возвратом anchor-сигнатуры `mcm_field` (добавлен `U* prop_out`); логика кэша не менялась.
- **Второй прогон `8b1b705` (CI `50243362716`):** audit job снова FAIL — извлечённый `candidate.c` начинался с `mcm_field`, вызывающего `mcm_prop_field`, но определение `mcm_prop_field` находилось выше среза (`call to undeclared function`); windows job SUCCESS; security screening `50243362644` SUCCESS. Исправлен anchor среза в `test_mcm_resolve.py` на `static int mcm_prop_field(`; runtime-код не менялся, baseline не тронут.
- **Третий прогон `8472264`:** ESR independent acceptance audit `50243753727` **SUCCESS** (обновлённый `test_mcm_resolve.py`: cache-hit 0 `findprop`, fallback при изменении смещения, все metadata read faults, baseline negative repro; legacy suite; `audit_runtime.py`; сборка/маркер/staging dry-run). Security screening `50243753761` **SUCCESS** (cppcheck + ClamAV screen четырёх бинарников). Build workflow skipped для audit-ветки (ожидаемо). Документация зафиксирована коммитом `68ad20d`.
- **Итог dev CI:** зелёный на `68ad20d`; это HOST/CI PASS, не заменяет игровые проверки.

## Кандидат Battle Test 18: сборка и проверка артефактов

- **Ветка/коммит:** `candidate/2.6.1-battle-test-18`, SHA `f652315b7bd826873299cbbe3196af2210c2d511`; `ESR_BUILD_STAGE "Battle Test 18"`; security-screen workflow включает candidate-ветку. Коммит отличается от dev `68ad20d` только `adapter_provenance.h` и `.github/workflows/esr-security-screen.yml`.
- **CI:** Build ESR shared core `50244101567` **SUCCESS**; ESR independent acceptance audit `50244101581` **SUCCESS**; security screening `50244101618` **SUCCESS**.
- **Скачанные артефакты CI (проверены, локальные копии в `Downloads\ESR-Battle-Test-18`):**
  - ASI ZIP — 757038 байт, SHA256 `179c9193f65d3898e530bae6ee65d67f0ab8d381cad26539878f3c6d7689efcd`; 22 member, `Stalker2/` в корне, вложенных ZIP нет; `verify_vortex_archive --edition asi` PASS (19 runtime files, 3 audited binaries).
  - UE4SS ZIP — 758072 байт, SHA256 `7afbff35e7516b66c8f51f832f4b743451f19a449f8005719d1f67a333f38b47`; 24 member, `Stalker2/` в корне; `verify_vortex_archive --edition ue4ss` PASS (21 runtime files, 3 audited binaries).
  - Source ZIP — 1002147 байт, SHA256 `e2da3fd43f19b59fb06b416078d55705ba04d2cf2a766399603e7ce6fc217133`; `verify_source_archive` PASS (304 source member).
- **Бинарники BT18:** `ESRNativeCore.dll` 294400 байт, SHA256 `9a4d1f904cf67e6bdc5977dca06ff29cdbb16ca7b0829cda7a302ca16178e455`, PE x64, содержит маркер `ESR Native Core 2.6.1 Battle Test 18` и `ESR_LOG_FILE=ExpSystemRanks.log`; `ExpSystemRanksASI.asi` SHA256 `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`; `DCRNativeMultiASI.dll` SHA256 `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`; `ESRBootstrap.dll` SHA256 `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371` — все PE x64.

## GOG 2.1.0 BT18: внешний elevated PresentMon, равный маршрут

**Условия:** GOG 2.1.0, активный профиль 100/101 (`PDA-Shadow` исключён владельцем), скрытый рабочий стол, тот же исходный GOG-сейв (38 файлов, восстановлен после прогона), `S2AE` `autoLoadLastSave=true` на время теста; 170 с захвата процесса после ~20 с прогрева, внешний PresentMon 165 с, маршрут 8 циклов `P`/`Esc` с одинаковыми задержками (тот же, что для 2.4/2.6/BT17). Заменялись только файлы runtime из ASI ZIP BT18; после прогона восстановлены BT14 ASI (`846342…`/`d44f…`/`2e812…`), `mods.txt`, `S2AE.cfg`, сейвы. Elevated-сервис PresentMon 2.6.1 запущен через UAC (`admin=True`), захват завершён с exit 0, затем остановлен (`STOP_REQUESTED`/`SERVICE_EXIT`). Сырые CSV/логи/скриншоты остаются локально и не публикуются.

**Внешний PresentMon (`MsBetweenPresents`, DXGI, `Stalker2-Win64-Shipping.exe`):**

| Runtime | Строк | mean, мс | p50, мс | p95, мс | p99, мс | max, мс | >25 мс | >50 мс | >100 мс |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2.4 ASI | 9882 | 16.671 | 16.678 | 18.323 | 19.852 | 55.482 | 17 | 1 | 0 |
| 2.6 ASI | 9855 | 16.740 | 16.644 | 18.469 | 19.977 | 323.730 | 26 | 3 | 3 |
| BT17 ASI | 9521 | 17.327 | 16.672 | 18.525 | 23.436 | 343.415 | 73 | 44 | **44** |
| **BT18 ASI** | **9855** | **16.742** | **16.658** | **18.457** | **20.187** | **325.048** | **46** | **3** | **3** |

- **BT18 vs BT17:** mean вернулся к уровню 2.6/2.4 (16.742 против 16.740/16.671; BT17 17.327), p99 20.187 против 23.436 у BT17 и 19.977/19.852 у 2.6/2.4. Кадров >100 мс и >50 мс — 3 против 44 у BT17; периодические кадры ~145–178 мс каждые ~4 с **отсутствуют**. Три кадра >100 мс у BT18 — стартовый 325.0 мс и два ранних кадра загрузки UI 235.7/225.3 мс в начале записи; у 2.6 также есть стартовый 323.7 мс и два ранних 199.1/254.4 мс. Дополнительно 43 кадра 25–50 мс у BT18 (всего >25 мс 46 против 26 у 2.6 и 73 у BT17) — p95/p99 при этом на уровне 2.6; повторяющегося >100 мс паттерна нет.
- **Внутренний игровой прокси (1 мс квантование, тот же прогон):** BT18 — 9825 кадров, mean 16.7448 / p50 17 / p95 17 / p99 18 / max 390 мс, >25/>50/>100 = 7/2/2; BT17 — 9497, 17.3315 / 17 / 17 / 18 / 389, 48/43/43; 2.6 — 9804, 16.744 / 17 / 17 / 18 / 386, 8/2/2; 2.4 — 9852, 16.702 / 17 / 17 / 18 / 306, 5/1/1. Внешний и внутренний инструменты согласуются.
- **Внутренние PERF-окна BT18 (60 с):** в первом активном окне `mcm_job` 9 вызовов total 305945 мкс, max 294833 мкс (однократный полный резолв/прогрев, не повторяется); далее 15 вызовов total 18007 мкс, max 1366 мкс и 15 вызовов total 18787 мкс, max 1830 мкс. У BT17 в трёх активных окнах `mcm_job`: 13 вызовов total 2866841 мкс max 380014; 15 вызовов total 2332691 мкс max 256501; 15 вызовов total 2098813 мкс max 157607 — то есть повторяющиеся ~150–380 мс блокировки на каждом 4-секундном poll. Снижение в устойчивых окнах BT18 — примерно в 126 раз по суммарному времени.
- **Процесс (170 с, 35 samples):** CPU 1-core mean 332.66% (BT17 334.19%, 2.6 327.78%, 2.4 323.76%; 20 логических CPU); private bytes 13309.4→13073.6 МиБ (min/max 13052.8–13353.0), working set 17411.6→17290.6 МиБ (17271.4–17420.2) — устойчивого роста нет; лог ESR 7176→9167 байт (+1991) против BT17 7162→9162 (+2000), аномального роста нет; крашей/исключений ESR нет.
- **Маркеры BT18:** `ESR Native Core 2.6.1 Battle Test 18`, `ESR_ADAPTER=ASI`, `PROFILE GOG 2.1 layout`, `MCM_SETTINGS_READY`, `MCM_CLEAN_NO_LEGACY_ROWS`, `XP_COMBINED` 236, `LAYOUT_ABI_CLASS_REJECTS=0`, UI-сессия КПК `UI_PDA_ACTIVE_VIEW`/`UI_RESULT=0`/`UI_NATIVE_OK`/`UI_PDA_VIEW_CLOSED`; в `UE4SS.log` ошибок Lua нет. Ожидаемые информационные `METADATA_PASS_REJECT` не являются ошибками ESR.

## GOG 2.1.0 BT18: функциональная проверка ASI и UE4SS

**ASI (`bt18-asi-t05-t08`):**
- **T08 (частично):** полная цепочка `UI_PDA_ACTIVE_VIEW` → `UI_DATA_READY` → `UI_NATIVE_21_ROW_OK` → `UI_ROW_MOUNT_DATA_READY=1` → `UI_LAYOUT_21_OK` → `UI_RESULT=0` → `UI_NATIVE_OK` → `UI_PDA_VIEW_CLOSED`; `LAYOUT_ABI_CLASS_REJECTS=0`, `MCM_ROWS=175`, `MCM_CURRENT=47`, `MCM_LEGACY=0`, `LANGUAGE ru`, `SETTINGS_SOURCE verified_mcm`.
- **T05 (валидное/невалидное/восстановление):** `Trainee 2000→200` → `MCM_CHANGED Trainee=200`, `preview_tier=2`, `next_threshold=3000`, `MCM_RECALC_COMMITTED=1`; невалидное `Headshot=100001` → `MCM_REJECT_VALUE Headshot=100001`, `MCM_INVALID_SETTINGS`, `SETTINGS_SOURCE last_verified_mcm`, значение `Trainee` осталось 200 (частичного применения нет); восстановление `Headshot=4`, `Trainee=2000` → `MCM_SETTINGS_READY`, `SETTINGS_SOURCE verified_mcm`, `MCM_CHANGED Trainee=2000`, `preview_tier=1`, `next_threshold=2000`. Lua-снимок 47 настроек до и после восстановления совпал (оба `n=47`). Persistence после перезапуска на BT18 отдельно не повторялась (остаётся доказательство BT17 ASI; изменение BT18 — только кэш разметки MCM и stage-маркер).
- **T06 (8 уровней и 4 ранга вверх/вниз):** после восстановления пороги 200,210,215,220,225,230,235 при XP=236 дали `preview_tier` 2→3→4→5→6→7→8, затем обратное восстановление 24000→17000→12000→8000→5000→3000→2000 дало 7→6→5→4→3→2→1; всего 16 `MCM_RECALC_COMMITTED` (валидное изменение + восстановление + 14 tier-переходов), 6 `RANK_SYNC_OK` для переходов рангов 0→1→2→3→2→1→0; итоговый снимок 47 значений — дефолты. Ошибок/исключений ESR нет, Lua-ошибок нет.

**UE4SS (`bt18-ue4ss-t05-t08`):**
- `ESR Native Core 2.6.1 Battle Test 18`, `ESR_ADAPTER=UE4SS`, `LAYOUT_ABI_PREFLIGHT_OK`, `PROFILE GOG 2.1 layout`, `MCM_SETTINGS_READY` (175/47/0), `LANGUAGE ru`, `XP_COMBINED` 236; `UE4SS.log` содержит `Starting Lua mod 'ExpSystemRanks'` и `Native bootstrap invoked`, ошибок `Ref was not function`/`lua_pcall` нет.
- **T08 (частично):** та же полная цепочка `UI_PDA_ACTIVE_VIEW` → `UI_DATA_READY` → `UI_NATIVE_21_ROW_OK` → `UI_ROW_MOUNT_DATA_READY=1` → `UI_LAYOUT_21_OK` → `UI_RESULT=0` → `UI_NATIVE_OK` → `UI_PDA_VIEW_CLOSED`.
- **T05:** `Trainee=200` (`preview_tier=2`, `next_threshold=3000`, `MCM_RECALC_COMMITTED=1`) → `Headshot=100001` (`MCM_REJECT_VALUE Headshot=100001`, `MCM_INVALID_SETTINGS`, `SETTINGS_SOURCE last_verified_mcm`, значение Trainee сохранено) → восстановление (`MCM_SETTINGS_READY`, `verified_mcm`, `MCM_CHANGED Trainee=2000`, `preview_tier=1`, `next_threshold=2000`); снимки 47 значений до/после совпали.
- **T06:** полный цикл 8 уровней 1→2→…→8→…→1 и 4 рангов 0→1→2→3→2→1→0, 16 `MCM_RECALC_COMMITTED`, 6 `RANK_SYNC_OK`, итоговый снимок 47 значений — дефолты.
- T07/T03/T04/T09 и persistence на BT18 отдельно не повторялись; Steam-матрица BT18 не запускалась.

## Закрытие, ограничения и следующие шаги

- **ESR-077:** исправление подтверждено в исходниках, dev CI, CI-сборке BT18, на GOG 2.1.0 ASI с внешним PresentMon (периодические фризы устранены, CPU/память/лог без регрессии) и функционально на ASI/UE4SS. Для закрытия по критерию Issue #29 остаются: 100 загрузок/смертей, активный 2ч+ soak BT18, Steam/UE4SS T10 и полный 101-модовый профиль (последний исключён владельцем); до этого ESR-077 OPEN P2, T10/P02 не PASS.
- **GAME-PASS:** BT18 проверен в объёме T08 partial / T05 (без повторного persistence) / T06 / ключевых marker/clean/XP проверок на GOG ASI и UE4SS; полный GAME-PASS T01–T09 и Steam-матрица остаются открытыми. BT18 — тестовый pre-release кандидат (`test candidate, not final release`), не стабильный релиз; публикация/рекомендация для дальнейшего тестирования возможна только с явной пометкой и без заявления о полном GAME-PASS.
- **Баллы:** без изменений — 72/100, подготовка 70/75 (≈93%), стадия 4/7. Runtime-код после `f652315b` не менялся; GOG восстановлен на BT14, 38 сейвов, driver/backup удалены, elevated PresentMon остановлен; Steam-сейвы не затрагивались.

## Публикация pre-release `battle-test-18` и обновление Issue (2026-12-18)

- **Release:** https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-18 — `prerelease=True`, `draft=False`, название явно содержит `test candidate, not final release`; тег указывает на `f652315b7bd826873299cbbe3196af2210c2d511`. Существующие release/tag не перезаписывались.
- **Assets (все проверены по публичному URL без авторизации: HTTP 200, размер и SHA256 совпадают с CI/локальными):**
  - `ExpSystemRanks.ASI.2.6.1.Battle.Test.18.zip` — 757038 байт, SHA256 `179c9193f65d3898e530bae6ee65d67f0ab8d381cad26539878f3c6d7689efcd`.
  - `ExpSystemRanks.UE4SS.2.6.1.Battle.Test.18.zip` — 758072 байт, SHA256 `7afbff35e7516b66c8f51f832f4b743451f19a449f8005719d1f67a333f38b47`.
  - `ExpSystemRanks.2.6.1.Battle.Test.18.Source.zip` — 1002147 байт, SHA256 `e2da3fd43f19b59fb06b416078d55705ba04d2cf2a766399603e7ce6fc217133`.
- **Локальные копии:** `C:\Users\РусланПК\Downloads\ESR-Battle-Test-18\` — три проверенных ZIP с теми же SHA256 и `.url`-ярлыки на Release-ссылки, страницу релиза и CI run `50244101567`.
- **GitHub Issues:** обновлены [Issue #29 (ESR-077)](https://github.com/1Hels/ExpSystemRanks/issues/29#issuecomment-7833515008) и [Issue #23 (ESR-072)](https://github.com/1Hels/ExpSystemRanks/issues/23#issuecomment-7833515271) с результатами BT18 и ограничениями; статус ESR-077 остаётся **OPEN P2**, T10/P02 не PASS.
- **Статус:** BT18 — тестовый pre-release кандидат, не стабильный релиз; полный GAME-PASS/T10 и явное одобрение владельца для stable release не получены. Баллы без изменений: 72/100, подготовка 70/75 (≈93%), стадия 4/7. Доказательства BT18 зафиксированы на dev `98ceee390d70315ff9f4e8c0e7adbe7acd646262`; release-коммит тега — `f652315b7bd826873299cbbe3196af2210c2d511`.
