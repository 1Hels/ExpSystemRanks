# BT17: подготовка Steam-проверки и протокола GAME-PASS (2026-12-18)

**Задача:** подготовка к Steam 2.1.1 in-game проверке BT17 и к оставшимся GAME-PASS/acceptance шагам ESR 2.6.1.
**Статус:** выполнена только подготовка и offline-сверка; игровые проверки не запускались, runtime-код и артефакты не менялись. Прогресс без изменений: **72/100**, подготовка **70/75 (≈93%)**, стадия **4/7**; GAME-PASS/T10/P02 не присвоены.

## 1. Offline-сверка артефактов BT17 и текущего Steam-профиля

- Проверены локально скачанные ZIP BT17 (`Downloads\ESR-Battle-Test-17`) против файлов, развёрнутых в Steam и GOG:
  - **ASI ZIP:** все файлы, кроме `Stalker2/Binaries/Win64/ESRNativeCore.dll`, побайтно совпадают с развёрнутыми в Steam/GOG файлами (ASI 3 072 байта, `DCRNativeMultiASI.dll`, `DCR_platform.txt`, 9 иконок, MCM paks/ucas/utoc, notices). Отличается только ядро: BT17 core `b6a7daa2bce8d3a7fe3734543f4345967e6e8a5a98c588348a6373b4804283f6` (293 888 байт) против развёрнутого BT14 core `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4`. То есть временная подмена только `ESRNativeCore.dll` даёт точный BT17 ASI runtime-состав для проверки.
  - **UE4SS ZIP:** те же общие файлы + `ESRNativeCore.dll` BT17 + `Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/{enabled.txt,Scripts/ESRBootstrap.dll,Scripts/main.lua}`. В текущем Steam-профиле развёрнут BT14 ASI, каталог `ExpSystemRanks` в `ue4ss\Mods` отсутствует — для UE4SS-проверки нужна временная замена ASI-файлов и `mods.txt` с последующим восстановлением.
- Текущее состояние Steam (проверено read-only):
  - core `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4`, `ExpSystemRanksASI.asi` присутствует, `SHA256SUMS_RUNTIME.txt` в корне игры присутствует;
  - `ue4ss\Mods\mods.txt` SHA256 `0059e67f9a1fd9e2c57b9d0886c43e04ffdbbdd59a803fc74c46f5a71aeffa1b` (тот же набор 101 мода, что в GOG), `ue4ss\Mods\ExpSystemRanks` отсутствует;
  - процессов `Stalker2-Win64-Shipping` нет, backup-каталога нет.
- Подготовлен локальный helper `%TEMP%\opencode\steam_bt17_manual_swap.ps1` (в репозиторий не добавляется, т.к. это временный инструмент запуска):
  - `-Action status` — read-only состояние;
  - `-Action prepare -Mode asi|ue4ss` — проверяет BT14-состояние Steam, отсутствие запущенной игры, создаёт backup вне каталога игры, переносит/подменяет только `Stalker2\Binaries\Win64` (ASI: только core; UE4SS: core + ASI + manifest + `mods.txt` + `ue4ss\Mods\ExpSystemRanks`), проверяет SHA256 BT17 core;
  - `-Action restore` — требует, чтобы игра была закрыта, возвращает все перенесённые файлы и удаляет добавленный UE4SS-каталог, проверяет восстановление BT14 core/ASI/`mods.txt`;
  - helper **не запускает и не завершает игру, не автоматизирует ввод/клики и не трогает чужие процессы**. Сейчас выполнялся только `status` (prepare не запускался).

## 2. Протокол ручной Steam BT17 in-game проверки (когда владелец готов)

Причина ручного шага: hidden-desktop Steam-запуск не проходит полный цикл, а автоматические видимые запуски ранее не подтвердили автозагрузку сейва; менять профиль Vortex/Steam без согласования нельзя.

**Порядок для ASI:**
1. Закрыть игру (включая чистый клиент Codex, если он запущен — helper требует отсутствия процессов `Stalker2-Win64-Shipping`). Выполнить `steam_bt17_manual_swap.ps1 -Action prepare -Mode asi`.
2. Запустить S.T.A.L.K.E.R. 2 обычным видимым способом через Steam (2.1.1, полный 101-модовый профиль). Убедиться, что в `Stalker2\Binaries\Win64\ExpSystemRanks.log` есть `ESR Native Core 2.6.1 Battle Test 17`, `ESR_ADAPTER=ASI`, профиль Steam 2.1.1 (`PROFILE STEAM 2.1.1 layout`), `XP_COMBINED`, `UI_DATA_READY`, `UI_RESULT=0`, `UI_NATIVE_OK`, `MCM_SETTINGS_READY`, `LANGUAGE ru`; зафиксировать значения XP/UI и время.
3. Для forced-dynamic и проверить, что в окружении процесса игры перед запуском задан только `ESR_FORCE_DYNAMIC_LAYOUT=1` (без `ESR_ALLOW_UNKNOWN_LAYOUT`), загрузить проверяемый сейв (по возможности свежую кампанию/отдельный слот; на populated-сейве также допустимо, с отдельной фиксацией). Ожидаемые маркеры: `PROFILE DYNAMIC layout (experimental)`, `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE` (на fresh campaign — с `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED`), `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `XP_SOURCE_FAILURE_MASK=0`, `XP_COMBINED` совпадает с known, UI-маркеры присутствуют.
4. Закрыть игру и выполнить `steam_bt17_manual_swap.ps1 -Action restore -Mode asi`. Проверить, что core вернулся к `846342...`, ASI на месте; сырой лог скопировать локально для анализа, в публичный репозиторий не выкладывать.

**Порядок для UE4SS:** повторить с `-Mode ue4ss` (helper уберёт ASI-загрузчик, добавит `ue4ss\Mods\ExpSystemRanks`, строку `ExpSystemRanks : 1` в `mods.txt` и manifest BT17). Ожидаются `ESR_ADAPTER=UE4SS`, hook-aware preflight, те же dynamic/known маркеры и UI; после закрытия игры — `-Action restore`.

Ограничения: helper не гарантирует, что Vortex не выполнит передеплой Steam во время теста; не нажимать Deploy/переключение профиля Vortex до завершения и восстановления. При появлении краха `UE4SS.dll` зафиксировать время/uptime и не путать его с ESR-076 (PDA-Shadow), который остаётся отложенным.

Примечание по forced-dynamic на Steam: переменные `ESR_ALLOW_UNKNOWN_LAYOUT`, `ESR_FORCE_DYNAMIC_LAYOUT`, `ESR_DISABLE_DYNAMIC_LAYOUT` сейчас не заданы ни в User, ни в Machine. Чтобы `ESR_FORCE_DYNAMIC_LAYOUT=1` попал в процесс игры, запускаемой через уже работающий Steam-клиент, переменную нужно выставить в User до полного перезапуска Steam (включая трей), затем запустить игру; после теста переменную снять и снова перезапустить Steam. Helper этого не делает автоматически (чтобы не менять окружение без явного действия владельца).

## 3. GAME-PASS / acceptance: что остаётся

| Блок | Что уже есть | Что остаётся / зависимость |
|---|---|---|
| ESR-075 / Issue #27 | BT17 реальные PASS GOG ASI и UE4SS на fresh campaign; закрыт | — |
| Issue #23 / ESR-072 | Stage 1–4 реализованы; Steam BT14 ASI/UE4SS forced dynamic PASS; GOG BT14/BT15/BT17 full-mods PASS; комментарий с BT17 обновлён | Steam 2.1.1 BT17 in-game подтверждение; критерий будущих неизвестных сборок (fail-closed для unknown empty quest map) |
| G01–G04 (T01–T09 × 4 комбинации) | Есть отдельные логи/маркеры known/forced dynamic, fresh-campaign BT17, UI/MCM/XP | Формальные игровые сценарии T01–T09 на допущенном SHA по каждой платформе/адаптеру; часть требует ручных действий/тестера |
| G05 / T11 / A07 / D01 | T11 alternative baseline материал подготовлен | Нужны оригинальная проблемная Steam-конфигурация/лог 551+frozen/Tick reject либо явное решение владельца о замене доказательства |
| A08 / D02 | — | Нужны авторитетные данные текущего игрока/кампании из поддерживаемого интерфейса/живой игры |
| T10 / P02 | 2ч reduced-profile hidden diagnostic PASS (100/101, без PDA-Shadow); `Measure-ESRProcess.ps1` self-test готов | Полный 101-модовый профиль блокирует отложенный PDA-Shadow RC1; нужны активные 100 reloads/deaths, 2ч+ soak, frametime p50/p95/p99, память/CPU/логи в равных условиях с 2.4/2.6 |
| Q05 | — | Адресные регрессии после A07–A09 и финальный полный прогон точного кандидата |
| R01 / R02 | BT17 pre-release ZIP проверены и опубликованы | Финальный SHA/архивы, GAME-PASS, явное одобрение владельца на выпуск |

## 4. Ближайшие действия без участия владельца

1. Подготовить точные команды/инструкцию для Steam BT17 (ASI/UE4SS), когда владелец выделит окно для ручного запуска; до этого Steam/Vortex не менять.
2. Сформировать компактный чек-лист GAME-PASS T01–T09 с указанием, какие пункты можно проверить автоматизированно/по логам, а какие требуют ручных действий; сохранить его в quality-документах.
3. Проверить, какие из старых открытых GitHub Issues (ESR-060…065 / #11–#16) можно корректно дополнить/закрыть по уже имеющимся доказательствам, не ослабляя критерии (ESR-061/063 зависят от разрешённого финального релизного прогона; ESR-062/064 требуют независимой повторной ревизии).
4. Держать ESR-076 (`PDA-Shadow RC1`) отложенным до решения владельца; полный 101-модовый T10/P02/GAME-PASS без этого не закрывать.


## ????????? ?????????? (2026-12-18)

- ???????? ???????? ??? Steam 2.1.1: BT17 ASI known (`asi-known-r6`) ? forced dynamic (`asi-forced-r5`), BT17 UE4SS known (`ue4ss-known-r1`) ? forced dynamic (`ue4ss-forced-r1`) ? **PASS** ?? ????????: `ESR Native Core 2.6.1 Battle Test 17`, ?????????? ???????, `PROFILE STEAM 2.1.1 layout` / `PROFILE DYNAMIC layout (experimental)`, MCM_SETTINGS_READY, LANGUAGE ru, SID_ALL_18_VERIFIED, XP_COMBINED 534 (?????????? ????), ? forced ? ??? dynamic probes active ? `XP_SOURCE_FAILURE_MASK=0`; ??????? ??? ???????? (????????? ????????). UI_DATA_READY/UI_NATIVE_OK ?? ???????????: ??? ?? ??????????, ????????????? Tab ?? ?????? PDA ? ??? ?? T08/UI GAME-PASS.
- Steam ? GOG ?????????????: Steam BT14 ASI core `846342...`, ASI/manifest/`mods.txt` SHA `0059e67f...`/`S2AE.cfg` SHA `bb0ec92e...`, ESR mod dir/backup/crash flag ???????????, Steam client ??????????? ? ??????? ESR-???????; GOG ?? ???????. ???????????: [2026-12-18-bt17-steam-211-in-game-visible.md](2026-12-18-bt17-steam-211-in-game-visible.md).
