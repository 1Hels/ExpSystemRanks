# ESR-072 этап 4 — GOG 2.1.0 ASI/UE4SS forced dynamic на полном наборе модов (фоновый запуск)

**Дата:** 2026-12-17
**Статус:** GOG-дифференциал на штатном профиле Vortex со всеми модами (101 мод) получен в фоне без перехвата экрана/фокуса. Баллы без изменений: 72/100, подготовка 70/75 (≈93%), стадия 4/7. GAME-PASS/релиз не присвоены.

## Условия и метод

- Владелец переключил Vortex на GOG-профиль `gNidzr_B2` с тем же набором модов, что и Steam; фактическая установка GOG — `D:\Program Files (x86)\STALKER 2 Heart of Chornobyl`, в ней Vortex развернул BT14 ASI (`ExpSystemRanks ASI 2.6.1 Battle Test 14`) и все остальные моды.
- Запуск выполнялся на **отдельном скрытом рабочем столе Windows** (`CreateDesktop` + `CreateProcess` с `lpDesktop`, видимое на скрытом рабочем столе окно без активации на рабочем столе владельца). Проверено: `GetForegroundWindow`/заголовок активного окна владельца не изменились; игра не переходила на передний план. Это устраняет перехват экрана.
- Для автоматической загрузки сейва без UI-ввода временно включался `S2AE.cfg: autoLoadLastSave=true`; после каждого прогона исходные `S2AE.cfg`, `ExpSystemRanks.log`, `ExpSystemRanks_State.txt` и crash-marker восстанавливались побайтно/по состоянию. Оригинальный лог владельца сохранён, тестовые логи — в приватном временном хранилище, в публичный репозиторий не публикуются.
- Пользовательские GOG-сейвы не заменялись и не удалялись; игра автоматически загружала последний существующий сейв. После тестов GOG-файлы ESR возвращены к развёрнутому Vortex BT14 ASI, временный backup удалён, проверено совпадение SHA256.

## Результаты

### 1. GOG 2.1.0 ASI, known-профиль, все моды (контроль)

- Лог владельца (запуск 14:50–14:52): `Battle Test 14`, `ESR_ADAPTER=ASI`, `PROFILE GOG 2.1 layout`, `MCM_ROWS=291`/`MCM_CURRENT=47`/`MCM_LEGACY=0`, `MCM_SETTINGS_READY`, `LANGUAGE ru`, `SID_ALL_18_VERIFIED`, `XP_STABLE_COMMIT`/`XP_COMBINED` **26691** (`death_penalty_total=0`, `kill_xp=6612`, `core_xp=18767`, `preview_tier=8`, `main_quests=10`, `side_quests=81`, `hours=52`, `locations=101`, `hubs=9`, `regions=15`), `UI_DATA_READY`/`UI_NATIVE_OK`.
- Наш фоновый hidden-desktop контрольный прогон BT14 ASI known: 75 с, те же `PROFILE GOG 2.1 layout`, `MCM_SETTINGS_READY` (291/47/0, `MCM_CLEAN_NO_LEGACY_ROWS`), `LANGUAGE ru`, `XP_COMBINED` **26691**; активное окно владельца не изменилось.

### 2. GOG 2.1.0 ASI, forced dynamic, BT14, все моды — PASS

- Фоновый hidden-desktop запуск с `ESR_ALLOW_UNKNOWN_LAYOUT=1` + `ESR_FORCE_DYNAMIC_LAYOUT=1` (BT14 требует явный opt-in), 90 с:
  - `PROFILE DYNAMIC layout (experimental)`;
  - `ANALYTICS_LAYOUT_REFERENCE_MATCH` → `ANALYTICS_DYNAMIC_ACTIVE` (kill-pair total=1316, unique);
  - `BLUEPRINT_PAIR acquired=0x5d8 catalog=0x140 found=33 total=77` → `BLUEPRINT_DYNAMIC_ACTIVE`;
  - `OPAQUE_CHAIN_PAIRS=1`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE` (artifact 0x4e0/anomaly 0x588/blueprint 0x5d8);
  - `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE` (quest 0x398/map 0x180);
  - `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED` + `TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED`;
  - `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `SID_ANCHORS_DYNAMIC_OK`, `SID_ALL_18_VERIFIED`, `XP_SOURCE_FAILURE_MASK=0`;
  - `XP_STABLE_COMMIT`/`XP_COMBINED` **26691** — идентично known-профилю GOG; `MCM_SETTINGS_READY`/291/47/0, `LANGUAGE ru`.
- КПК в фоновом прогоне не открывалась (UI-заполнение known-профиля подтверждено логом владельца с `UI_DATA_READY`/`UI_NATIVE_OK`). Активное окно владельца не изменилось; после прогона файлы/log/cfg/state восстановлены.

### 3. GOG 2.1.0 UE4SS, forced dynamic, BT15, все моды — PASS

- Временно (с сохранением hardlink-бэкапа и полным восстановлением) ESR-файлы GOG заменены на BT15 UE4SS (`ESRNativeCore.dll` SHA256 `daf3016536cb19b209002ef72635688a33845ba8408ad58f3b8b0a2a2213b8db`, `ESRBootstrap.dll`, `main.lua`, `enabled.txt`, запись `ExpSystemRanks : 1` в `mods.txt`; ASI-bootstrap убран). Остальные 100+ модов Vortex не изменялись.
- Запуск фоновый hidden-desktop с **только** `ESR_FORCE_DYNAMIC_LAYOUT=1` (без `ESR_ALLOW_UNKNOWN_LAYOUT`, проверена новая default-dynamic активация BT15), 85 с; UE4SS.log подтверждает `Starting Lua mod 'ExpSystemRanks'` и `Native bootstrap invoked`.
- Лог 330 строк: `ESR Native Core 2.6.1 Battle Test 15`, `ESR_ADAPTER=UE4SS`, `LAYOUT_ABI_PREFLIGHT_OK` (hook-aware), `PROFILE DYNAMIC layout (experimental)`; те же активные dynamic probes (`ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_DYNAMIC_ACTIVE` 33/77, `OPAQUE_CHAIN_DYNAMIC_ACTIVE` pair=1, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, time confirmed, `TABLE_LAYOUT_DYNAMIC_ACTIVE`), `SID_ALL_18_VERIFIED`, `XP_SOURCE_FAILURE_MASK=0`, `XP_COMBINED` **26691** с идентичными полями (`kill_xp=6612`, `core_xp=18767`, `preview_tier=8`, `main_quests=10`, `side_quests=81`, `hours=52`, `locations=101`, `hubs=9`, `regions=15`), `MCM_SETTINGS_READY` (291/47/0), `LANGUAGE ru`.
- КПК не открывалась; активное окно владельца не изменилось. Восстановлено: GOG core SHA256 `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4` (BT14 ASI Vortex), `ExpSystemRanksASI.asi` на месте, `ExpSystemRanks` в `mods.txt` отсутствует, временный mod-dir удалён, backup отсутствует, S2AE.cfg/лог/state/crash-marker восстановлены.

### 4. Steam BT15 в фоне — не выполнен (ограничение hidden-desktop для Steam-сборки)

- Попытка фонового hidden-desktop запуска Steam 2.1.1 с BT15 UE4SS: UE4SS инициализировался, но игра осталась в `Waiting for object construction... 0 objects constructed so far` и не дошла до загрузки объектов; ESR-лог BT15 не создан. Это ограничение скрытого рабочего стола/Steam-сборки, не дефект ESR; экран владельца не перехватывался. Файлы Steam возвращены к BT14 ASI, backup отсутствует, processes=0. Steam-проверка BT15 в видимом режиме остаётся NOT RUN до согласования; Steam BT14 ASI/UE4SS forced dynamic PASS сохранены.

## Итог по ESR-072 этап 4

- Матрица forced dynamic на реальных играх: Steam 2.1.1 ASI (BT14, + визуальное подтверждение владельца), Steam 2.1.1 UE4SS (BT14, автоматический лог), GOG 2.1.0 ASI (BT14, полный набор модов Vortex), GOG 2.1.0 UE4SS (BT15, полный набор модов Vortex) — **PASS** по активации/probes/MCM/XP; known GOG/Steam baseline совпадает по XP.
- Zero-kill/fresh-save runtime — owner waiver (ESR-074/Issue #26 закрыт).
- Открыто: BT15 Steam in-game (по согласованию, без перехвата экрана), полный GAME-PASS T01–T09/T10/T11, performance/memory/soak и релизные ворота. Баллы без изменений: 72/100, 70/75 (≈93%), стадия 4/7; рекомендуемый уровень размышлений — high.


## Дополнение: GOG UE4SS BT15 full-mods с UI-маркерами (фоновый hidden-desktop)

- Повторный фоновый прогон GOG 2.1.0 ASI/UE4SS с полным набором модов на BT15 UE4SS (после очистки временного `GameLaunchCrashFlag`, созданного принудительным завершением предыдущих скрытых запусков; сам файл — не пользовательский сейв, удалён как тестовый артефакт) дал 376-строчный приватный лог: `ESR_ADAPTER=UE4SS`, `PROFILE DYNAMIC layout (experimental)`, все dynamic probes активны, `SID_ALL_18_VERIFIED`, `XP_SOURCE_FAILURE_MASK=0`, `XP_COMBINED` 26691 (идентично known), `MCM_SETTINGS_READY` 291/47/0, `LANGUAGE ru`.
- UI в этом же прогоне: `UI_AUTO_PAGE_FOUND`/`UI_AUTO_BOUND widget tree`, `UI_PAGE_BOUND_DATA_READY=0` на раннем этапе, `UI_DATA_PENDING`/`UI_ROW_MOUNT_DATA_READY=0` до XP, затем `UI_DATA_READY`, `UI_RESULT=0` (до и после XP), `UI_LAYOUT_21_OK`, `UI_NATIVE_OK`, `UI_ICON_CUSTOM_SET=8`. Это подтверждает штатную последовательность «pending до XP → ready после XP → native OK» на GOG UE4SS full-mods; визуальный скриншот не опубликован (приватный), КПК не открывалась вручную. После прогона GOG восстановлен к BT14 ASI Vortex, backup/процессы отсутствуют, cfg/log/state восстановлены.
- Steam 2.1.1 на скрытом рабочем столе остаётся непригоден для фонового теста BT15: после снятия crash-флага ASI-версия доходит до `PROFILE DYNAMIC`/metadata, но Steam-сборка выводит окно на передний план/не проходит полный цикл загрузки без участия владельца; попытка остановлена, файлы Steam возвращены к BT14 ASI. Steam BT15 in-game NOT RUN до согласования; перехват экрана владельца не повторяется.
