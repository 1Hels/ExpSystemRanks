# BT17: GOG 2.1.0 — автоматизированная интерактивная проверка T05–T08 и активный T10/P02 (2026-12-18)

**Кандидат:** ESR 2.6.1 Battle Test 17 (`candidate/2.6.1-battle-test-17`, SHA `639ae64d6651fac6630bf805f9035a64b57438f5`, Core SHA256 `b6a7daa2bce8d3a7fe3734543f4345967e6e8a5a98c588348a6373b4804283f6`).
**Среда:** GOG 2.1.0; активный профиль 100/101 (экспериментальный `PDA-Shadow RC1` исключён владельцем); скрытый рабочий стол Windows; `S2AE` `autoLoadLastSave=true` на время теста; для T07 дополнительно `automateDeathScreen=true` (только конфиг S2AE, не ESR). GOG-сейвы и логи восстановлены после каждого прогона; Steam-сейвы не затрагивались. Сырые логи/скриншоты остаются локально в `%TEMP%\opencode\esr_gog_profile_logs` и в публичный репозиторий не включаются.

**Новый тестовый инструмент (локально, не входит в runtime/архивы):**
- временный UE4SS-мод `ESRTestDriver` с файловой очередью команд и выполнением через отражённый `KismetSystemLibrary::ExecuteConsoleCommand`; подтверждён положительным контролем собственного консольного обработчика (`PING_HANDLER_OK`);
- ввод в игру через `PostMessage` на скрытом окне: `P` (КПК, маппинг `IA_OpenPDA`), `F5` (быстрое сохранение, `IA_QuickSave`), `Esc` (пауза), стрелки/`F` (меню сохранения), подтверждено снимками `PrintWindow`;
- изменение MCM через реальную функцию `BP_MCM_Manager_C::SetModSetting` (обновляет `AllSettings`, её же читает нативный core); снимок всех 47 значений через отражение;
- сохранение: F5 после «пробуждения» ввода; ручное сохранение через паузу → «Сохранить» → «Новое сохранение». На свежем GOG-сейве до первого сохранения `Death Penalty>0` даёт штатный fail-closed `DEATH_READER_PENDING ... Slot_1 deaths=UNKNOWN` → `XP_HOLD death reader pending`; после ручного сохранения/смерти/загрузки слот читается (`DEATH_SELECTED_SLOT=1`, `DEATH_COUNT=1`, `DEATH_BINDING_READY`).

## 1. GOG 2.1.0, BT17 ASI, known-профиль

### T08 (частично): КПК/UI
Открытие/закрытие КПК через `P` (второй `P` после загрузки мира; первый может игнорироваться во время перехода):
`UI_PDA_ACTIVE_VIEW`, `UI_PDA_VIEW_OPEN_AT_MS`, `UI_AUTO_PAGE_FOUND`, `UI_AUTO_BOUND widget tree`, `UI_PAGE_BOUND_AT_MS`, `UI_PAGE_BOUND_DATA_READY=1`, `UI_PDA_ACTIVE_PAGE_BOUND`, `UI_DATA_READY`, `UI_TEXT_READY_BEFORE_ATTACH`, `UI_TEXT_REBOUND_AFTER_ATTACH`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_AT_MS`, `UI_ROW_MOUNT_DATA_READY=1`, `UI_ICON_IMPORTED_INDEX=1/9`, `UI_ICON_CUSTOM_SET=1/9`, `UI_LAYOUT_WEAPON_TARGET=515`, `UI_LAYOUT_MUTANTS_TARGET=479`, `UI_LAYOUT_21_OK`, `UI_LAYOUT_READY_AT_MS`, `UI_LAYOUT_READY_ON_MOUNT=1`, `UI_RESULT=0`, `UI_NATIVE_OK`, `UI_PDA_VIEW_CLOSED`.
Локальный снимок окна подтверждает отображение нативного КПК (вкладка «Карта»); визуальная проверка строк ESR на вкладке «Статистика», смена денег/blueprints при открытом КПК, locale, повторные загрузки, PDA Ready on/off и другие PDA-моды **не выполнялись** — это частичное, не полное T08.

### T05 (сильно): MCM, невалидные значения, восстановление
- Исходный снимок 47 настроек совпал с дефолтами (`MCM_ROWS=175`, `MCM_CURRENT=47`, `MCM_LEGACY=0`, `MCM_SETTINGS_READY`, `LANGUAGE ru`, `SETTINGS_SOURCE verified_mcm`).
- Валидное изменение `Trainee 2000→200`: `MCM_CHANGED Trainee=200`, `MCM_SETTINGS_APPLIED=1`, `MCM_RECALC_BEGIN=1`, `XP_COMBINED total_xp_candidate=236`, `preview_tier=2`, `next_threshold=3000`, `MCM_RECALC_COMMITTED=1`; UI даже при закрытом КПК: `UI_DATA_PENDING` → `UI_DATA_READY`, `UI_RESULT=0`, `UI_NATIVE_OK`.
- Невалидное `Headshot=100001` (>100000): `MCM_REJECT_VALUE Headshot=100001` (и полный дамп значений), `MCM_INVALID_SETTINGS`, `SETTINGS_SOURCE last_verified_mcm`; XP/UI остались на последнем проверенном значении (`236`, tier 2), без частичного применения.
- Восстановление `Headshot=4`, `Trainee=2000`: `MCM_ROWS=175/47/0`, `MCM_SETTINGS_READY`, `SETTINGS_SOURCE verified_mcm`, `MCM_CHANGED Trainee=2000`, `MCM_SETTINGS_APPLIED=2`, `MCM_RECALC_BEGIN=2`, `preview_tier=1`, `next_threshold=2000`, `MCM_RECALC_COMMITTED=2`, `UI_DATA_READY`/`UI_RESULT=0`/`UI_NATIVE_OK`. Снимок 47 значений совпал с исходным.
- **Persistence после перезапуска:** в фазе 1 `Trainee=200` + `F5` создали новый сейв (`CampaignsSave.sav` 11918 байт, новый `Data\*.sav` ~4.86 МБ); в фазе 2 после перезапуска и автозагрузки: `MCM_SETTINGS_READY`, `MCM_CHANGED Trainee=200`, `MCM_SETTINGS_APPLIED=1`, `MCM_RECALC_COMMITTED=1`, `preview_tier=2`, `next_threshold=3000`, `UI_DATA_READY`/`UI_RESULT=0`/`UI_NATIVE_OK`; Lua-снимок MCM: `Trainee=200`. Оригинальные 38 файлов GOG-сейвов восстановлены. Отрицательный контроль «без сохранения» ранее подтверждён владельцем/отдельным прогоном.
- Ограничения: отсутствующий/поздний MCM в изолированном профиле и live-миграция legacy-значений не проверялись в игре (host-тесты A04/A09/Q02).

### T06 (полностью для этой конфигурации): 8 уровней и 4 игровых ранга вверх и вниз
Последовательное изменение порогов через MCM (значения 200,210,215,220,225,230,235 при XP=236, затем обратное восстановление 24000→17000→12000→8000→5000→3000→2000):
- `preview_tier`: 1→2→3→4→5→6→7→8→7→6→5→4→3→2→1; `next_threshold` 2000→3000→5000→8000→12000→17000→24000→отсутствует→24000→…→2000; 14 `MCM_RECALC_COMMITTED`.
- Синхронизация рангов: 0→1→2→3 и 3→2→1→0; для каждого перехода `rank_before`, `actual_game_rank`, `target_game_rank`, `rank_command_sent=1`, `RANK_SYNC_OK`. Итоговый снимок 47 значений — дефолты.

### T07 (ключевой сценарий): штраф за смерть, смерть, reload
- На свежем сейве `Death Penalty 0→10` до первого сохранения: `MCM_CHANGED Death Penalty=10`, `MCM_RECALC_BEGIN=1`, `DEATH_READER_PENDING` (Slot_0 deaths=234, Slot_1 UNKNOWN), `XP_HOLD death reader pending` — корректный fail-closed без ложного штрафа.
- После ручного сохранения через паузу (в сейве Death Penalty=10, deaths=0), `XCommitSuicide` → экран смерти «Ещё один не вернётся из Зоны», счётчик 1 (локальный снимок); авто-продолжение S2AE загрузило последний сейв.
- После загрузки: `MCM_SETTINGS_READY`, `SETTINGS_SOURCE verified_mcm`, `DEATH_SELECTED_SLOT=1`, `DEATH_COUNT=1`, `DEATH_BINDING_READY`, `XP_COMBINED death_penalty_total=10`, `kill_xp=24`, `core_xp=116`, `total_xp_candidate=226` (236−10), `preview_tier=1`, `next_threshold=2000`, `XP_REBASE_CONFIRMED`, `MCM_RECALC_COMMITTED=1`; снимок MCM: `Death Penalty=10`. Локальный снимок подтверждает возврат в игру.
- Ограничения: не проверялись загрузка более раннего сейва, переключение копий кампаний и возврат, а также выключение штрафа после реальной смерти; это не полный T07 по матрице.

## 2. GOG 2.1.0, BT17 UE4SS, known-профиль

Лог: `ESR Native Core 2.6.1 Battle Test 17`, `ESR_ADAPTER=UE4SS`, `LAYOUT_ABI_PREFLIGHT_OK`, `PROFILE GOG 2.1 layout`, `MCM_SETTINGS_READY` (`175/47/0`), `LANGUAGE ru`, `XP_COMBINED` 236; `UE4SS.log`: `Starting Lua mod 'ExpSystemRanks'`, `Native bootstrap invoked`. Ошибок `Ref was not function`/`lua_pcall` в тестовом прогоне нет.
- **T08 (частично):** та же полная цепочка `UI_PDA_ACTIVE_VIEW` → `UI_DATA_READY` → `UI_NATIVE_21_ROW_OK` → `UI_ROW_MOUNT_DATA_READY=1` → `UI_LAYOUT_21_OK` → `UI_RESULT=0` → `UI_NATIVE_OK` → `UI_PDA_VIEW_CLOSED`.
- **T05:** валидное `Trainee=200` (`preview_tier=2`, `next_threshold=3000`, `MCM_RECALC_COMMITTED=1`) → невалидное `Headshot=100001` (`MCM_REJECT_VALUE Headshot=100001`, `MCM_INVALID_SETTINGS`, `SETTINGS_SOURCE last_verified_mcm`, XP сохранён) → восстановление (`MCM_SETTINGS_READY`, `verified_mcm`, `MCM_CHANGED Trainee=2000`, `MCM_RECALC_COMMITTED=2`, `preview_tier=1`). Persistence после перезапуска на UE4SS отдельно не повторялась.
- **T06:** полный цикл 8 уровней и 4 рангов вверх/вниз, аналогично ASI: `preview_tier` 1→…→8→…→1, 14 `MCM_RECALC_COMMITTED`, `RANK_SYNC_OK` на переходах 0→1→2→3→2→1→0; снимок 47 значений восстановлен.
- T07/T03/T04/T09 и отсутствующий MCM на UE4SS отдельно не выполнялись.

## 3. T10/P02: активное сравнение 2.4 / 2.6 / BT17 (GOG 2.1.0, hidden desktop)

**Равные условия:** один и тот же исходный GOG-сейв (38 файлов, восстановление после каждого прогона), профиль 100/101, известный layout, 170 с захвата после ~20 с прогрева; маршрут: 8 циклов `P` (открыть/закрыть КПК) и `Esc` (пауза/продолжить), одинаковые задержки. MCM-паки у 2.4, 2.6 и BT17 побайтно идентичны; заменялись только `ExpSystemRanksASI.asi`, `DCRNativeMultiASI.dll`, `ESRNativeCore.dll` (у 2.4 core отсутствует). После каждого прогона восстановлены файлы BT14 ASI (`846342...`/`d44f...`/`2e812...`), `mods.txt`, `S2AE.cfg`, сейвы; runtime-код и архивы не менялись.

| Runtime | Core / ASI / DCR (SHA256, начало) | Кадров | mean / p50 / p95 / p99 / max, мс | >25 мс / >50 мс | CPU 1-core mean (capacity) | Private bytes first→last, МБ | Working set first→last, МБ | Log bytes |
|---|---|---:|---|---:|---:|---|---|---|
| 2.4 ASI | нет core / `0a7bbfb2…` / `fbe2c34a…` | 9832 | 16.70 / 17 / 17 / 18 / 300 | 3 / 1 | 319.94% (16.00%) | 13028.3→13035.9 | 17312.2→17286.1 | legacy 2.2.3 log |
| 2.6 ASI | `132b9f9b…` / `fc7713a8…` / `8c122866…` | 9804 | 16.75 / 17 / 17 / 18 / 392 | 6 / 3 | 333.77% (16.69%) | 13265.0→13003.2 | 17478.5→17254.0 | 15803→21570 |
| BT17 ASI | `b6a7daa2…` / `d44f34fc…` / `2e812fbb…` | 9454 | 17.32 / 17 / 17 / 18 / 391 | **49 / 43** | 342.96% (17.15%) | 13322.1→13061.0 | 17495.1→17271.0 | 7162→9204 |

- **Инструмент frametime:** внешний PresentMon 2.6.1 запускался, но не смог создать ETW-сессию без прав администратора/группы Performance Log Users (`failed to start trace session: access denied`, exit 6); обход не выполнялся. Использован одинаковый для всех версий прокси: игровой поток, `LoopInGameThreadWithDelay(1)` + `os.clock()` (разрешение ~1 мс; p50/p95/p99 квантованы 1 мс). Это не заменяет внешний захват frametime для финального T10.
- **Внутренние PERF-окна ESR (4 полных окна, 240 с):** BT17 `ui_search` 2107 вызовов, mean 23.09 мс, max 3539.94 мс; `pda_job` 1 вызов 2371.25 мс; `mcm_job` 44 вызова mean 165.6 мс, max 417.2 мс. 2.6: `ui_search` 1082 вызова, mean 2.31 мс, max 423.84 мс; `pda_job` 26.55 мс; `mcm_job` 43 вызова mean 0.55 мс, max 1.57 мс. 2.4 legacy внутренних PERF-окон не пишет; в логе 2.4 на 2.1.0: `UI_TREE_NOT_READY` и повторяющиеся `RANK_PROBE_REJECT unverified tick chain`, при этом `XP_COMBINED` 236 верный — baseline 2.4 на этой сборке не полностью эквивалентен по UI/рангам.
- **Наблюдение/дефект ESR-077 (P2, Issue #29):** у BT17 на том же маршруте 49 кадров >25 мс и 43 >50 мс против 6/3 у 2.6 и 3/1 у 2.4; периодические одиночные кадры ~140–160 мс каждые ~235 кадров на переходах КПК/меню; p99 одинаков (18 мс), крашей/роста памяти нет, но это воспроизводимый регресс плавности относительно 2.6/2.4. Причина не локализована; T10/P02 не PASS, требуется профилирование/исправление либо решение владельца с порогом.
- **Ограничения P02/T10:** не выполнены 100 загрузок/смертей, активный 2ч+ прогон BT17 (есть только R2 2ч hidden-idle soak 100/101), внешний PresentMon (нужны права администратора/PLU), полный 101-модовый профиль (PDA-Shadow исключён владельцем), Steam T10 и полная матрица 4 комбинаций; пороги производительности владельцем не согласованы. 2.4/2.6 запускались только для сравнения; T10/P02 и GAME-PASS не засчитаны.

## Итог
- **Новые фактические игровые доказательства BT17 на GOG 2.1.0 (ASI и UE4SS):** T08 частично, T05 (ASI: валидные/невалидные/восстановление/перезапуск; UE4SS: валидные/невалидные/восстановление), T06 полностью для 8 уровней и 4 рангов вверх/вниз на обоих адаптерах, T07 ключевой сценарий штрафа/смерти/reload на ASI. Это не полный GAME-PASS T01–T09 (T03/T04/T09 и полнота T05/T07/T08, Steam-матрица не закрыты).
- **T10/P02:** получено равное активное сравнение 2.4/2.6/BT17 (прокси-кадры, CPU/память/лог, внутренние PERF-окна), выявлен и зарегистрирован ESR-077 (P2, Issue #29). Полный T10/P02 не закрыт; PresentMon заблокирован отсутствием прав администратора/PLU.
- **Баллы без изменений:** 72/100, подготовка 70/75 (≈93%), стадия 4/7; G01–G04/P02 остаются частичными/NOT RUN до выполнения критериев. Runtime-код, баланс, UI/MCM и архивы не изменялись.


## ?????????? (2026-12-18): ??????? PresentMon 2.6.1 ? ??????? ??????????????

???????? ??? ?????????? ?? elevated-??????; ????? UAC ??????????? ????????? ?????? PresentMon (admin=True, PID 11508), ??????? ???? ??? ??????? ? ??? ?? ?????? ???????? (GOG 2.1.0, 100/101, ???? ????, hidden, 165 ?, 8 ?????? `P`/`Esc`; *??* ?????????? ??????). ????? ???? ???????? ?????? ?????????? (`STOP_REQUESTED`/`SERVICE_EXIT`), runtime/????/????? ?????????????, `ExpSystemRanksASI_223.log` ?????? ?? ?????????. ????? CSV ???????? ????????.

| Runtime | ????? PresentMon (PID) | mean, ?? | p50, ?? | p95, ?? | p99, ?? | max, ?? | >25 ?? | >50 ?? | >100 ?? |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 2.4 ASI | 9882 (40456) | 16.671 | 16.678 | 18.323 | 19.852 | 55.482 | 17 | 1 | 0 |
| 2.6 ASI | 9855 (8156) | 16.740 | 16.644 | 18.469 | 19.977 | 323.730 | 26 | 3 | 3 |
| BT17 ASI | 9521 (23988) | 17.327 | 16.672 | 18.525 | 23.436 | 343.415 | 73 | 44 | **44** |

- ???????: `MsBetweenPresents` ?? CSV PresentMon 2.6.1 (`PresentRuntime=DXGI`, ?????????? `Stalker2-Win64-Shipping.exe`); `MsBetweenDisplayChange` ? DXGI-?????? ????. ?????????? ??????-???? ? ???? ?? ???????? ??? ????????????? ???????? (BT17 9497 ?????? mean 17.332 / max 389 ??; 2.6 9804 / 16.744 / 386; 2.4 9852 / 16.702 / 306).
- **????????????? ESR-077:** ??????? ?????? ?????????? ??????????? ????????????? ????? BT17 ~145?178 ?? ???????? ?????? ~235 ?????? (~4 ?) ?? ????????? ???/????; 44 ????? >100 ?? ?????? 3 ? 2.6 (??????? ????????? 323.7 ?? ? ???? 199/254 ??) ? 0 ? 2.4. p99 BT17 23.44 ?? ?????? 19.98/19.85; p50 ? ???? ~16.7 ??. ??? ???????????? ??????? ????????? BT17 ???????????? 2.6/2.4 ?? ?????? ????????.
- **?????? T10/P02:** ??????? frametime-?????? ???? (PresentMon ????????), ?? T10/P02 ??-???????? **?? PASS**: ???????? 100 ????????/???????, ???????? 2?+ soak BT17 (???? ?????? R2 2? hidden-idle 100/101), ?????? 101-??????? ??????? (PDA-Shadow ???????? ??????????), Steam/UE4SS T10, ???????????? ??????? ? ??????? ?? ESR-077. ????? ??? ?????????: 72/100, 70/75, ?????? 4/7.
