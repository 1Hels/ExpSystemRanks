# ESR-060 — путь CI-триггера не покрывает упаковываемые ASI-ресурсы

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `a22e80cb1b8689ebb0a3d8a2ec598bcc89ef0944`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (CI 49746189556); не CLOSED (фактический asset-only push не выполнялся)
**Приоритет:** P1 для шлюза доказательств и упаковки; это не игровой runtime-дефект
**Issue:** [#11](https://github.com/1Hels/ExpSystemRanks/issues/11)

## Симптом

`esr-quality-audit.yml` запускается по явному списку `on.push.paths`. В списке нет
`ExpSystemRanks_ASI_2.4/Stalker2/**` и корневых `OOZ_COPYING.txt` /
`THIRD_PARTY_NOTICES.md`. Изменение только этих упаковываемых файлов:

- запускает `build-esr-asi.yml` (его фильтр — `ExpSystemRanks_ASI_2.4/**`) и создаёт
  runtime-артефакты;
- не запускает `esr-quality-audit.yml`, то есть не выполняет
  `audit_mcm_asset.py`, `audit_distribution.py` и проверки провенанса;
- в `build-esr-asi.yml` выполняются только `run_tests.sh` и `audit_runtime.py`.

Таким образом, изменение иконок, cooked MCM-паков, установочного `main.lua`,
`DCR_platform.txt` или лицензионных уведомлений может попасть в пакет без
соответствующей офлайн-проверки ресурсов и провенанса. Это статический разрыв
конфигурации CI; фактический дефект в игровом коде не утверждается.

## Доказательство

Проверены фактические фильтры и входы:

- `.github/workflows/esr-quality-audit.yml`: список `on.push.paths` содержит
  `ExpSystemRanks_ASI_2.4/Source/**`, но не `Stalker2/**` и не корневые notices.
- `.github/workflows/build-esr-asi.yml`: фильтр `ExpSystemRanks_ASI_2.4/**`;
  шаги — только `run_tests.sh`, `audit_runtime.py`, сборка и упаковка.
- `quality/audit_distribution.py`: проверяет девять PNG-иконок,
  `Stalker2/Content/Paks`, `main.lua`, `DCR_platform.txt`, `OOZ_COPYING.txt`,
  `THIRD_PARTY_NOTICES.md`.
- `quality/audit_mcm_asset.py`: читает текущие ASI/UE4SS cooked-паки и
  исторические MCM-ассеты; изменение ASI-паков не попадает в триггер.

Локальный fail-before (временный скрипт, не коммитился): разбор реального
`on.push.paths` и сопоставление шести представительных входов дал exit 1:

```
missing: [
 'ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ESRIcons/1.png',
 'ExpSystemRanks_ASI_2.4/Stalker2/Content/Paks/~mods/ExpSystemRanksMCMStalker2-Windows-NewContent.pak',
 'ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/Scripts/main.lua',
 'ExpSystemRanks_ASI_2.4/OOZ_COPYING.txt',
 'ExpSystemRanks_ASI_2.4/THIRD_PARTY_NOTICES.md',
 'ExpSystemRanks_ASI_2.4/Stalker2/Binaries/Win64/DCR_platform.txt'
]
```

Это воспроизведение конфигурации, а не сбой GitHub Actions: событие push с
такими файлами действительно не матчит `paths` quality-audit workflow.

## Причина и уверенность

Причина — ручной allowlist путей, который отстал от фактического состава
упаковываемых входов. Уверенность высокая: путь, шаги workflow и входы
проверяющих скриптов видны непосредственно; missing-список не зависит от
моделирования игрового поведения.

## Исправление

1. Расширить фильтр `esr-quality-audit.yml` до `ExpSystemRanks_ASI_2.4/**`.
2. Добавить `quality/verify_ci_triggers.py`: он разбирает реальный
   `on.push.paths`, проверяет покрытие входов аудита и содержит отрицательный
   контроль ( workflow без широкого пути должен быть отклонён).
3. Добавить шаг проверки в `esr-quality-audit.yml` и сам скрипт в список путей.
4. Не менять игровой код, баланс, MCM-политику, UI и runtime-бинарники.

## Локальное подтверждение исправления

До исправления новый `quality/verify_ci_triggers.py` на реальном workflow дал
8 строк `MISSING` (включая сам проверяющий скрипт) и exit 1. После расширения
фильтра и добавления скрипта:

```
PASS CI trigger coverage: 37 audited inputs matched by 24 patterns;
exact-path positive control and narrow-path negative control (36 missing)
behaved as required
```

YAML-файл разбирается Python `yaml.safe_load` без ошибок. Коммит исправления:
`2bb3b83c886c56f60f56e7745693b88922e0db90`. Изменены только
`.github/workflows/esr-quality-audit.yml` и `quality/`-проверки; игровой код,
runtime-бинарники и упаковочный workflow не менялись.

## CI после исправления

[Run 49746189556](https://github.com/1Hels/ExpSystemRanks/actions/runs/49746189556),
точный SHA `2bb3b83c886c56f60f56e7745693b88922e0db90`; audit job
`153246285709` и windows-perf-capture `153246286252` — оба SUCCESS.

- 07:42:43Z: `PASS CI trigger coverage: 37 audited inputs matched by 24 patterns; exact-path positive control and narrow-path negative control (36 missing) behaved as required`.
- 07:43:46Z: `PASS legacy execution inventory: 99 reviewed top-level test invocations`.
- 07:43:55Z: `PASS acceptance inventory: 672 observed cases`; `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`; 80 historical Lua cases; `PASS ESR-006/007: 94 registrations and 47 full MCM command routes; 3 negative controls`.
- 07:44:40Z: четыре `BINARY_SHA256` пары совпадают (ядро `6d191823…`), `PASS same-toolchain clean rebuild byte identity`; отдельного runtime-артефакта нет.

Это HOST-PASS конфигурации CI, не GAME-PASS. Фактический push, меняющий
только ассет, не выполнялся, поэтому статус остаётся FIXED-SOURCE/HOST-PASS,
не CLOSED.

## Регрессия и критерий закрытия

- Fail-before: missing-список выше, exit 1.
- Pass-after: `verify_ci_triggers.py` на реальном workflow PASS; отрицательный
  контроль с урезанным списком путей отклонён.
- CI: полный `esr-quality-audit.yml` на точном SHA должен быть зелёным;
  в журнале — PASS проверки триггеров, 672/0/0, 99 legacy, 80 Lua, четыре
  воспроизводимых бинарника.
- Фактический push, меняющий только ассет, не выполнялся: на ветке вне
  audit-исключения он мог бы запустить упаковку, а новый runtime-кандидат
  запрещён. Это ограничение статической проверки; HOST-PASS после CI, не CLOSED.

## Влияние на прогресс

Новых баллов нет: это исправление шлюза доказательств, а не игровая
функциональность. 68/100 общего плана, 66/75 (88%) до боевого теста, стадия
4/7. Runtime-артефакт не создавался.
