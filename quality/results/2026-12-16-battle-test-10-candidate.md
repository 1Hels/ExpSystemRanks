# ESR 2.6.1 Battle Test 10 — поддержка Steam 2.1.1 (ESR-071)

**Дата:** 2026-12-16
**Ветка кандидата:** `candidate/2.6.1-battle-test-10`
**Commit SHA:** `cdff653a698312278224ae08091ba1eb093b80ae` (код `f0fbe43`, dev)
**Marker:** `ESR Native Core 2.6.1 Battle Test 10`
**Статус:** собран и проверен CI; реальный тест Steam 2.1.1 ASI/UE4SS ещё не выполнен. GAME-PASS не присвоен.

## Что изменено относительно BT9

- **ESR-071:** добавлен проверенный профиль **Steam 2.1.1** (`game_profiles.h`, `platform_profile.h`) с новым PE-отпечатком и адресным вектором; платформа определяется проверенным вектором, лог пишет `PROFILE STEAM 2.1.1 layout`.
- Добавлен третий FText ABI (`text_abi.h`, `text_lifecycle.inc`) для Steam 2.1.1, полученный из фактического установленного exe (сигнатуры, конструктор `FTextProperty`, vtable, `.pdata`-границы функций).
- Обновлены тесты профилей/native entry/FText/worker init и `quality/audit_runtime.py` (TEXT-08/09 по трём ABI); `summarize_game_log.py` понимает метку Steam 2.1.1.
- Всё остальное — код BT9 (`9e47a7c`), включая фикс ESR-070 и hook-aware ProcessEvent (ESR-069), кэши metadata/UI/manager (ESR-066/067/068). Профили GOG 2.1.0 и Steam 2.1.0 сохранены без изменений.

## CI

- Dev `f0fbe43`: audit [49853911435](https://github.com/1Hels/ExpSystemRanks/actions/runs/49853911435) jobs `153620369518`/`153620370116` SUCCESS; security [49853911145](https://github.com/1Hels/ExpSystemRanks/actions/runs/49853911145) jobs `153620368286`/`153620369089` SUCCESS; 672/0/0, 99 legacy.
- Кандидат BT10:
  - build [49854768075](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768075) job `153623392449` SUCCESS
  - audit [49854768276](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768276) jobs `153623394087`/`153623395391` SUCCESS
  - security [49854768135](https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768135) jobs `153623393913`/`153623392704` SUCCESS
  - 672/0/0; 99 legacy; ownership gate PASS; static 0 findings; staging/clean rebuild PASS; marker `ESR Native Core 2.6.1 Battle Test 10`.

## SHA256 бинарников

- `ExpSystemRanksASI.asi` — `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`
- `ESRNativeCore.dll` — `cd3503f6a1da980ebcc544590cda21d38ce62df580724f34ced4fd85b647ec7d`
- `DCRNativeMultiASI.dll` — `2e812fbb80e44e7708621a456ede290e28eb906c2aa34952930b8714cb277023`
- `ESRBootstrap.dll` — `4d9960652618c99f188640e57d96b61d6dfcd10b4c4a466ab4f29ae3ade08371`

## Артефакты

**Локально:** `C:\Users\РусланПК\Downloads\ESR-Battle-Test-10\`
- **ASI:** `ExpSystemRanks ASI 2.6.1 Battle Test 10.zip` — 744 638 байт, SHA256 `c946f0300a981609790bddc873cf0e7c00e16dbe34d25769ba3cef26a3ed714f`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768075/artifacts/17026018181
- **UE4SS:** `ExpSystemRanks UE4SS 2.6.1 Battle Test 10.zip` — 745 671 байт, SHA256 `6a9319ac0639cc1a0c93832a1a0a06e0f448202f1cd6cfe8f3dd185df3d90b85`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768075/artifacts/17027008856
- **Source:** `ExpSystemRanks 2.6.1 Battle Test 10 Source.zip` — 996 120 байт, SHA256 `45698f370274f1b3323649c4e8ac360ef821057f02395ea6cfbe059392eeecb5`  
  https://github.com/1Hels/ExpSystemRanks/actions/runs/49854768075/artifacts/17024909515

ZIP скачаны и сверены: SHA256/размеры совпали; `Stalker2/` в корне без вложенных ZIP (ASI 22, UE4SS 24 member); PE x64; маркер BT10; `verify_vortex_archive` PASS (ASI 19/3, UE4SS 21/3); `verify_source_archive` PASS (304 members / 1 740 585 bytes).

## Следующие тесты (Steam 2.1.1)

1. **Steam 2.1.1 ASI:** в Vortex удалить старую редакцию ESR (BT9), установить `ExpSystemRanks ASI 2.6.1 Battle Test 10.zip`. Запустить, загрузить игру, открыть/закрыть/снова открыть КПК, проверить MCM/виджеты/ранг. В логе ожидаются `ESR Native Core 2.6.1 Battle Test 10`, `ESR_ADAPTER=ASI`, `PROFILE STEAM 2.1.1 layout` (вместо `UNKNOWN_LAYOUT`), `UI_RESULT=0`, `UI_NATIVE_OK`, `XP_COMBINED` при наличии прогресса.
2. **Steam 2.1.1 UE4SS:** удалить ASI-редакцию ESR, установить `ExpSystemRanks UE4SS 2.6.1 Battle Test 10.zip`; глобальный UE4SS не трогать. Ожидаются `ESR_ADAPTER=UE4SS`, `PROFILE STEAM 2.1.1 layout`, `LAYOUT_ABI_PREFLIGHT_UNVERIFIED` (штатно из-за hook ProcessEvent), затем `DISCOVERY_OK ...`, `UI_RESULT=0`, `UI_NATIVE_OK`.
3. **GOG 2.1.0:** опционально повторить ASI/UE4SS BT10 для регрессии; BT9 GOG ASI+UE4SS уже подтверждены. GOG 2.1.0 профили не менялись.
4. Прислать оба лога Steam; после подтверждения ESR-071 можно закрывать, а матрицу — дополнять.

## Ограничения

GAME-PASS не присвоен. GOG 2.1.1 (если обновится) в этот профиль не входит — для него потребуется отдельный проверенный профиль. Остаточные не-блокирующие пункты ревью (identity-валидация кэшей UI/manager, lease-окно) остаются на финальную закалку. `Death Penalty` на Steam-тесте можно оставить 0/обычным, чтобы видеть обычный XP.


## Уточнение среды (2026-12-17)

- **GOG 2.1.0:** обновление до 2.1.1 не планируется; используется для регрессии (BT9 ASI/UE4SS PASS). GOG 2.1.1 в критерии текущего цикла не входит и не тестируется.
- **Steam 2.1.1:** лицензионная автообновляемая сборка — основной целевой стенд BT10 ASI/UE4SS. Если Steam обновится до следующей версии, потребуется новый проверенный профиль из актуального exe; `UNKNOWN_LAYOUT` в этом случае — ожидаемая защита, а не отказ BT10.

## Реальные логи Steam 2.1.1 ASI + UE4SS (2026-12-17) — PASS

Владелец прислал приватные логи BT10: `ExpSystemRanks — копия (3).log` = ASI (370 строк, 03:02:16), `ExpSystemRanks.log` = UE4SS (311 строк, 03:04:47; `UE4SS.log` v3.0.1, `Starting Lua mod 'ExpSystemRanks'`, bootstrap); установленный Core SHA256 `cd3503f6a1da980ebcc544590cda21d38ce62df580724f34ced4fd85b647ec7d` = BT10. Оба лога: `PROFILE STEAM 2.1.1 layout`, discovery/preflight (ASI 128/0 OK; UE4SS UNVERIFIED→DISCOVERY_OK), metadata завершён, `MCM_SETTINGS_READY`/`LANGUAGE ru`, managers 1/1/1, `DONE`, `SID_ALL_18_VERIFIED`, `XP_STABLE_COMMIT`/`XP_COMBINED` 534 (`preview_tier=1`, `next_threshold=2000`), `UI_NATIVE_21_ROW_OK`/`UI_LAYOUT_21_OK`/`UI_RESULT=0`/`UI_NATIVE_OK`, `MCM_CHANGED Unclassified NPC=80`→`MCM_SETTINGS_APPLIED=1`→`MCM_RECALC_COMMITTED=1`→XP 966 (kill 503/core 666), два открытия/два закрытия КПК с повторной привязкой и без cause=64. В ASI один `DISPATCH_RUNNING_OVERRUN`→`XP_CALLBACK_OVERRUN_READ_ONLY`→`XP_CALLBACK_OVERRUN_RECOVERED` (защитное восстановление, кандидат в T10/perf). **ESR-071 GAME-VERIFIED на Steam 2.1.1 ASI+UE4SS, Issue #22 закрыт.** GOG 2.1.0 на BT10 в реальной игре NOT RUN (опционально, профиль не менялся). Полный отчёт: [2026-12-17-battle-test-10-steam-2-1-1-real-logs.md](2026-12-17-battle-test-10-steam-2-1-1-real-logs.md).
