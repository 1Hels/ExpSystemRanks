# ESR 2.6.1 Battle Test 4 — исправленный частный кандидат (ESR-066, второй фикс)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-4`
**Commit SHA:** `e76cde11a914d72d208dc165febd28953ad4fca7` (от `054113d`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 4`
**Статус:** собран и проверен CI; заменяет дефектные Battle Test 2 и Battle Test 3 (ESR-066). GAME-PASS не присвоен.

## Что исправлено относительно Battle Test 3

- **ESR-066 (второе наблюдение):** после BT3 остались две проблемы: (1) persistent-кэш классов валидировал в конце пасса все старые записи, включая неиспользуемые/транзиентные, и отклонял пасс `class cache identity changed`; (2) `metadata_derived()` обходил цепочку суперклассов с вызовом `FName::ToString` для каждого предка на каждый новый класс, из-за чего пасс шёл минуты и ловил `object metadata unavailable`.
- Второй фикс (`054113d`): direct-mapped `metadata_classes` с epoch-метками (валидируются и очищаются только записи текущего пасса; старые не блокируют новый пасс); рекурсивная мемоизированная классификация классов `metadata_class_type_depth` (тип суперкласса вычисляется один раз и кэшируется; `metadata_derived()` удалён); owner-кэш Function-объектов сохранён.
- В `test_metadata_scan.py` добавлены проверки current-epoch invalid binding → reject и old-epoch invalid entry → pass; long-scan expiry replay и все прежние сценарии сохранены.

## CI

- Dev-предпроверка: SHA `054113dbc50ab2da8e5e11539ecc990f24ae5981`, CI [49808967532](https://github.com/1Hels/ExpSystemRanks/actions/runs/49808967532) attempt 1 упал на `apt-get` (403 packages.microsoft.com, инфраструктура), attempt 2 SUCCESS: audit `153462102705` / windows `153462107093`; security [49808967423](https://github.com/1Hels/ExpSystemRanks/actions/runs/49808967423) SUCCESS.
- Кандидат: build [49809950915](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915) job `153464053397` SUCCESS; audit [49809950816](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950816) jobs `153464052002`/`153464052658` SUCCESS; security [49809950919](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950919) jobs `153464053741`/`153464054673` SUCCESS. 672/0/0, clean rebuild byte identity, marker `ESR Native Core 2.6.1 Battle Test 4`, staging PASS (ASI 22 / UE4SS 24 / source 304).

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `667ac5b1bcd71b1e83dd4beb7424358020cb39900923296e64302b114fc33b0a`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки (нужен вход в GitHub)

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 4.zip`
  - ID `17006122237`, 741 648 байт, SHA256 `288b184bd3c8de1363bcd24ba0340ae485be5147c265ed627c17dce45f910739`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915/artifacts/17006122237
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 4.zip`
  - ID `17006192027`, 742 681 байт, SHA256 `3d08f52151fd7a91e9a3a77abccc17b58f2be7b204521964d3851c539098238a`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915/artifacts/17006192027
- **Source (отдельно):** `ExpSystemRanks 2.6.1 Battle Test 4 Source.zip`
  - ID `17006317064`, 991 141 байт, SHA256 `059ed0eca090dbf340bb46c758eb2c47cc7e3cd25375b392b1d24992ce9e3a9b`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915/artifacts/17006317064
- Локальные проверенные копии и `.url`-ярлыки: `C:\Users\РусланПК\Downloads\ESR-Battle-Test-4\`
- Страница запуска: https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915

## Проверка скачанных ZIP

SHA256 и размеры скачанных ZIP совпали с CI-логом GitHub; ASI/UE4SS имеют `Stalker2/` в корне без обёрток/вложенных ZIP (22/24 файла), PE x64, маркер `ESR Native Core 2.6.1 Battle Test 4` в ядре; `verify_vortex_archive.py` PASS (ASI 19 runtime/3 binaries, UE4SS 21/3); `verify_source_archive.py --commit e76cde1 --archive <source.zip>` PASS (304 members / 1 721 259 bytes).

## Что проверить владельцу

1. Удалить/заменить установленный Battle Test 3 на **одну** редакцию Battle Test 4 (ASI, если тестируете ASI). Резервная копия сохранений желательна.
2. В логе `Stalker2\Binaries\Win64\ExpSystemRanks.log` первая строка — `ESR Native Core 2.6.1 Battle Test 4`, затем `ESR_ADAPTER=ASI`.
3. После загрузки мира подождать 10–30 с: в логе должны быть `METADATA_PASS_BEGIN` → `METADATA_PASS_COMPLETE` с ненулевыми `UI_EARLY_CONTROLLERS/ENGINES/PAGES`, затем `XP_MANAGER_SCAN_AT_MS`, `STATS_OK`, `XP_STABLE_SAMPLE/COMMIT`, `MCM_MANAGER_FOUND`/`MCM_SETTINGS_READY`, `UI_PDA_ACTIVE_PAGE_BOUND`/`UI_NATIVE_21_ROW_OK`; без повторяющихся `METADATA_PASS_REJECT`.
4. Проверить виджеты ESR в «Статистике» КПД, влияние MCM-настроек, смену ранга, смерть/штраф, загрузку сохранения.
5. Если снова не работает — сохранить полный лог и прислать; смотрим `METADATA_PASS_BEGIN/COMPLETE/REJECT`, `UI_EARLY_*`, `XP_MANAGER_SCAN_AT_MS`, `MCM_MANAGER_FOUND`, `UI_PAGE_BOUND_AT_MS`.

## Ограничения

- GAME-PASS не присвоен; боевой тест BT4 ещё не выполнен. Battle Test 2/3 дефектны (ESR-066) и не рекомендуются. D04 AI review остаётся PASS WITH CONDITIONS (owner waiver).
