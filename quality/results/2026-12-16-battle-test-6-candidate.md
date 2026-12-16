# ESR 2.6.1 Battle Test 6 — исправленный частный кандидат (ESR-066, после ревью)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-6`
**Commit SHA:** `cf600390f7ed042629fe562198c0e64cb8dc68e8` (от `9e4c587`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 6`
**Статус:** собран и проверен CI; заменяет дефектные Battle Test 2/3/4; Battle Test 5 был собран до получения ревью и не выдавался. GAME-PASS не присвоен.

## Что исправлено и проверено

- Четвёртый фикс ESR-066 (после независимого read-only ревью субагентом):
  1. удалён неиспользуемый `metadata_cache_clear` (ошибка `-Werror,-Wunused-function` в CI);
  2. убрано fail-open поведение кэша классов: при первом использовании записи в пассе проверяется `name_id` класса (при смене — переклассификация), невалидная current-epoch запись при финальной валидации **отклоняет пасс** (`class cache identity changed`), старые epoch-записи очищаются;
  3. `MetaOwner` хранит `owner,id,epoch,flags`: первый owner в пассе проверяет `owner+0x18`; ошибка чтения owner/имени или `owner=0` отклоняет пасс (fail-closed), а не пропускает Function;
  4. объединённое 40-байтное чтение объекта `rd(o,ob,40)` (flags/idx/cls/FName/owner), owner/class identity проверяются один раз за пасс, `META_US=60000`;
  5. тесты: current-epoch invalid → reject без публикации, old-epoch invalid → очистка и успешный пасс, `mode=12` owner failure → reject, stale owner-cache flags → перечитывание и `uf[0]` находится, long-scan expiry replay.
- Ревьюер подтвердил устранение блокирующих замечаний; остаточные риски: отсутствие `valid_binding(c->binding)` в финальной проверке класса (проверяется `name_id`, кандидаты проверяются в `metadata_commit`) и возможный ownerless Function в реестре (теперь reject; проверка в игре).

## CI

- Dev до кандидата: `9e4c587aee8290f20d5bf6c1d0170415c63fa8da`, CI [49817182217](https://github.com/1Hels/ExpSystemRanks/actions/runs/49817182217) audit `153489485415`/windows `153489484393` SUCCESS; security [49817182339](https://github.com/1Hels/ExpSystemRanks/actions/runs/49817182339) SUCCESS.
- Кандидат: build [49817757226](https://github.com/1Hels/ExpSystemRanks/actions/runs/49817757226) job `153491519848` SUCCESS; audit [49817756623](https://github.com/1Hels/ExpSystemRanks/actions/runs/49817756623) jobs `153491518083`/`153491518597` SUCCESS; security [49817756904](https://github.com/1Hels/ExpSystemRanks/actions/runs/49817756904) jobs `153491517830`/`153491518579` SUCCESS. 672/0/0, clean rebuild byte identity, marker `ESR Native Core 2.6.1 Battle Test 6`, staging PASS.

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `4e9b21ac03f78e4b29665981c395e9c5797516f5f6b2b46c31e03b9e6f638780`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты и прямые ссылки (нужен вход в GitHub)

- **ASI (Vortex):** `ExpSystemRanks ASI 2.6.1 Battle Test 6.zip`
  - ID `17008268838`, 741 609 байт, SHA256 `74b3ac34fa5083be7d669386ab982ac07dbab48aa41454486959e1b27bb163e4`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49817757226/artifacts/17008268838
- **UE4SS (Vortex):** `ExpSystemRanks UE4SS 2.6.1 Battle Test 6.zip`
  - ID `17009759742`, 742 645 байт, SHA256 `a98b6c855e7023b9ab8b104cac6988dcb81a8d6d26df915ea7cb3153c010c07b`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49817757226/artifacts/17009759742
- **Source (отдельно):** `ExpSystemRanks 2.6.1 Battle Test 6 Source.zip`
  - ID `17009694764`, 991 264 байта, SHA256 `9ef10059dd817f06cd68370c657ec5a511f754081c0ca2126f631e1229289c27`
  - https://github.com/1Hels/ExpSystemRanks/actions/runs/49817757226/artifacts/17009694764
- Локально: `C:\Users\РусланПК\Downloads\ESR-Battle-Test-6\` (ZIP + `.url`-ярлыки).

## Проверка скачанных ZIP

SHA256/размеры совпали с CI; ASI/UE4SS имеют `Stalker2/` в корне без обёрток/вложенных ZIP (22/24 файла), PE x64, маркер `ESR Native Core 2.6.1 Battle Test 6`; `verify_vortex_archive.py` PASS (ASI 19 runtime/3 binaries, UE4SS 21/3); `verify_source_archive.py --commit cf60039 --archive ...` PASS (304 members / 1 721 896 bytes).

## Что проверить владельцу

1. Удалить/заменить предыдущую редакцию (Battle Test 4) на **одну** редакцию Battle Test 6. В прошлом логе был `ESR_ADAPTER=UE4SS` — убедитесь, что установлена только ASI-редакция для ASI-теста.
2. Первая строка лога: `ESR Native Core 2.6.1 Battle Test 6`; `ESR_ADAPTER=ASI`.
3. После загрузки мира подождать 10–30 с: `METADATA_PASS_COMPLETE` с ненулевыми `UI_EARLY_CONTROLLERS/ENGINES/PAGES`, затем `XP_MANAGER_SCAN_AT_MS`, `STATS_OK`, `XP_STABLE_COMMIT`/`XP_COMBINED`, `MCM_MANAGER_FOUND`/`MCM_SETTINGS_READY`, `UI_PDA_ACTIVE_PAGE_BOUND`/`UI_NATIVE_21_ROW_OK`.
4. Проверить виджеты ESR в «Статистике» КПД, влияние MCM, смену ранга, смерть/штраф, загрузку сейва.
5. Если снова не работает — сохранить полный лог и прислать; смотрим `METADATA_PASS_BEGIN/COMPLETE/REJECT`, `UI_EARLY_*`, `XP_MANAGER_SCAN_AT_MS`, `MCM_MANAGER_FOUND`, `UI_PAGE_BOUND_AT_MS`.

## Ограничения

GAME-PASS не присвоен; BT2/BT3/BT4 дефектны (ESR-066); BT5 не выдавался. D04 AI review остаётся PASS WITH CONDITIONS (owner waiver).
