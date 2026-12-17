# Battle Test 14 — ESR-073: dynamic opaque fallback для пустых наборов

**Дата:** 2026-12-17
**Кандидат:** ветка `candidate/2.6.1-battle-test-14`, SHA `de59b1dcc3162a2aa912a8c5bd3a0e007c12d4f3` (код dev `20138234e962102dcfe7a296d4535c0c94601a48`)
**Marker:** `ESR Native Core 2.6.1 Battle Test 14`
**Core SHA256:** `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4`
**Статус:** собран/проверен CI, pre-release `battle-test-14`; реальный BT14 лог ещё не получен. ESR-073 не CLOSED; GAME-PASS/релиз не присвоены.

## Что показал forced-dynamic лог BT13 (приватный, Steam Win64, 396 строк, 11:18:56, Core `621417ed...`)

`PROFILE DYNAMIC layout (experimental)`, env `ESR_ALLOW_UNKNOWN_LAYOUT=1`/`ESR_FORCE_DYNAMIC_LAYOUT=1` активны. Подтверждено исправным:
- аналитика: `ANALYTICS_KILL_PAIR_COUNT=4` → `ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED` → `ANALYTICS_DYNAMIC_ACTIVE`;
- blueprints: `BLUEPRINT_PAIR_COUNT=0` → `BLUEPRINT_LAYOUT_REFERENCE_VALIDATED` → `BLUEPRINT_DYNAMIC_ACTIVE`;
- external: `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE` (0x398/0x180);
- time: `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED` + `TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED`.
- Остаточная причина пустых виджетов: **`OPAQUE_CHAIN_PAIRS=0`** на каждом проходе; `opaque_done` не выставлялся → `table_select` оставался pending → `UI_DATA_PENDING`/`UI_ROW_MOUNT_DATA_READY=0`, нет `UI_DATA_READY`/`XP_COMBINED`. Причина та же, что с blueprints: на раннем сейве artifact/anomaly/rare-наборы могут быть пустыми, а `opaque_keys`/`opaque_rare` отвергали `count==0`.

## Исправление (`2013823`)

- `opaque_keys_map(..., allow_empty)` и `opaque_rare_map(..., allow_empty)` разрешают пустые карты, сохраняя проверки unresolved-ID / `AArtifact` для непустых.
- `opaque_reference_pair(o,&na,&nb)`: при `bp_live==0x5d8`, ровно одном static ref для `0x4e0` и `0x588`, валидных reference-картах (`0x4e0` артефакты, `0x530` rare/AArtifact, `0x588` аномалии; пустые допустимы, пересечение ключей запрещено) подтверждает reference-пару.
- `opaque_set_probe`: при `OPAQUE_CHAIN_PAIRS=0` и валидной reference-паре выбирает `0x4e0/0x588`, логирует `OPAQUE_CHAIN_LAYOUT_REFERENCE_VALIDATED` и после двух подтверждений — `OPAQUE_CHAIN_DYNAMIC_ACTIVE`; затем `table_select` должен выдать `TABLE_LAYOUT_DYNAMIC_ACTIVE`, XP закоммитится, UI получит `UI_DATA_READY`.

## CI и артефакты

- Dev `2013823`: audit [50009447773](https://github.com/1Hels/ExpSystemRanks/actions/runs/50009447773) jobs `154155042251`/`154155041881` SUCCESS; security [50009447833](https://github.com/1Hels/ExpSystemRanks/actions/runs/50009447833) jobs `154155042038`/`154155042529` SUCCESS; локально `probe.c` `-Wall -Wextra -Werror` PASS.
- BT14 CI: build [50009942924](https://github.com/1Hels/ExpSystemRanks/actions/runs/50009942924) job `154156757768` SUCCESS; audit [50009942943](https://github.com/1Hels/ExpSystemRanks/actions/runs/50009942943) jobs `154156758785`/`154156758146` SUCCESS; security [50009942947](https://github.com/1Hels/ExpSystemRanks/actions/runs/50009942947) jobs `154156758240`/`154156757833` SUCCESS; 672/0/0, 99 legacy, ownership/staging/clean rebuild PASS.
- ZIP проверены (`verify_vortex_archive` ASI 19/3, UE4SS 21/3; `verify_source_archive` 304 members / 1 757 205 bytes), pre-release: https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-14 ; публичные URL без авторизации проверены (HTTP 200, размеры/SHA256 совпадают). Локально: `C:\\Users\\РусланПК\\Downloads\\ESR-Battle-Test-14`.
- **ASI:** `ExpSystemRanks.ASI.2.6.1.Battle.Test.14.zip` — 756 108 байт, SHA256 `2295302e3bf1469a2cc5bd0ecdbd5377cf48851b268daea2b4cd5e29d38061e0` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-14/ExpSystemRanks.ASI.2.6.1.Battle.Test.14.zip
- **UE4SS:** `ExpSystemRanks.UE4SS.2.6.1.Battle.Test.14.zip` — 757 143 байт, SHA256 `65c25fb02d0e0e52b47320537b5dbb74d0590582080c147fecb31eff2a51f6b7` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-14/ExpSystemRanks.UE4SS.2.6.1.Battle.Test.14.zip
- **Source:** `ExpSystemRanks.2.6.1.Battle.Test.14.Source.zip` — 1 000 707 байт, SHA256 `08ddde50f015cd437e2194e36457c6fce4dd43ea02e89d34a35295b6082887bd` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-14/ExpSystemRanks.2.6.1.Battle.Test.14.Source.zip

## Ожидание

Установить ASI BT14 при уже включённых env-флагах (`ESR_ALLOW_UNKNOWN_LAYOUT=1`, `ESR_FORCE_DYNAMIC_LAYOUT=1`), перезапустить Steam/Vortex, запустить игру. Лог в `D:\\SteamLibrary\\steamapps\\common\\S.T.A.L.K.E.R. 2 Heart of Chornobyl\\Stalker2\\Binaries\\Win64\\ExpSystemRanks.log` проверяется локально. Ожидаемые маркеры: `OPAQUE_CHAIN_LAYOUT_REFERENCE_VALIDATED` → `OPAQUE_CHAIN_DYNAMIC_ACTIVE`, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `UI_DATA_READY`, `UI_RESULT=0`, `UI_NATIVE_OK`, `XP_STABLE_COMMIT`/`XP_COMBINED` и заполненные виджеты. ESR-073 не CLOSED; баллы 72/100, 70/75 (≈93%), стадия 4/7.
