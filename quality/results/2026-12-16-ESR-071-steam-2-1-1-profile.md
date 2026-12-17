# ESR-071 — Steam 2.1.1: UNKNOWN_LAYOUT и добавление проверенного профиля

**Дата:** 2026-12-16
**Дефект:** ESR-071 (P1), [Issue #22](https://github.com/1Hels/ExpSystemRanks/issues/22)
**Код исправления:** `f0fbe43f3d18bab712bcc8dc84b1a893564a3b14` (dev `dev/2.6.1-quality-audit`)
**Кандидат:** Battle Test 10, ветка `candidate/2.6.1-battle-test-10`, SHA `cdff653a698312278224ae08091ba1eb093b80ae`
**Статус:** исправлено в источнике, dev CI зелёный, кандидат BT10 собран/проверен; реальный тест Steam 2.1.1 ASI/UE4SS ещё не выполнен. Не CLOSED.

## Наблюдение

Владелец сообщил «не работает стим версия» и приложил приватные логи Steam-запусков Battle Test 9 (ASI и UE4SS; установленный `ESRNativeCore.dll` SHA256 `31d30023...`). В обоих логах:

- заголовок `ESR Native Core 2.6.1 Battle Test 9`, адаптер ASI/UE4SS;
- полный discovery: все сигнатуры найдены, `DISCOVERY_UNREADABLE_BLOCKS=0`, `LAYOUT_OBJECT_ARRAY_OK`;
- в ASI: `LAYOUT_ABI_PREFLIGHT_OK` (`LAYOUT_ABI_CLASS_BACKLINKS=128`, `LAYOUT_ABI_CLASS_REJECTS=0`);
- в UE4SS: `LAYOUT_ABI_PREFLIGHT_UNVERIFIED` (ожидаемо: `HookUObjectProcessEvent` меняет пролог `ProcessEvent`);
- затем в обоих: `DISCOVERY_OK; UNKNOWN_LAYOUT read-only; active ESR disabled`, без `PROFILE ... layout`, MCM/UI/XP не запускаются.

Среда: Steam-версия игры обновлена до **2.1.1** (подтверждено `S2AE.log`: `Supported version: 2.1.0; detected version: 2.1.1`; исполняемый файл изменён 2026-12-15). GOG-версия остаётся 2.1.0. В более старом логе Steam (`ESR Native Core 2.6; early XP...`) картина та же — Steam 2.1.1 ранее не поддерживался.

## Причина (CODE)

- В `ExpSystemRanks_ASI_2.4/Source/game_profiles.h` хранились точные PE-отпечатки и векторы только для **GOG 2.1.0** и **Steam 2.1.0**.
- В Steam 2.1.1 изменился PE-отпечаток и сместилась часть адресного вектора (часть функций осталась на прежних RVA, часть сдвинулась). Динамический резолвер нашёл все сигнатуры уникально, read-only ABI preflight в ASI прошёл, но `ed_known_layout()` не нашёл известный профиль, поэтому `layout_activation(0)` оставлял runtime в read-only диагностическом режиме.
- `platform_profile.h` и `text_abi.h` также содержали только два профиля (GOG/Steam 2.1.0). FText ABI содержит точные RVA и байты функций, поэтому для 2.1.1 его нужно было получить из фактического исполняемого файла, а не переиспользовать старый.

## Исправление

- `game_profiles.h`: добавлен третий проверенный профиль **Steam 2.1.1** — PE-отпечаток (size of image / timestamp / checksum) и полный вектор `gobj/gmalloc/fname/process/tick/sid/quest/quest_ins`, полученный динамическим резолвером на установленном Steam 2.1.1 exe и сверенный с его PE-секциями и сигнатурами. `GAME_PROFILE_COUNT` вместо жёсткой двойки; добавлены `profile_platform()` (GOG=1, Steam=2) и `profile_log_label()` (`PROFILE GOG 2.1 layout`, `PROFILE STEAM 2.1 layout`, `PROFILE STEAM 2.1.1 layout`).
- `platform_profile.h`: PE-отпечаток Steam 2.1.1 отнесён к платформе Steam (2), как и Steam 2.1.0; GOG-отпечаток остаётся 1.
- `probe.c`: `worker_initialize()` берёт платформу и точную строку профиля из проверенного вектора; при неизвестном профиле отклоняет активацию.
- `text_abi.h`: добавлен третий `TextAbi` для Steam 2.1.1 с точными RVA `fieldclass/vt/init/destroy/convert` и полными байтами функций `init` (270 байт), `destroy` (67 байт, совпадает с прежними сборками), `convert` (192 байта). Значения получены из Steam 2.1.1 exe: `FTextProperty::StaticClass()`/конструктор задают `fieldclass` и vtable, слоты vtable `+0x148`/`+0x160` указывают на `destroy`/`init`, границы функций совпадают с `.pdata` (`270/67/192` байта). Суммарный `_Static_assert` обновлён на три профиля.
- `text_lifecycle.inc`: выбор FText ABI по проверенному профилю (`game_profiles[2]` → `text_abis[2]`), неизвестный профиль отклоняется.
- `quality/summarize_game_log.py`: распознаёт `PROFILE STEAM 2.1.1 layout` как Steam.
- Тесты обновлены: `test_game_profiles.c` (3 профиля, платформа, метки, негативные отпечатки/векторы), `test_native_entry.py` (все 3 профиля, hook ProcessEvent для 2.1.1, негативные профили), `test_text_lifecycle.py` (3 ABI + неизвестный профиль; baseline сохранён), `test_worker_init.py` (mock helper'ов), `quality/audit_runtime.py` (`TEXT-08/09` по 3 ABI).

## Проверка

**Локально (host, Windows clang):**
- `test_game_profiles.c`, `test_layout_activation.c` — PASS.
- `test_native_entry.py`, `test_text_lifecycle.py`, `test_worker_init.py`, `test_ui_set_continuity.py`, `test_ui_anchor.py`, `test_active_view.py`, `test_metadata_scan.py`, `test_f7.py` — PASS.
- `probe.c` боевая компиляция с `-Wall -Wextra -Werror` — PASS.
- `summarize_game_log.py --self-test`, `summarize_perf_log.py --self-test` — PASS.

**Dev CI (`f0fbe43`):**
- audit [49853911435](https://github.com/1Hels/ExpSystemRanks/actions/runs/49853911435), jobs `153620369518` / `153620370116` — SUCCESS; `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`; `PASS three exact PE profiles...`; `PASS TEXT-08`/`TEXT-09`; 99 legacy; static 0 findings; ownership gate PASS.
- security [49853911145](https://github.com/1Hels/ExpSystemRanks/actions/runs/49853911145), jobs `153620368286` / `153620369089` — SUCCESS.

**Кандидат Battle Test 10 (`cdff653`):**
- build [49854768075](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768075), job `153623392449` — SUCCESS.
- audit [49854768276](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768276), jobs `153623394087` / `153623395391` — SUCCESS.
- security [49854768135](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768135), jobs `153623393913` / `153623392704` — SUCCESS.
- 672/0/0, 99 legacy; ownership/staging/clean rebuild PASS; marker `ESR Native Core 2.6.1 Battle Test 10`; Core SHA256 `cd3503f6a1da980ebcc544590cda21d38ce62df580724f34ced4fd85b647ec7d`.

## Критерий закрытия

Реальные логи Steam 2.1.1 **ASI и UE4SS** на Battle Test 10: `PROFILE STEAM 2.1.1 layout`, discovery/preflight, MCM/UI/XP/ранг работают; закрытие/открытие КПК без cause=64; отсутствие регрессии на GOG 2.1.0 (BT9 GOG ASI+UE4SS уже PASS). До этого ESR-071 остаётся открытым; GAME-PASS/релиз не присвоены.

## Обновление 2026-12-17 — ESR-071 закрыт

Владелец прислал приватные логи BT10 Steam 2.1.1 ASI (`ExpSystemRanks — копия (3).log`, 370 строк) и UE4SS (`ExpSystemRanks.log`, 311 строк; `UE4SS.log` v3.0.1 + Lua-мод `ExpSystemRanks`); установленный Core SHA256 `cd3503f6a1da980ebcc544590cda21d38ce62df580724f34ced4fd85b647ec7d` = BT10. Оба лога: `PROFILE STEAM 2.1.1 layout`, discovery/preflight (ASI 128/0 OK; UE4SS UNVERIFIED→DISCOVERY_OK), metadata, `MCM_SETTINGS_READY`/`LANGUAGE ru`, managers 1/1/1, `DONE`, `SID_ALL_18_VERIFIED`, `XP_STABLE_COMMIT`/`XP_COMBINED` 534, `UI_NATIVE_21_ROW_OK`/`UI_LAYOUT_21_OK`/`UI_RESULT=0`/`UI_NATIVE_OK`, `MCM_CHANGED Unclassified NPC=80`→XP 966, 2 открытия/2 закрытия КПК без cause=64. ESR-071 **GAME-VERIFIED на Steam 2.1.1 ASI+UE4SS**, Issue #22 закрыт; отчёт [2026-12-17-battle-test-10-steam-2-1-1-real-logs.md](2026-12-17-battle-test-10-steam-2-1-1-real-logs.md). Полный GAME-PASS T01–T09 и релиз по-прежнему не присвоены.
