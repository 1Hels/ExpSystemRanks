# Battle Test 13 — ESR-073: dynamic blueprints с пустым acquired-набором

**Дата:** 2026-12-17
**Кандидат:** ветка `candidate/2.6.1-battle-test-13`, SHA `ebe8078f730755424030eae11f9d57d926accbd2` (код dev `c5d08928e0646abef40814fff1b16987a6812540`)
**Marker:** `ESR Native Core 2.6.1 Battle Test 13`
**Core SHA256:** `621417edb8edd0d1e4d894505e2fe932fb6801ba8396d45847d8cc84663e184d`
**Статус:** собран и проверен CI, опубликован pre-release `battle-test-13`; реальный forced-dynamic лог BT13 ещё не получен. ESR-073 не закрыт; GAME-PASS/релиз не присвоены.

## Что показал forced-dynamic лог BT12

Приватный лог Steam 2.1.1 ASI (495 строк, 09:57:13, установленный Core `c62c8972...` = BT12, env `ESR_ALLOW_UNKNOWN_LAYOUT=1` + `ESR_FORCE_DYNAMIC_LAYOUT=1`): `PROFILE DYNAMIC layout (experimental)`, `DISCOVERY_OK; DYNAMIC_LAYOUT forced experiment...`. Исправления BT12 сработали:
- `ANALYTICS_KILL_PAIR_COUNT=4` → `ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED` → `ANALYTICS_DYNAMIC_ACTIVE`;
- `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_PENDING` → `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED`, `TimeManager` — `TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED`;
- `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE` (quest `0x398`, map `0x180`).
- Но `BLUEPRINT_PAIR_COUNT=0` повторялось на каждом проходе; `bp_active` не устанавливался → `table_select` не получал полного подтверждения → `XP_WAIT_REASON table layout or external ABI pending`, `UI_DATA_PENDING`, `UI_ROW_MOUNT_DATA_READY=0`, нет `UI_DATA_READY`/`XP_COMBINED`; виджеты снова пустые (владелец: «без изменений»). Fail-closed снова не допустил неверных данных/краша.

**Причина:** `bp_read` отвергал пустой набор (`count==0`). На раннем сейве acquired-набор blueprints может быть пустым, поэтому динамический probe не мог найти пару «acquired ⊂ catalog»; reference-пара `0x5d8/0x140` не проверялась.

## Исправление (`c5d0892`)

- `bp_read_map(..., allow_empty)` разрешает пустой acquired-набор (0 записей), сохраняя проверку `Blueprint_` для непустых записей; `bp_read` остаётся непустым для поиска динамических пар.
- `bp_reference_pair(o)`: проверяет reference-каталог `0x140` (непустой, все ключи `Blueprint_`) и acquired `0x5d8` (пустой или подмножество каталога).
- `blueprint_probe`: при `BLUEPRINT_PAIR_COUNT=0` и валидной reference-паре выбирает `0x5d8/0x140`, логирует `BLUEPRINT_LAYOUT_REFERENCE_VALIDATED` и после двух подтверждений активирует `bp_active`/`bp_live`; уникальная смещённая пара и disambiguation при нескольких парах сохранены.
- Декларации `bp_a/bp_b` перенесены выше `bp_read_map` (локальная ошибка компиляции исправлена до коммита).

## CI и артефакты

- Dev `c5d0892`: audit [49996562837](https://github.com/1Hels/ExpSystemRanks/actions/runs/49996562837) jobs `154112550091`/`154112551010` SUCCESS; security [49996562527](https://github.com/1Hels/ExpSystemRanks/actions/runs/49996562527) jobs `154112548361`/`154112548858` SUCCESS; локально `probe.c` `-Wall -Wextra -Werror` PASS.
- Кандидат BT13: build [49997061725](https://github.com/1Hels/ExpSystemRanks/actions/runs/49997061725) job `154114136467` SUCCESS; audit [49997061740](https://github.com/1Hels/ExpSystemRanks/actions/runs/49997061740) jobs `154114136337`/`154114136876` SUCCESS; security [49997061699](https://github.com/1Hels/ExpSystemRanks/actions/runs/49997061699) jobs `154114135968`/`154114136452` SUCCESS; 672/0/0, 99 legacy, ownership/staging/clean rebuild PASS; marker BT13.
- ZIP проверены (`verify_vortex_archive`: ASI 19/3, UE4SS 21/3; `verify_source_archive`: 304 members / 1 756 143 bytes), опубликованы в pre-release `battle-test-13`: https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-13 ; публичные URL без авторизации проверены (HTTP 200, размеры/SHA256 совпадают). Локально: `C:\\Users\\РусланПК\\Downloads\\ESR-Battle-Test-13`.

- **ASI:** `ExpSystemRanks.ASI.2.6.1.Battle.Test.13.zip` — 755 481 байт, SHA256 `77d9b4e45b46a776c10e9f2346879610fab61dde0f63b3c072328dcfbf56e9fc` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-13/ExpSystemRanks.ASI.2.6.1.Battle.Test.13.zip
- **UE4SS:** `ExpSystemRanks.UE4SS.2.6.1.Battle.Test.13.zip` — 756 514 байт, SHA256 `1f262029c28e5d636904fd30ce724747cce5df5378c390962211296799d5b041` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-13/ExpSystemRanks.UE4SS.2.6.1.Battle.Test.13.zip
- **Source:** `ExpSystemRanks.2.6.1.Battle.Test.13.Source.zip` — 1 000 412 байт, SHA256 `c571788216d2bb1efe1f20cfe4d3990ae97ad5ccff0a99ff7b86dc7b50667b41` — https://github.com/1Hels/ExpSystemRanks/releases/download/battle-test-13/ExpSystemRanks.2.6.1.Battle.Test.13.Source.zip

## Следующий шаг

Владелец: установить ASI BT13 (env-переменные `ESR_ALLOW_UNKNOWN_LAYOUT=1` и `ESR_FORCE_DYNAMIC_LAYOUT=1` уже выставлены в User-окружении; перезапустить Steam/Vortex) и запустить игру. Лог `ExpSystemRanks.log` в `D:\\SteamLibrary\\steamapps\\common\\S.T.A.L.K.E.R. 2 Heart of Chornobyl\\Stalker2\\Binaries\\Win64` будет проверен локально без пересылки. Ожидаемые маркеры BT13: `PROFILE DYNAMIC layout (experimental)`, `ANALYTICS_DYNAMIC_ACTIVE`, `BLUEPRINT_LAYOUT_REFERENCE_VALIDATED` → `BLUEPRINT_DYNAMIC_ACTIVE`, `OPAQUE_CHAIN_DYNAMIC_ACTIVE` (или иной конкретный кандидат/ошибка), `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`, `TIME_LAYOUT_*`, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `UI_DATA_READY`, `UI_RESULT=0`, `UI_NATIVE_OK`, `XP_COMBINED`. После проверки снять env-переменные. ESR-073 не CLOSED до подтверждения; баллы 72/100, 70/75 (≈93%), стадия 4/7.
