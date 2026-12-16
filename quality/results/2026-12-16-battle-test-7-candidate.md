# ESR 2.6.1 Battle Test 7 — исправленный частный кандидат (ESR-067/068, после BT6)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-7`
**Commit SHA:** `5f0d522708e7e51a762debd34e5d34590069b411` (от `51fbf27`, код `a8bed6f`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 7`
**Статус:** собран и проверен CI; заменяет дефектные Battle Test 2/3/4 и неудачный Battle Test 6. GAME-PASS не присвоен.

## Что исправлено относительно Battle Test 6

- **ESR-067 (UI):** кэш отражённых свойств (1024 записи) и `ui_panel_class` (256) в `ui.inc`; повторные обходы PDA больше не вызывают `findprop`/`FName::ToString` на каждое свойство каждого узла; неуспешный lookup не кэшируется. `ui_walk`/`ui_bound` перестают занимать ~20 с. `ui_create` получил поэтапную диагностику (`ui_create_fail` 1–6), `ui_execute` — `UI_MOUNT_DEFERRED_LEASE_MS`, `UI_CREATE_FAIL_STAGE`, `UI_CREATE_HAD_FIRST`, `UI_CREATE_AFTER_A`, `UI_CREATE_LEASE_LEFT_MS`; при истечении lease между create — `ui_result=9`/`UI_MOUNT_LEASE_EXPIRED`, `ui_attempted=0` и немедленный повтор, а не 3-секундная пауза. Проверки lease сохранены.
- **ESR-068 (XP manager scan):** одно 16-байтное чтение заголовка объекта вместо ~6 отдельных RPM-чтений; 4-путевой кэш метаданных классов менеджеров (размер/CDO/имя); worker `Sleep(1)` вместо `100` мс при активных `manager_scan`/`metadata_scan`; 4-путевые set-associative кэши классов/владельцев metadata (16384×4 и 4096×4); `METADATA_COMMIT_REASON` для причины reject; свежие timestamps `METADATA_PASS_COMPLETE`/`XP_MCM_DISCOVERED_AT_MS`/`XP_MANAGER_SCAN_AT_MS`.
- **ESR-066 (наблюдаемость/устойчивость):** сохранены fail-closed проверки registry/chunk/identity; проходы metadata теперь быстрее и не отбрасывают кандидатов из-за многосекундного commit; причина отказа commit логируется кодом.

## CI

- Dev до кандидата: `a8bed6f` (код) + `51fbf27` (docs); audit run [49829847953](https://github.com/1Hels/ExpSystemRanks/actions/runs/49829847953) jobs `153534579484`/`153534580568` SUCCESS; security run [49829847693](https://github.com/1Hels/ExpSystemRanks/actions/runs/49829847693) SUCCESS. Предыдущий `69c03ca` audit SUCCESS, security source-screen FAILED из-за ложного cppcheck `arrayIndexOutOfBoundsCond` (исправлено в `ba9de3d`, подтверждено CI).
- Кандидат BT7:
  - build [49830653683](https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653683) job `153537419342` SUCCESS
  - audit [49830653831](https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653831) jobs `153537419373`/`153537420341` SUCCESS
  - security [49830653768](https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653768) jobs `153537419124`/`153537419413` SUCCESS
  - 672/0/0; 99 legacy invocations PASS; ownership gate/static diagnostics 0 findings; clean rebuild byte identity; marker `ESR Native Core 2.6.1 Battle Test 7`; staging PASS.

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `6b49f92c2b129c996f1117c82165147c5a40cd6ef8ea9fceb60fc834a2cea72c`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки (нужен вход в GitHub)

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 7.zip`
  - ID `17016066589`, 743 534 байта, SHA256 `53bfbf9b2cd4c858406adedbb31034034d06ed37bf0bc466e2be5eddad657263`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653683/artifacts/17016066589
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 7.zip`
  - ID `17014522764`, 744 566 байт, SHA256 `61d3fa4de5dcf242e7383659dae6269a882601bb18767f552412f7c748b55636`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653683/artifacts/17014522764
- **Source (отдельно):** `ExpSystemRanks 2.6.1 Battle Test 7 Source.zip`
  - ID `17014857733`, 994 030 байт, SHA256 `67e2481973ebb1a24ed2bc5d06ad58d51526646126045d05ddceeaaba6aab7a2`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49830653683/artifacts/17014857733
- Локально: `C:\Users\РусланПК\Downloads\ESR-Battle-Test-7\` (ZIP + `.url`-ярлыки).

## Проверка скачанных ZIP

SHA256/размеры совпали с CI; ASI/UE4SS имеют `Stalker2/` в корне без обёрток/вложенных ZIP (22/24 файла), PE x64, маркер `ESR Native Core 2.6.1 Battle Test 7`; `verify_vortex_archive.py` PASS (ASI 19 runtime/3 binaries, UE4SS 21/3); `verify_source_archive.py --commit 5f0d522... --archive ...` PASS (304 members / 1 731 358 bytes).

## ВАЖНО перед тестом: удалить старую установку ESR

В 17:44 локально Vortex удалил `ExpSystemRanks ASI 2.6.1 Battle Test 6` и установил старый `ExpSystemRanks_2.6.1_PreDeepSeek_Test_ASI_3b3851d` (marker `ESR Native Core 2.6.1 audit`, Core SHA256 `6d191823f2f9625dcea009822c89af8a20755623c06737713740e72c2dc016a4`). Лог 17:46 относится к нему, а не к BT6/BT7.

1. В Vortex **удалить/отключить** `ExpSystemRanks_2.6.1_PreDeepSeek_Test_ASI_3b3851d`, `ExpSystemRanks ASI 2.6.1 Battle Test 6` и любые другие редакции ExpSystemRanks (ASI и UE4SS).
2. Установить через Vortex только `ExpSystemRanks ASI 2.6.1 Battle Test 7.zip`; после установки проверить, что в игре установлен один ESR и `Stalker2\Binaries\Win64\ESRNativeCore.dll` имеет SHA256 `6b49f92c2b129c996f1117c82165147c5a40cd6ef8ea9fceb60fc834a2cea72c` (либо первая строка лога — `ESR Native Core 2.6.1 Battle Test 7`).
3. `dsound.dll` (Ultimate ASI Loader x64) оставить; UE4SS-редакцию ESR не устанавливать. В игре включено ~100 других модов; для чистоты первого теста желательно отключить хотя бы моды, меняющие КПК/PDA, или проверить на отдельном профиле с ESR + MCM.

## Что проверить владельцу

1. Запустить игру, загрузить сохранение, подождать 10–20 с (затем открыть «Статистику» КПД).
2. В `Stalker2\Binaries\Win64\ExpSystemRanks.log` должны быть:
   - `ESR Native Core 2.6.1 Battle Test 7`, `ESR_ADAPTER=ASI`;
   - `METADATA_PASS_COMPLETE` с `UI_EARLY_CONTROLLERS=1`, `UI_EARLY_ENGINES=1`, `UI_EARLY_PAGES=1` (и без многократных `REJECT`; при reject теперь есть `METADATA_COMMIT_REASON`);
   - `MANAGER SaveLoadManager matches=`, `TimeManager`, `WorldMapManager`, `identified_live=1`, `DONE`, `STATS_OK`, `XP_STABLE_COMMIT`/`XP_COMBINED`;
   - `MCM_SETTINGS_READY`, `UI_RESULT=0`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_AT_MS=...`, `UI_NATIVE_OK`/`UI_LAYOUT_21_OK`;
   - при смене ранга/опыте — `XP_COMBINED`/`RANK_SYNC_OK`.
3. Проверить виджеты ESR в статистике, MCM-настройки, изменение ранга, смерть/штраф, загрузку сохранения.
4. Если снова не заработает — сохранить полный лог и прислать; новые диагностические строки: `METADATA_COMMIT_REASON=...`, `UI_CREATE_FAIL_STAGE=...`, `UI_CREATE_HAD_FIRST=...`, `UI_CREATE_LEASE_LEFT_MS=...`, `UI_MOUNT_LEASE_EXPIRED`, `UI_MOUNT_DEFERRED_LEASE_MS=...`.

## Ограничения

GAME-PASS не присвоен; требуется реальный бой GOG/Steam ASI/UE4SS. Кэш свойств UI валиден для статических классов UE в рамках процесса; при live-reload класса потребуется перезапуск. Кэш менеджера классов не сбрасывается между сканами (классы UE статичны), тесты сбрасывают его явно. Независимое ревью изменений запрошено отдельным субагентом; при появлении блокирующих замечаний кандидат будет пересобран.


## Независимое ревью диффа (субагент, read-only, после сборки BT7)

Ревью `c028895..a8bed6f`: **блокирующих замечаний нет**; сборка/тест BT7 не блокируются. Подтверждено, что `a8bed6f` исправляет потерю `ui_create_fail` при первом отказе и порядок проверки класса до template-флага; 4-путевые кэши metadata, hash-функция и Sleep(1) корректны; рост BSS ~2.7 МБ приемлем.

Некритичные остаточные риски (зафиксированы для следующей итерации/финальной закалки, не мешают тесту BT7):
1. **Medium:** кэш классов менеджеров (`probe.c`) при попадании доверяет одному указателю `cls` и не перепроверяет `name_id`/поля между сканами; при переиспользовании адреса transient UClass возможна устаревшая классификация. План: epoch/name_id-валидация на класс раз за проход (как в metadata-кэше).
2. **Medium:** кэши свойств/panel-классов UI (`ui.inc`) живут весь процесс и не перепроверяют identity класса; на хите `ui_pointer_observe` не делает второй `findprop` (проверка `p2!=p` тавтологична). Для статических классов UI безопасно; при live-reload/переиспользовании Blueprint UClass нужен сброс/identity-проверка.
3. **Low/Medium:** после второго `ui_create` до `UF_SPAWN` остаётся окно без новой проверки lease (`ui_bind_texts`/`ui_paint`/`ui_update`); новые lease-тесты покрывают expiry на первом create, attach и icon/layout, но не ветку `UI_MOUNT_DEFERRED_LEASE` и не expiry после второго create.
4. **Low:** тестовые пробелы: `test_manager_scan.py` не проверяет `flags&0x30` и межскан-устаревание кэша; `test_pending_export.py` допускает `Sleep(1)`, но mock не держит `active=1`; lease-тесты `ui_execute` используют mock `ui_create`.

Статус BT7 остаётся: CI SUCCESS, допущен к частному боевому тесту; GAME-PASS не присвоен.
