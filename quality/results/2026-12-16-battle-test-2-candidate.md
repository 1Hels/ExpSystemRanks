# ESR 2.6.1 Battle Test 2 — частный кандидат для боевого тестирования

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-2`
**Commit SHA:** `7695aadd4c3b828e1b87f9a7a65bae5c645b5659`
**Marker:** `ESR Native Core 2.6.1 Battle Test 2` (`ESR_RUNTIME_VERSION "2.6.1"`, `ESR_BUILD_STAGE "Battle Test 2"`)
**Статус:** собран и проверен CI; передан владельцу для частного боевого теста. Не является публичным релизом и не имеет GAME-PASS. Battle Test 1 (1d25bce672cd) остаётся WITHDRAWN.

## Что включено

- База: `dev/2.6.1-quality-audit` `faa45fb5c7f5184ebb020aa9e9a3b3eba5c43a00`; в кандидате изменён только stage-маркер (`adapter_provenance.h`) и добавлена ветка в `esr-security-screen.yml`.
- Все исправления цикла качества: ESR-060 (триггеры), ESR-061 (маркер/запрет audit), ESR-062 (ownership gate), ESR-063 (release staging verification), ESR-064 (META из header), ESR-065 (триггеры build workflow).
- D04-F1: явный guard в неиспользуемом `BitReader_ReadGammaX`; тест `gammax_current`; `THIRD_PARTY_NOTICES.md` обновлён.
- D03: обе копии `THIRD_PARTY_NOTICES.md` содержат `Permission status` (owner authorization 2026-12-16), GPL/attribution сохранены.
- Runtime-код по сравнению с последним аудитом: изменён только guard неиспользуемого helper в `DCRNativeMultiASI.dll` и stage-строка в `ESRNativeCore.dll`.

## CI на точном SHA кандидата

- **Build/Vortex:** [run 49788234720](https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234720), job `153388794932` SUCCESS. `PASS four x64 binaries...`, `PASS same-toolchain clean rebuild byte identity`, marker check `version 2.6.1 / stage Battle Test 2 / marker_found true`, staging PASS (ASI 22, UE4SS 24, source 304).
- **Acceptance audit:** [run 49788234737](https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234737), audit `153388794796` и windows `153388795171` SUCCESS: 672 PASS / 0 FAIL / 0 ERROR, 99 legacy, 80 historical Lua, `PASS actual OOZ gamma rejection...`, ownership/static PASS, dry-run staging PASS.
- **Security screen:** [run 49788234745](https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234745), source-screen `153388795008` SUCCESS: Cppcheck control True, 8 units / 0 findings; binary-screen `153388795556` SUCCESS: EICAR control PASS, 4 files scanned, 0 infected (не сертификация).

## Бинарники (SHA256, clean rebuild совпадает)

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `f51dfcd510edafd00d38b26e328aa446ce93ae0931700b44ef7e99d4ba70cd29`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки

Все три артефакта скачаны и проверены локально (см. ниже). Скачивание требует входа в GitHub с доступом к репозиторию.

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 2.zip`
  - ID `16994596716`, 740 762 байта, SHA256 `39e1094d7dd494c4816d76d99fb5d42786865a6aa0e338ae45897564b2cb10c8`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234720/artifacts/16994596716
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 2.zip`
  - ID `16994836890`, 741 796 байт, SHA256 `828a993b262393525e6ff193eba3c0fa838dc741021d5d3f32c1df0f3513633d`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234720/artifacts/16994836890
- **Source (отдельно, не устанавливать):** `ExpSystemRanks 2.6.1 Battle Test 2 Source.zip`
  - ID `16993602414`, 990 093 байта, SHA256 `a0f47eee194a53c016554076529e4649615c3675d755f5c72e0887b1dd0c5d2c`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234720/artifacts/16993602414

Страница запуска: https://github.com/1Hels/ExpSystemRanks/actions/runs/49788234720

## Проверка скачанных ZIP (локально, read-only)

- SHA256 скачанных ZIP совпали с digest из CI-лога GitHub; размеры совпали.
- ASI/UE4SS: в корне `Stalker2/` плюс `OOZ_COPYING.txt`, `THIRD_PARTY_NOTICES.md`, `SHA256SUMS_RUNTIME.txt`; вложенных ZIP/обёрток нет; 22/24 файла; PE x64 у всех DLL/ASI; маркер `ESR Native Core 2.6.1 Battle Test 2` и `ESR_LOG_FILE=ExpSystemRanks.log` присутствуют в `ESRNativeCore.dll`.
- `verify_vortex_archive.py` для ASI и UE4SS с инвентарём из точных git-блобов commit `7695aad` и SHA256 бинарников из CI: `structure_and_hashes: PASS` (ASI 19 runtime members / 3 binaries; UE4SS 21 / 3).
- `verify_source_archive.py --commit 7695aad --archive <source.zip>`: `expected_source_members 304`, `expected_bytes 1 717 518`, `downloaded_archive: PASS`, `verified_source_members 304`.

## Как тестировать

1. Сделайте резервную копию сохранений. Установите **одну** редакцию (ASI **или** UE4SS) через Vortex; не смешивайте обе. UE4SS edition требует установленный UE4SS; ASI edition — штатный ASI-загрузчик, как в RELEASE-2.6.
2. Запустите игру, проверьте, что в `Stalker2/Binaries/Win64/ExpSystemRanks.log` первая строка — `ESR Native Core 2.6.1 Battle Test 2`, а адаптер (`ESR_ADAPTER=`) соответствует выбранной редакции.
3. Пройдите сценарии из `quality/GAME_VALIDATION.md` / `TEST_MATRIX.md` (T01–T09, T11–T12): новая игра/загрузка сохранения, XP и ранги, MCM, штраф за смерть, КПД (PDA), переключение языка/кампании, F7-диагностика при необходимости. Для D01/A07 отдельно полезно повторить Steam 2.1.0 с шестью убийствами по T11.
4. Сохраните полный приватный `ExpSystemRanks.log`, укажите точную версию игры (GOG/Steam, номер сборки), редакцию (ASI/UE4SS), список модов и сейв/кампанию, а также наблюдения (скриншоты/время). Сырые логи не публикуйте в GitHub; для обезличенной сводки можно использовать `python quality/summarize_game_log.py <log>`.

## Ограничения

- Это частный тестовый кандидат для владельца, не публичный релиз; не распространять.
- D04 AI review выполнен тем же агентом по owner waiver (PASS WITH CONDITIONS); реальные UE/ABI/игровые проверки не выполнены — именно они являются целью теста.
- Остаточные риски D04-F2 (single-caller contract Death Reader), D04-F3 (VirtualProtect/anti-cheat/UE), D04-F4 (arbitrary malformed streams) не устранены и остаются в силе; D04-F1 исправлен в этом кандидате и покрыт тестом.
