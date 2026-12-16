# ESR-061 — проверка версии в release workflow устарела и расходится с исходником

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `30b002c7c857eba24eb3fe611102edc4e3e73401`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (CI 49747789166); не CLOSED (реальный non-audit build не запускался)
**Приоритет:** P2 для release-упаковки; это не игровой runtime-дефект и не доказательство ошибки в игре
**Issue:** [#12](https://github.com/1Hels/ExpSystemRanks/issues/12)

## Симптом

`build-esr-asi.yml` после сборки проверяет строку:

```text
ESR Native Core 2.6.1 Alpha 2; isolated recovery scheduler
```

Но текущий `ExpSystemRanks_ASI_2.4/Source/adapter_provenance.h` задаёт:

```c
#define ESR_RUNTIME_VERSION "2.6.1"
#define ESR_BUILD_STAGE "audit"
```

а `probe.c` пишет маркер как `"ESR Native Core " ESR_RUNTIME_VERSION " " ESR_BUILD_STAGE`.
Поэтому фактический бинарник содержит `ESR Native Core 2.6.1 audit`. Шаг
`Verify release version and common log filename` завершится с exit 1 на любом
push, где сборка вообще запускается. На audit-ветке задание пропускается
условием `github.ref_name != 'dev/2.6.1-quality-audit'`, поэтому зелёный CI
audit-ветки этот путь не проверяет.

Дополнительно `quality/audit_distribution.py` содержит второй жёстко заданный
маркер `ESR Native Core 2.6.1 audit`. Если stage когда-нибудь изменить на
`Alpha 2`, quality-audit начнёт падать на корректном release-бинарнике. Две
проверки версии уже разошлись между собой и с единственным источником истины.

## Доказательство (fail-before)

Временный probe прочитал реальный header и реальный workflow, сформировал
синтетический бинарник с фактическим маркером и выполнил точный `grep -F` из
workflow:

```text
source_marker: ESR Native Core 2.6.1 audit
workflow_grep: ESR Native Core 2.6.1 Alpha 2; isolated recovery scheduler
same: False
old_grep_exit: 1
FAIL-BEFORE: release workflow grep rejects the marker compiled from current source
```

Это воспроизведение проверки конфигурации, а не запуск Windows-сборки. Оно
показывает, что release-шаг не может подтвердить текущий маркер. Фактическая
non-audit сборка не запускалась: новый runtime-кандидат сейчас запрещён.

## Причина и уверенность

ESR-034 изменил маркер на `audit` и добавил `adapter_provenance.h`, но
release-workflow и `audit_distribution.py` сохранили старую строку
`Alpha 2; isolated recovery scheduler`. Уверенность высокая: сравниваются
исходный header, строка записи в `probe.c` и точная строка шага workflow.
Исправление не требует знания ABI или поведения игры.

## Исправление

1. Добавить `quality/verify_build_marker.py`: он читает
   `ESR_RUNTIME_VERSION`/`ESR_BUILD_STAGE` из header, проверяет наличие
   собранного маркера в `ESRNativeCore.dll`, поддерживает явный запрет
   упаковывать stage `audit`, и содержит self-test с положительным и
   отрицательными контролями.
2. В `audit_distribution.py` заменить жёстко заданный маркер на проверку через
   этот модуль.
3. В `build-esr-asi.yml` заменить устаревший `grep` на вызов checker-а; добавить
   `--forbid-stage audit`, чтобы audit-сборка не могла быть выдана за release.
4. Формировать имена runtime/source артефактов из фактических version/stage,
   чтобы имя не расходилось с содержимым.
5. Добавить checker и его self-test в quality-audit; новых runtime-бинарников
   при этом не создавать.

## Локальное подтверждение исправления

```text
PASS build marker checker: source-derived version/stage, binary bytes,
missing/mismatched/duplicate/forbidden-stage controls
PASS CI trigger coverage: 38 audited inputs matched by 25 patterns;
exact-path positive control and narrow-path negative control (37 missing)
behaved as required
YAML parse PASS
```

На синтетическом бинарнике с текущим маркером checker PASS и выводит
`version=2.6.1`, `stage=audit`; с `--forbid-stage audit` — явный exit 1
`build stage 'audit' is not packageable for release`. На синтетическом header
со stage `Alpha 2` и соответствующем бинарнике checker PASS. Отрицательный
контроль на реальном `ExpSystemRanksASI.asi`, который не содержит маркер ядра,
даёт exit 1. Жёстко заданной строки `Alpha 2; isolated recovery scheduler` в
release workflow и `audit_distribution.py` больше нет.

## CI после исправления

[Run 49747789166](https://github.com/1Hels/ExpSystemRanks/actions/runs/49747789166),
точный SHA `8f18e68016287223a0e4f6e90b3484d66f7af726`; audit job
`153251520561` и windows-perf-capture `153251520018` — оба SUCCESS.
Release workflow `49747789148` закономерно skipped на audit-ветке, поэтому
release-шаг с `--forbid-stage audit` в CI не выполнялся.

- 07:52:58Z: `PASS build marker checker: source-derived version/stage, binary bytes, missing/mismatched/duplicate/forbidden-stage controls`.
- 07:52:58Z: `PASS CI trigger coverage: 38 audited inputs matched by 25 patterns`.
- 07:53:59Z: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`, 99 legacy, 80 historical Lua, 94 MCM-регистрации/47 маршрутов.
- 07:54:36Z: `PASS four x64 binaries ... version/log markers`.
- 07:54:43Z: четыре `BINARY_SHA256` пары совпадают (ядро `6d191823…`), `PASS same-toolchain clean rebuild byte identity`; JSON checker-а на фактическом ядре: `"version": "2.6.1"`, `"stage": "audit"`, `"marker_found": true`.

Это HOST-PASS инфраструктуры/маркера, не GAME-PASS и не разрешение на release.

## Регрессия и критерий закрытия

- Fail-before: старый `grep` на синтетическом бинарнике с фактическим маркером
  даёт exit 1; строки header и workflow различаются.
- Pass-after: checker PASS на синтетическом бинарнике со stage `Alpha 2`,
  отрицательные контроли (отсутствующий/неверный маркер, запрещённый stage
  `audit`) отклонены.
- CI quality-audit на точном SHA должен быть зелёным, включая self-test.
- Реальный release-workflow с non-audit stage не запускался: это создало бы
  runtime-артефакт и потребовало бы нового кандидата. Проверка release-пути
  остаётся BLOCKED до разрешённого кандидата; статус не CLOSED.

## Влияние на прогресс

Новых баллов нет: это исправление release/evidence-инструмента, а не игровая
функциональность. 68/100 общего плана, 66/75 (88%) до боевого теста, стадия
4/7. Runtime-артефакт не создавался.
