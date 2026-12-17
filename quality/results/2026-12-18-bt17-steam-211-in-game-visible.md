# BT17: Steam 2.1.1 in-game проверка (ASI и UE4SS, known и forced dynamic, 2026-12-18)

**Кандидат:** Battle Test 17 (`candidate/2.6.1-battle-test-17`, SHA `639ae64d6651fac6630bf805f9035a64b57438f5`, Core SHA256 `b6a7daa2bce8d3a7fe3734543f4345967e6e8a5a98c588348a6373b4804283f6`).
**Среда:** Steam 2.1.1, полный 101-модовый профиль Vortex, видимый запуск через Steam client (`steam.exe -applaunch 1643320`), S2AE `autoLoadLastSave=true` временно, без `ESR_ALLOW_UNKNOWN_LAYOUT`. Владелец выдал полный доступ к тестам на этом этапе; рантайм временно подменялся helper-ом `steam_bt17_manual_swap.ps1` и восстановлен после каждого прогона. Сырые логи/скриншоты остаются локально в `%TEMP%\\opencode\\esr_steam_profile_logs`, в публичный репозиторий не добавлены.

## Результаты (все 4 прогона — PASS по проверенным маркерам; UI-часть не проверялась)

| Прогон | Адаптер / профиль | Подтверждённые маркеры | XP_COMBINED |
|---|---|---|---|
| `asi-known-r6` | ASI, `PROFILE STEAM 2.1.1 layout` | BT17 core, ASI, MCM_SETTINGS_READY, LANGUAGE ru, SID_ALL_18_VERIFIED, 0 fatal-строк; игровой экран/ HUD загружен | `kill_xp=71`, `core_xp=234`, `total_xp_candidate=534`, `preview_tier=1`, `next_threshold=2000`, `main_quests=1`, `side_quests=0`, `hours=0`, `locations=6`, `hubs=0`, `regions=1` |
| `asi-forced-r5` | ASI, `PROFILE DYNAMIC layout (experimental)` | плюс `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `XP_SOURCE_FAILURE_MASK=0`; игровой экран/ HUD загружен | те же поля: 534 |
| `ue4ss-known-r1` | UE4SS, `PROFILE STEAM 2.1.1 layout` | BT17 core, `ESR_ADAPTER=UE4SS`, MCM_SETTINGS_READY, LANGUAGE ru, SID_ALL_18_VERIFIED, 0 fatal-строк; `UE4SS.log` 1540 строк: `Starting Lua mod 'ExpSystemRanks'`, `[ESR] Native bootstrap invoked`; игровой экран загружен | те же поля: 534 |
| `ue4ss-forced-r1` | UE4SS, `PROFILE DYNAMIC layout (experimental)` | плюс все пять `*_DYNAMIC_ACTIVE`, `XP_SOURCE_FAILURE_MASK=0`; `UE4SS.log` 1540 строк: `Starting Lua mod 'ExpSystemRanks'`, bootstrap invoked; игровой экран загружен | те же поля: 534 |

- **Known = forced dynamic на Steam 2.1.1:** значения `XP_COMBINED` и полей (kill/core/tier/next_threshold/quests/locations/hubs/regions) совпали (534) на обоих адаптерах; dynamic-пробы активировались только в forced-прогонах.
- **Ограничение UI:** `UI_DATA_READY`/`UI_RESULT=0`/`UI_NATIVE_OK` в логах этих прогонов отсутствуют, т.к. КПК не открывался (попытка синтетического `Tab` не открыла PDA; ESR не привязывает UI-страницу, пока PDA не создан/не открыт). Скриншоты подтверждают загрузку игрового мира/HUD, но это **не** T08/UI GAME-PASS; для UI нужен отдельный сценарий с открытием КПК (владелец/тестер или подтверждённый ввод).
- **Организационные наблюдения:** прямой запуск `Stalker2-Win64-Shipping.exe`/`Stalker2.exe` в обход Steam-клиента приводил к делегированию запуска Steam/диалогу о предыдущем крахе; валидные прогоны выполнены только через Steam client с предварительной очисткой `GameLaunchCrashFlag`, временным `autoLoadLastSave=true` и снятием стартового экрана нажатием Enter. Для forced-dynamic окружение Steam-клиента перезапускалось с `ESR_FORCE_DYNAMIC_LAYOUT=1`, после тестов Steam перезапущен с чистым окружением (все `ESR_*` в User/Machine пусты).
- **ESR-076:** полный 101-модовый профиль включает отложенный экспериментальный `PDA-Shadow RC1`; короткие Steam-прогоны прошли без краша, но 2ч full-mod soak остаётся заблокированным ESR-076 и не заявляется.

## Восстановление и проверка состояния

- Steam: core `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4` (BT14 ASI), `ExpSystemRanksASI.asi` и `SHA256SUMS_RUNTIME.txt` на месте, `ue4ss\\Mods\\mods.txt` SHA256 `0059e67f9a1fd9e2c57b9d0886c43e04ffdbbdd59a803fc74c46f5a71aeffa1b`, `S2AE.cfg` SHA256 `bb0ec92eb3fe0267d10d86f31a41abf5ecdc3013e745a16d9430ebe9d187f1af`, `ue4ss\\Mods\\ExpSystemRanks` отсутствует, backup отсутствует, `.esr_orig` отсутствуют; `ExpSystemRanks.log`/state восстановлены; процессов игры/обёртки 0; crash flag очищен; Steam client перезапущен с пустыми ESR-флагами.
- GOG не затрагивался в этой серии: core `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4`, процессов 0. Новых CrashContext за 2026-12-18 нет.
- Vortex Deploy/переключение профиля не выполнялись; helper менял только runtime-файлы Steam и восстанавливал их.

## Что это значит для приёмки

- **Issue #23 / ESR-072 stage 4:** Steam 2.1.1 BT17 in-game подтверждение для ASI/UE4SS (known + forced dynamic) получено; остаётся формальный критерий будущей неизвестной сборки (fail-closed для unknown empty quest map) — Issue #23 не закрывается автоматически без решения владельца.
- **Не GAME-PASS:** T01–T09/T10/T11 не закрыты; UI не проверялся; полный 101-модовый 2ч soak блокирует отложенный `PDA-Shadow RC1` (ESR-076); баллы без изменений: **72/100**, подготовка **70/75 (≈93%)**, стадия **4/7**.
