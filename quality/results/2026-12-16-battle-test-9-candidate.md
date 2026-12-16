# ESR 2.6.1 Battle Test 9 — исправление ESR-070 (повторные metadata-сканы при закрытом КПК)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-9`
**Commit SHA:** `ad63e29eaf6b6bbbc4f7b14f13f69138fa87fc2a` (код `9e47a7c`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 9`
**Статус:** собран и проверен CI; функционально базируется на подтверждённом BT8 + фикс ESR-070. GAME-PASS не присвоен.

## Что изменено относительно BT8

- **ESR-070:** после достоверного чтения `OpenViews` с 0 открытых view (`UI_PDA_VIEW_CLOSED`) `ui_check_active_view` выставляет `ui_active_view_closed=1`; `ui_auto_discover` в этом состоянии не запрашивает metadata-скан. При открытии КПК view снова находится, флаг сбрасывается, страница привязывается штатным путём. `metadata_commit` сбрасывает `metadata_page_requested` при завершённом пассе с `pages==0`.
- Тесты: `test_active_view.py` (closed/uncertain/open), `test_ui_anchor.py` (closed не выставляет запрос), `test_metadata_scan.py` (сброс запроса при `pages==0`); baseline-контроли сохранены.
- Всё остальное — код BT8 (`59a2bcc`/`a8bed6f`), включая hook-aware ProcessEvent для UE4SS (ESR-069), кэши UI/manager/metadata (ESR-066/067/068).

## CI

- Dev `9e47a7c`: audit run [49840553183](https://github.com/1Hels/ExpSystemRanks/actions/runs/49840553183) jobs `153572701866`/`153572702794` SUCCESS; security run [49840553185](https://github.com/1Hels/ExpSystemRanks/actions/runs/49840553185) jobs `153572703250`/`153572703553` SUCCESS.
- Кандидат BT9:
  - build [49841162032](https://github.com/1Hels/ExpSystemRanks/actions/runs/49841162032) job `153574888798` SUCCESS
  - audit [49841161952](https://github.com/1Hels/ExpSystemRanks/actions/runs/49841161952) jobs `153574888079`/`153574888714` SUCCESS
  - security [49841161954](https://github.com/1Hels/ExpSystemRanks/actions/runs/49841161954) jobs `153574888031`/`153574888646` SUCCESS
  - 672/0/0; `PASS actual active view`, `PASS actual staged metadata scan`, `PASS actual UI anchor...`; 99 legacy; static 0 findings; ownership gate/clean rebuild/staging PASS; marker `ESR Native Core 2.6.1 Battle Test 9`.

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `31d30023d4cfd462a4a0df9b14d4b1673c54730452b8dc69678b6384f80868e0`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты

**Локально:** `C:\Users\РусланПК\Downloads\ESR-Battle-Test-9\`
- **ASI:** `ExpSystemRanks ASI 2.6.1 Battle Test 9.zip` — 744 016 байт, SHA256 `8f9e9d6db0530669c6d8f199ac56e486c4cd3ca1d44e877d9a6f1d2b815608f6`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49841162032/artifacts/17021110257
- **UE4SS:** `ExpSystemRanks UE4SS 2.6.1 Battle Test 9.zip` — 745 052 байт, SHA256 `af5c6232229eaa7b877dcbf9054fff2539d4a916dd492d71574dd5ef2a547f0d`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49841162032/artifacts/17018289664
- **Source:** `ExpSystemRanks 2.6.1 Battle Test 9 Source.zip` — 995 323 байт, SHA256 `4a3a42603dbd22ad8254b55c7da84afb1a535edb753f5bdfb3aadccbba040f2b`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49841162032/artifacts/17021345038

ZIP проверены: SHA256/размеры совпали, `Stalker2/` в корне без вложенных ZIP (22/24 файла), PE x64, маркер BT9; `verify_vortex_archive` PASS (ASI 19/3, UE4SS 21/3); `verify_source_archive` PASS (304 members / 1 735 889 bytes).

## Следующие тесты (матрица)

1. **GOG 2.1 UE4SS edition:** в Vortex удалить ASI-редакцию, установить `ExpSystemRanks UE4SS 2.6.1 Battle Test 9.zip`; проверить `ESR Native Core 2.6.1 Battle Test 9`, `ESR_ADAPTER=UE4SS`, Core SHA `31d30023...`; UI/XP/MCM/ранг.
2. **Steam 2.1 ASI:** установить ASI BT9, проверить `PROFILE STEAM 2.1 layout`, discovery/preflight, UI/XP/MCM/ранг.
3. **Steam 2.1 UE4SS:** установить UE4SS BT9, проверить то же.
4. При закрытии КПК в логе BT9 не должно быть повторяющихся `METADATA_RECOVERY_CAUSE=64`/полных пассов; повторное открытие КПК должно снова привязывать страницу.

## Ограничения

GAME-PASS не присвоен. Остаточные риски ревью (identity-валидация кэшей UI/manager между проходами, lease-окно после второго create) остаются для финальной закалки; на BT8 функциональных сбоев не вызвали. Владелец менял `Death Penalty=220` — после теста вернуть настройку к желаемому значению (при 220 штраф 234×220=51480 обнуляет XP, это ожидаемо).


## Реальные тесты BT9 — GOG 2.1 ASI и UE4SS: оба работают, ESR-070 подтверждён

Приватные логи владельца (идентификация по маркерам/адаптерам; установленный Core SHA256 `31d30023...` = BT9):

- **ASI:** `ExpSystemRanks — копия (2).log`, 436 строк, 19:27; `ESR Native Core 2.6.1 Battle Test 9`, `ESR_ADAPTER=ASI`, `LAYOUT_ABI_PREFLIGHT_OK`, `PROFILE GOG 2.1 layout`. Metadata-пасс: `UI_PAGE_BOUND_AT_MS=133912968`/`METADATA_PASS_COMPLETE=133912968`, ранние reject `object metadata unavailable` восстановились. `MCM_SETTINGS_READY`, `LANGUAGE ru`, `UI_NATIVE_21_ROW_OK`, `UI_LAYOUT_21_OK`, `UI_LAYOUT_READY_AT_MS=133915546`, `UI_RESULT=0`, `UI_NATIVE_OK`; `DONE`, `XP_STABLE_COMMIT`, `XP_COMBINED` (`total_xp_candidate=26691`, `preview_tier=8`), `UI_DATA_READY`; многократные открытия/закрытия КПК (`UI_PDA_VIEW_OPEN/CLOSED`, строки 260–368) без повторяющихся `METADATA_RECOVERY_CAUSE=64`/полных metadata-пассов; после закрытия — только штатные `object metadata unavailable` при потере контекста/выходе.
- **UE4SS:** `ExpSystemRanks.log`, 387 строк, 19:31; `ESR Native Core 2.6.1 Battle Test 9`, `ESR_ADAPTER=UE4SS`, `LAYOUT_ABI_PREFLIGHT_UNVERIFIED` (ожидаемо из-за hook UE4SS; известный profile принят), `PROFILE GOG 2.1 layout`; `ue4ss/UE4SS.log`: `UE4SS - v3.0.1 Beta #0`, `Starting Lua mod 'ExpSystemRanks'`, `[Lua] [ESR] Native bootstrap invoked`. `UI_PAGE_BOUND_AT_MS=134120859`, `MCM_SETTINGS_READY`, `LANGUAGE ru`, `UI_NATIVE_21_ROW_OK`, `UI_LAYOUT_21_OK`, `UI_ROW_MOUNT_AT_MS=134122109`, `UI_RESULT=0`, `UI_NATIVE_OK`, `DONE`, `XP_STABLE_COMMIT`, `XP_COMBINED` 26691 → 26699 → 26707 → 26715 → 26723 → 26731 (`preview_tier=8`), многократные open/close КПК (строки 185–362) без cause=64-циклов; в конце штатная потеря контекста при выходе.
- **Итог:** ESR-069 (ProcessEvent + UE4SS), ESR-067 (UI), ESR-068 (manager scan/XP), ESR-070 (нет повторных сканов при закрытом КПК) подтверждены в реальной игре на **GOG 2.1 для обеих редакций ASI и UE4SS** (BT9, SHA `ad63e29`). Остаётся матрица **Steam 2.1 ASI/UE4SS**; без неё GAME-PASS/релиз не выдаются.
