# BT17 Steam 2.1.1: ручная сессия владельца — КПК/UI и MCM/ранги (2026-12-18)

**Кандидат:** Battle Test 17 (core `b6a7daa2bce8d3a7fe3734543f4345967e6e8a5a98c588348a6373b4804283f6`, Steam 2.1.1 ASI).
**Активный профиль:** 100/101 модов (экспериментальный `PDA-Shadow RC1` временно выключен по решению владельца; `NoTutorialTab` и остальные моды включены).
**Формат:** видимый ручной запуск владельца; локальный рекордер писал экран (376 JPEG-кадров, 1.5 с) и копировал логи. Сессия: 641.28 с; приватный ESR-лог 951 строка (23 953 байт); сырые скриншоты/логи остаются локально в `%TEMP%\\opencode\\esr_manual_session_2026-12-18` и в публичный репозиторий не добавляются. GOG в этой сессии не запускался (его лог не менялся).

## Что зафиксировано

### 1. КПК/UI (частичное evidence для T08; не полный T08 GAME-PASS)

- Первое открытие КПК: `UI_PDA_ACTIVE_VIEW`, `UI_PDA_VIEW_OPEN_AT_MS=244446078`, `UI_AUTO_PAGE_FOUND`, `UI_AUTO_BOUND widget tree`, `UI_PAGE_BOUND_AT_MS=244448937`, `UI_PAGE_BOUND_DATA_READY=1`, `UI_PDA_ACTIVE_PAGE_BOUND`, `UI_DATA_READY`, `UI_DATA_AT_MS`, `UI_TEXT_READY_BEFORE_ATTACH`, `UI_TEXT_REBOUND_AFTER_ATTACH`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_AT_MS`, `UI_ROW_MOUNT_DATA_READY=1`, `UI_ICON_IMPORTED_INDEX`/`UI_ICON_CUSTOM_SET` (включая 1 и 9), `UI_LAYOUT_WEAPON_TARGET=515`, `UI_LAYOUT_MUTANTS_TARGET=479`, `UI_LAYOUT_21_OK`, `UI_LAYOUT_READY_ON_MOUNT=1`, `UI_RESULT=0`, `UI_NATIVE_OK`; закрытие — `UI_PDA_VIEW_CLOSED`.
- Второе открытие/закрытие в конце сессии: `UI_PDA_ACTIVE_VIEW`, `UI_PDA_VIEW_OPEN_AT_MS=244532296`, `UI_AUTO_PAGE_FOUND`, `UI_AUTO_BOUND widget tree`, `UI_PDA_ACTIVE_PAGE_BOUND`, `UI_PDA_VIEW_CLOSED`.
- Итого за сессию: `UI_DATA_READY` 14, `UI_DATA_PENDING` 13, `UI_RESULT=0` 27, `UI_NATIVE_OK` 27, `UI_PDA_VIEW_CLOSED` 2, `UI_PDA_ACTIVE_PAGE_BOUND` 2. При каждой смене MCM: `UI_DATA_PENDING` → `MCM_RECALC` → `UI_DATA_READY` → `UI_RESULT=0`/`UI_NATIVE_OK`.
- Скриншоты подтверждают игровой экран/меню и КПК (локально); визуальное содержимое строк ESR проверено владельцем в ходе сессии; отдельный полный T08 (деньги/blueprints при открытом КПК, locale/размеры, многократные reload, другие PDA-моды) ещё не выполнялся.

### 2. MCM: 18 изменённых настроек, 13 применений и 13 перерасчётов (частичное evidence для T05)

Изменено (в порядке применения):
`Unclassified NPC=80`, `Headshot=40`, `Main Quest=1000`, `Side Quest=400`, `Artifact Found=600`, `Anomaly Discovery=80`, `Region Discovery=800`, `Location Discovery=200`, `Hub Discovery=400`, `Time in Zone (per Hour)=200`, `Death Penalty=10`, `Trainee=200`, `Experienced=300`, `Professional=500`, `Veteran=800`, `Expert=1200`, `Master=1700`, `Legend=2400`.

- Каждое применение: `MCM_CHANGED ...` → `MCM_SETTINGS_APPLIED=N` → `UI_DATA_PENDING` → `MCM_RECALC_BEGIN=N` → `XP_COMBINED` (новые значения) → `MCM_RECALC_COMMITTED=N` → `UI_DATA_READY` → `UI_RESULT=0` → `UI_NATIVE_OK`. Всего 13 применений/13 `MCM_RECALC_COMMITTED`; `MCM_ROWS=175`, `MCM_CURRENT=47`, `MCM_LEGACY=0`, `MCM_CLEAN_NO_LEGACY_ROWS`, `SETTINGS_SOURCE verified_mcm`.
- Настройки без ненулевого вклада на этом сейве (`Hub Discovery`, `Time in Zone`) применились и пересчитались без изменения XP (hubs=0, hours=0 — ожидаемо).
- **Death Penalty=10:** перерасчёт дал `death_penalty_total=10`, `total_xp_candidate=5096` (было 5106), `DEATH_SELECTED_SLOT=2`, `DEATH_COUNT=1`, `DEATH_BINDING_READY`; перед этим был кратковременный штатный `XP_HOLD death reader pending`, затем восстановление и коммит.
- **Ранги/пороги:** после изменения порогов `preview_tier` прошёл 1→2→3→4→5→6→8; `next_threshold` менялся 2000→3000→5000→8000→12000→17000 (на tier 8 порога следующего ранга нет). Дополнительно в логе: `rank_before=2`, `actual_game_rank=3`, `target_game_rank=3`, `rank_command_sent=1`, `RANK_SYNC_OK` (синхронизация игрового ранга вверх).
- **XP-эволюция:** старт `534` (`kill_xp=71`, `core_xp=234`) → `966` → `1182` → `2082` (tier 2) → `3162` (tier 3) → `3306` → `5106` (tier 4) → `5096` (tier 4, penalty 10) → `5096` (tier 5) → `5096` (tier 6) → `5096` (tier 8). Всего 14 блоков `XP_COMBINED`.
- Фатальных/краш-ошибок ESR нет; в конце сессии при выходе — штатные `XP_HOLD player context changed or unavailable` / `METADATA_PASS_REJECT object metadata unavailable`.

## Ограничения и что осталось

- Это сильные частичные игровые доказательства T05/T06/T07/T08 на BT17 Steam 2.1.1 ASI, но **не полный GAME-PASS**: не проверялись невалидные значения/пороги MCM и сохранение после перезапуска; не проверялся полный набор T06 (все 8 уровней + 4 игровых ранга вверх/вниз контролируемо); T07 (смерть/перезагрузка/смена кампаний) не выполнялся; T08 — без полного набора условий; UE4SS-ручная сессия не выполнялась.
- MCM-настройки, изменённые владельцем, сохранились в Steam-сейве (18 значений, включая Death Penalty=10 и пороги рангов); при необходимости владелец вернёт их вручную/из резервной копии сейва.
- После сессии оба клиента восстановлены на BT14 ASI core `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4` (backup-каталоги BT17 удалены), `PDA-Shadow` остаётся выключенным в активном 100-модовом профиле (`PDALifecycleProbe : 0`, папка в `ue4ss\\Mods.disabled\\PDALifecycleProbe`, оригинал `mods.txt` в `.esr_pda_off_orig`); процессов игры нет, crash flag отсутствует, Steam-клиент в чистом окружении. Vortex Deploy не выполнялся.
- Прогресс/баллы без изменений: 72/100, 70/75 (≈93%), стадия 4/7.
