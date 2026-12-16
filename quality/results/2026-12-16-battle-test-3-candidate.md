# ESR 2.6.1 Battle Test 3 — исправленный частный кандидат (ESR-066)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-3`
**Commit SHA:** `47142f268d20eafade9e1edf5512de13f3efda0f` (от `8e8aa52`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 3`
**Статус:** собран и проверен CI; заменяет дефектный Battle Test 2 (`7695aad`, ESR-066), который не рекомендуется использовать. Не публичный релиз, GAME-PASS не присвоен.

## Что исправлено относительно Battle Test 2

- **ESR-066:** metadata scan больше не отбрасывает прогресс на 60-секундном expiry (`started` продлевается, курсор/seen_chunks сохраняются); кэш классов сохраняется между пассами с консервативной очисткой при смене identity; Function/DelegateFunction фильтруются по кэшу владельца (owner+owner FName id), поэтому дорогой `FName::ToString` запрашивается только для целевых владельцев UI/MCM/GetRank/ExecuteConsoleCommand/lifecycle, а не для всех функций реестра. Реальные изменения chunks/уменьшение num/names_ok=false по-прежнему отклоняют пасс.
- **D04-F1 guard** и D03 notices сохранены из `faa45fb`.
- Изменён только `metadata_scan.inc` относительно Battle Test 2 (плюс stage-маркер и ветка security-screen).

## CI на точном SHA

- **Build/Vortex:** [run 49803661335](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335), job `153441997179` SUCCESS; 672/0/0, clean rebuild byte identity, marker `ESR Native Core 2.6.1 Battle Test 3`, staging PASS (ASI 22, UE4SS 24, source 304).
- **Audit:** [run 49803661624](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661624), jobs `153441999124`/`153441998646` SUCCESS; включая `PASS actual staged metadata scan...` и `ESR-030 final registry header and ESR-066 long scan expiry replay passed`.
- **Security screen:** [run 49803661093](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661093), jobs `153441996547`/`153441996682` SUCCESS; Cppcheck/ClamAV на точных байтах, EICAR-контроль.
- Dev-предпроверка исправления: [run 49803105161](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803105161) и [49803104761](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803104761) SUCCESS.

## SHA256 бинарников (clean rebuild совпадает)

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `0fba8b08a986f0e8a150a3f30277ce93947ea44bf0dd9a9976a877e5d6aa82f2`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки (требуется вход в GitHub)

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 3.zip`
  - ID `17002132440`, 742 041 байт, SHA256 `a03c25af10c177c26277a74871f06ff85710fd357ff1e54a13f2b0feadc58522`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335/artifacts/17002132440
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 3.zip`
  - ID `17001707759`, 743 075 байт, SHA256 `441c6916eed1e669eefe56253b578700ab45b4ce2ffdab898ddc2ad8de60c7cf`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335/artifacts/17001707759
- **Source (отдельно):** `ExpSystemRanks 2.6.1 Battle Test 3 Source.zip`
  - ID `17002002611`, 990 763 байта, SHA256 `95b246130c3c8efeafe0891d766a50801f00ac7ea483bc7d0777c922a48ab01e`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335/artifacts/17002002611

Страница запуска: https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335

## Проверка скачанных ZIP

- Размеры и SHA256 скачанных ZIP совпали с CI-логом GitHub.
- ASI/UE4SS: root `Stalker2/` + notices/manifest, без вложенных ZIP/обёрток, 22/24 файла, PE x64, маркер `ESR Native Core 2.6.1 Battle Test 3` в ядре.
- `verify_vortex_archive.py` PASS (ASI 19 runtime/3 binaries, UE4SS 21/3); `verify_source_archive.py` PASS (304 members, 1 719 940 bytes).

## Что проверить владельцу

1. Удалите/замените установленный Battle Test 2 на **одну** редакцию Battle Test 3 (ASI, если тестируете ASI). Сделайте резервную копию сохранений.
2. В первой строке `Stalker2/Binaries/Win64/ExpSystemRanks.log` должно быть `ESR Native Core 2.6.1 Battle Test 3`, затем `ESR_ADAPTER=ASI`.
3. После загрузки мира подождите прохождения metadata-пасса: в логе должно быть `METADATA_PASS_BEGIN=...` → `METADATA_PASS_COMPLETE=...` и ненулевые `UI_EARLY_CONTROLLERS=...` / `UI_EARLY_ENGINES=...` / `UI_EARLY_PAGES=...`; далее ожидаются `XP_MANAGER_SCAN_AT_MS`, `XP_LOAD_*`, `STATS_OK`, `XP_STABLE_SAMPLE`/`XP_STABLE_COMMIT`, `MCM_MANAGER_FOUND`/`MCM_SETTINGS_READY`/`MCM_SETTINGS_APPLIED=`, `UI_PDA_ACTIVE_PAGE_BOUND`/`UI_NATIVE_21_ROW_OK`/`UI_ROW_MOUNT_AT_MS`, при смене ранга — `RANK_*`.
4. Пройдите сценарии T01–T03, T05–T09 из `quality/GAME_VALIDATION.md`: КПД/статистика (виджеты ESR), MCM (изменение настроек влияет), ранг (смена при порогах), смерть/штраф, загрузка сохранения.
5. Если снова нет эффекта: сохраните полный лог и пришлите приватно; ключевые строки для диагностики — наличие/повтор `METADATA_PASS_BEGIN`, `METADATA_PASS_COMPLETE`, `METADATA_PASS_REJECT ...`, `UI_EARLY_CONTROLLERS/ENGINES/PAGES`, `XP_MANAGER_SCAN_AT_MS`, `MCM_MANAGER_FOUND`, `UI_PAGE_BOUND_AT_MS`.

## Ограничения

- GAME-PASS не присвоен; реальный тест Battle Test 3 ещё не выполнен. Battle Test 2 (`7695aad`) считать дефектным (ESR-066) и не использовать.
- D04 AI review остаётся PASS WITH CONDITIONS (owner waiver); реальные UE/ABI проверки — цель этого теста.
