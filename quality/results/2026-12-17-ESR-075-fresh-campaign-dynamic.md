# ESR-075 — forced-dynamic на новой кампании (0 завершённых квестов): фикс и Battle Test 16

**Дата:** 2026-12-17
**Задача:** ESR-075, [Issue #27](https://github.com/1Hels/ExpSystemRanks/issues/27)
**Исправление (dev):** `7a2c4d6` (первая попытка) → `50a0d695517449c745834379c327f301ec0c8e22` (рабочая)
**Кандидат:** Battle Test 16, ветка `candidate/2.6.1-battle-test-16`, SHA `fc9e8b7c6c7ceb6c82ab421d57ce3c7080f7faec`
**Статус:** исправление в источнике, dev CI и BT16 CI/архивы проверены; реальный GOG fresh-campaign dynamic-прогон BT16 ещё не выполнен (ожидается после завершения фонового 2ч soak). ESR-075 НЕ CLOSED; GAME-PASS/релиз не присвоены.

## Наблюдение (BT15 UE4SS full mods, новая кампания GOG)

- Владелец создал новую кампанию во 2-м слоте GOG. Автоматический hidden-desktop прогон BT15 UE4SS full mods с `ESR_FORCE_DYNAMIC_LAYOUT=1` (495-строчный приватный лог) дал: `PROFILE DYNAMIC layout (experimental)`, `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, time confirmed, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `SID_ALL_18_VERIFIED`; но `EXTERNAL_LAYOUT_UNVERIFIED` повторялся: `EXTERNAL_QUEST_CANDIDATES=0`, `EXTERNAL_MAP_CANDIDATES=1` (locations=2/hubs=0/regions=1). Итог: `XP_SOURCE_MASK=2`, `XP_SOURCE_FAILURE_MASK=80`, `XP_WAIT_REASON missing source`, нет `XP_COMBINED`, UI остаётся `UI_DATA_PENDING`/`UI_ROW_MOUNT_DATA_READY=0`.
- Причина (CODE): dynamic `external_layout_probe` ищет только непустые quest-карты и требует кандидат с завершёнными квестами (`out[0]+out[1]>0`); на новой кампании карта квестов пуста → кандидата нет → `external_observe_ex` не активируется → missing quest source блокирует весь XP. Known-профиль на той же новой кампании работает (в логе владельца `main_quests=0`, kill_xp 0→8→16→24, XP 176→236, UI_DATA_READY/UI_RESULT=0).

## Исправление

- `probe.c`: в dynamic `external_layout_probe`, если `qc==0`, map-кандидат единственный (`mc==1`) и адресный вектор соответствует известному профилю (`ed_known_layout(&dynamic_profile)!=0`), проверяется точная reference-карта квестов `0x398` как валидная пустая TMap-форма (`n=0`, bits=0, free=0, cap<=4096, `quests_at(...,0x398,0)`) — только тогда подставляется `qo=0x398`, `qc=1` с нулевыми main/side и логом `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED`; иначе поведение остаётся fail-closed. Для действительно неизвестного будущего layout с пустой картой квестов исправление пока не ослабляет gate (потребуется отдельная проверка/расширение при появлении такой сборки).
- Первая попытка `7a2c4d6` ошибочно ссылалась на объявленные позже `analytics_live`/`bp_active`/`opaque_done`; локальная компиляция `probe.c -Werror` упала (undeclared identifiers). Исправлено в `50a0d69` через доступный `ed_known_layout(&dynamic_profile)`; локально `probe.c -Werror` PASS, `test_external_layout_policy.c` PASS. Первая неудачная попытка сохранена в истории.
- Dev CI `50a0d69`: audit [50072581876](https://github.com/1Hels/ExpSystemRanks/actions/runs/50072581876) jobs `154371706764`/`154371707645` SUCCESS; security [50072581851](https://github.com/1Hels/ExpSystemRanks/actions/runs/50072581851) jobs `154371706184`/`154371706854` SUCCESS.

## Battle Test 16

- CI: build [50073159335](https://github.com/1Hels/ExpSystemRanks/actions/runs/50073159335) job `154373745555` SUCCESS; audit [50073159530](https://github.com/1Hels/ExpSystemRanks/actions/runs/50073159530) jobs `154373746485`/`154373746194` SUCCESS (672/0/0); security [50073168372](https://github.com/1Hels/ExpSystemRanks/actions/runs/50073168372) jobs `154373778676`/`154373778517` SUCCESS.
- Marker `ESR Native Core 2.6.1 Battle Test 16`; Core SHA256 `09486cc9c0220d88a52d3a78488fe85f3482880a848ed14c26e0b97a55507cb0`.
- ZIP проверены `verify_vortex_archive` (ASI 19/3, UE4SS 21/3) и `verify_source_archive` (304 members, 1 759 499 bytes); pre-release `battle-test-16`; публичные ссылки без авторизации проверены HTTP 200 (размеры/SHA256 совпадают); локально `Downloads\ESR-Battle-Test-16`.
- **ASI:** `ExpSystemRanks.ASI.2.6.1.Battle.Test.16.zip` — 756 489 байт, SHA256 `439dae327694d5f7d61c51f8f75d99602e75d522be70d72aaaabf7da98988011` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-16/ExpSystemRanks.ASI.2.6.1.Battle.Test.16.zip
- **UE4SS:** `ExpSystemRanks.UE4SS.2.6.1.Battle.Test.16.zip` — 757 525 байт, SHA256 `23748ed5379d1df6f6298618449b6f21189147a47bc4ee1ae21112f762b33cd8` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-16/ExpSystemRanks.UE4SS.2.6.1.Battle.Test.16.zip
- **Source:** `ExpSystemRanks.2.6.1.Battle.Test.16.Source.zip` — 1 001 437 байт, SHA256 `a11176ffc906c84e131996a53a6557ffcb76f37bf57f242b59d1a5fed5db5996` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-16/ExpSystemRanks.2.6.1.Battle.Test.16.Source.zip

## Ожидается

1. Реальный hidden-desktop прогон BT16 GOG fresh-campaign forced dynamic (полный набор модов): ожидаются `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED`, `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, `XP_SOURCE_FAILURE_MASK=0`, `XP_COMBINED`, `UI_DATA_READY`/`UI_RESULT=0`/`UI_NATIVE_OK`; после PASS закрыть Issue #27.
2. 2-часовой фоновый soak GOG BT15 ASI known full-mods на новой кампании (запущен; сбор `Measure-ESRProcess.ps1`, интервал 5 с) — результаты и метрики будут добавлены отдельным отчётом; это soak/стабильность, не полный T10.
3. Steam BT15 in-game: видимые попытки не подтвердили загрузку сейва/XP под автоматизацией; файлы Steam возвращены к BT14 ASI, Steam BT15 остаётся NOT RUN до ручного запуска/согласования.

**Прогресс:** 72/100 → 72/100; 70/75 без изменения; стадия 4/7; рекомендуемый уровень размышлений — high. BT16 — внутренний pre-release, не финальный релиз.


## ?????????? (2026-12-17): BT16 FAIL, BT17 PASS (ASI + UE4SS), Issue #27 CLOSED

- **BT16 (`fc9e8b7`, core `09486cc9...`) ? FAIL ? ???????? fresh-campaign ?????:** ASI forced dynamic GOG 2.1.0 full-mods ?? ????? ???????? (hidden desktop) ????? ??? `EXTERNAL_LAYOUT_UNVERIFIED` ??? `EXTERNAL_QUEST_CANDIDATES=1`: ????? ??????? ???????? ????????, ?? ????????????? ?????? (`n>0`, ??????????? 0), ??????? ???????? `n==0` ?? ???????????; XP/UI data ???????????, `XP_SOURCE_FAILURE_MASK=512`. BT16 ?? ????????????; release notes `battle-test-16` ????????? ??????????????? ? ???????.
- **??????????? dev `fa4b75f1d9da75e57917000cd413179436f0d0e3`:** ??? `qc==0`, `mc==1`, `ed_known_layout(&dynamic_profile)!=0` ??????????? ?????? reference-????? `0x398` ? `quests_at(...,0,0)` ? ???????? ???????????? main/side (`qv0[0]==0&&qv0[1]==0`), ??? `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED`; ????? fail-closed. ???????? `probe.c -Werror`/policy PASS; dev CI audit `50076618320`/security `50076618357` SUCCESS.
- **BT17 (`candidate/2.6.1-battle-test-17`, `639ae64d6651fac6630bf805f9035a64b57438f5`, core `b6a7daa2...`):** CI build `50077331997` / audit `50077332092` (672/0/0) / security `50077331946` SUCCESS; ZIP ????????? ? ???????????? pre-release `battle-test-17`, ????????? ?????? HTTP 200.
- **PASS ASI (GOG 2.1.0 full-mods forced dynamic fresh campaign, hidden desktop, 105 ?, 394 ??????):** `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED` ? `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, ??? dynamic probes ???????, `XP_SOURCE_FAILURE_MASK=0`, `XP_COMBINED` (`kill_xp=24`, `total_xp_candidate=236`, `main_quests=0`, `side_quests=0`, `locations=2`, `hubs=0`, `regions=1`, `preview_tier=1`, `next_threshold=2000`), `UI_DATA_READY`/`UI_RESULT=0`/`UI_NATIVE_OK`/?????? 1. ???? ????????? ?? ????????; GOG ???????????? ? BT14 ASI.
- **PASS UE4SS (???????? ??????? ????????????, hidden desktop, 100 ?, 374 ??????):** `EXTERNAL_LAYOUT_EMPTY_REFERENCE_VALIDATED` ? `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, ??? probes ???????, `XP_SOURCE_FAILURE_MASK=0`, ?? ?? ???????? `XP_COMBINED` (236), `UI_DATA_READY`; ? ???? ????? `UI_LAYOUT_21_OK`, `UI_RESULT=0`, `UI_NATIVE_OK` ? ?????????????? `XP_CALLBACK_OVERRUN_READ_ONLY` ? `XP_CALLBACK_OVERRUN_RECOVERED`. ?????? ????????? ?????? ?? ?????????? `XP_COMBINED`; GOG ???????????? ? BT14 ASI.
- **????????:** [Issue #27](https://github.com/1Hels/ExpSystemRanks/issues/27) CLOSED ?? PASS BT17 ? ????? ?????????????. ?????? ????? ? soak/ESR-076: [2026-12-17-bt17-fresh-campaign-pass-and-soak-crash.md](2026-12-17-bt17-fresh-campaign-pass-and-soak-crash.md). ????? ??? ?????????: 72/100, 70/75, ?????? 4/7.
