# ESR-063 — release-артефакты выгружались без проверки staging и аудированной инвентаризации

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `a5add2d6db8284edb12e42387646b72a2835b685`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (CI 49771832837); не CLOSED (фактический release upload не выполнялся)
**Приоритет:** P1 для целостности release-артефактов; это не игровой runtime-дефект
**Issue:** [#14](https://github.com/1Hels/ExpSystemRanks/issues/14)

## Симптом

`build-esr-asi.yml` — единственный workflow, который собирает и выгружает
пользовательские Vortex-артефакты. Он:

- не вызывает `quality/audit_distribution.py`, поэтому не создаёт
  `quality/distribution-inventory.json` и не проверяет, что выгружаемые
  бинарники побайтно совпадают с аудированной инвентаризацией и что чистый
  rebuild детерминирован;
- не вызывает `quality/verify_vortex_archive.py` для фактических staged
  runtime-архивов (проверяются только синтетические фикстуры в
  quality-audit);
- не вызывает `quality/verify_source_archive.py` для staged corresponding-source
  каталога. Inline-шаг staging проверяет `find` только на четыре расширения
  (`*.dll`, `*.asi`, `*.obj`, `*.log`) и не отклоняет произвольные лишние
  или изменённые файлы.

`package_alpha5.sh` проверяет `unzip -t`, `sha256sum -c` только что созданного
манифеста и `cmp` общих DLL, но не сверяет состав/хэши с аудированной
инвентаризацией и не отклоняет лишний файл в stage.

## Доказательство (fail-before)

`git grep -n -E "audit_distribution|verify_vortex_archive|verify_source_archive" -- .github/workflows/build-esr-asi.yml`
не находит ни одного совпадения (exit 1).

Локальная репродукция staging corresponding-source (те же inline-команды, что
в workflow, на LF-клоне регистрационного SHA, реальный Git Bash + Python zip):

```text
--- clean stage ---
inline_forbidden_extensions_clean_exit=0
verifier_clean_exit=0
--- stage with an extra unreviewed file ---
inline_forbidden_extensions_extra_exit=0
verifier_extra_exit=1
FAIL source verification: unexpected file in source archive
```

То есть лишний файл `Source/unreviewed_note.tmp` проходит действующую
inline-проверку workflow (exit 0) и был бы выгружен без проверки
`verify_source_archive.py`, которая такой архив отклоняет.

## Причина и уверенность

Проверочные инструменты (`verify_vortex_archive.py`, `verify_source_archive.py`,
`audit_distribution.py`) были добавлены как автономные проверки и self-test в
quality-audit, но фактический release-путь `build-esr-asi.yml` их не вызывает.
Уверенность высокая: отсутствие вызовов подтверждается grep, staging-логика
воспроизведена реальными командами.

## Исправление

1. Добавить `quality/verify_staged_release.py`: строит ZIP из stage-каталога в
   том же layout, который выгружает `actions/upload-artifact` (пути
   относительно каталога, без обёртывающей папки), и проверяет его
   `verify_vortex_archive.verify` (ASI/UE4SS) и
   `verify_source_archive.source_inventory/verify` (source). Self-test с
   положительными и отрицательными контролями: лишний файл, отсутствующий
   файл, изменённый бинарник/ассет, обёртывающая папка, неверный commit.
2. Вынести inline source-staging в `ExpSystemRanks_ASI_2.4/Source/package_source.sh`
   с очисткой stage и требованием `RUNNER_TEMP`.
3. В `build-esr-asi.yml`: после сборки запускать `audit_distribution.py`
   (инвентаризация + clean rebuild), затем marker-check; после упаковки
   проверять staged runtime-каталоги, а после source staging — source-каталог
   через `verify_staged_release.py`; обновить `on.push.paths` для новых
   зависимостей.
4. В `esr-quality-audit.yml` добавить self-test helper-а и offline dry-run
   staging в `$RUNNER_TEMP` (без upload-artifact) с проверкой обоими
   verifier-ами; так release staging-скрипты исполняются в CI без публикации
   runtime-артефакта.
5. Обновить `verify_ci_triggers.py` (новые проверяемые входы) и `package_alpha5.sh`
   (очистка stage перед staging).

## Локальное подтверждение исправления

```text
PASS staged release verification: upload-layout ZIP from real stage dirs; ASI/UE4SS/source positive fixtures and extra/missing/changed/wrapped/empty negative controls
PASS CI trigger coverage: 41 audited inputs matched by 26 patterns; exact-path positive control and narrow-path negative control (40 missing) behaved as required
YAML parse PASS
--- real package_source.sh on LF clone (37c9d1ba2bb237253b9cc1da2ced4a27af919048) ---
package_source_exit=0
verifier_clean_exit=0
staged_files=304, verified_source_members=304, "structure_and_hashes": "PASS"
--- negative control: extra file after staging ---
FAIL staged release verification: unexpected file in source archive
verifier_extra_exit=1
```

Проверены синтаксис bash (`bash -n` обоих packaging-скриптов), `py_compile` и
YAML-разбор обоих workflow. Runtime-каталоги локально не staging-овались:
`ESRNativeCore.dll`/`ESRBootstrap.dll` в рабочем дереве отсутствуют до сборки,
поэтому реальный staging обоих editions проверен в CI dry-run.

## CI после исправления

[Run 49771832837](https://github.com/1Hels/ExpSystemRanks/actions/runs/49771832837),
точный SHA `37c9d1ba2bb237253b9cc1da2ced4a27af919048`; audit job
`153332299556` и windows-perf-capture `153332300306` — оба SUCCESS.

- 10:10:18Z: `PASS staged release verification: upload-layout ZIP from real stage dirs; ASI/UE4SS/source positive fixtures and extra/missing/changed/wrapped/empty negative controls`.
- 10:10:18Z: `PASS CI trigger coverage: 41 audited inputs matched by 26 patterns`.
- 10:11:29Z: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`, 80 historical Lua, 94 MCM-регистрации/47 маршрутов; 10:11:58Z `OWNERSHIP GATE PASS`; 10:12:08Z `PASS compiler static diagnostics`.
- 10:12:21Z: `PASS same-toolchain clean rebuild byte identity (no runtime package)`; четыре `BINARY_SHA256` пары совпадают (ядро `6d191823…`).
- 10:12:21Z: marker check на фактическом ядре: `"version": "2.6.1"`, `"stage": "audit"`, `"marker_found": true`.
- 10:12:22Z dry-run staging в `$RUNNER_TEMP` без upload: ASI `staged_files: 22`, UE4SS `staged_files: 24`, source `staged_files: 304`, у всех `"structure_and_hashes": "PASS"`.
- Release workflow run `49771832596` skipped на audit-ветке; фактическая публикация artifact не выполнялась.
- Дополнительный security screen run `49771832613` (source-screen job `153332300122`, binary-screen job `153332299458`) SUCCESS, потому что изменились `Source/package_alpha5.sh` и новый `Source/package_source.sh`.

Дополнение (follow-up) `59b900863c23ff834e16695682362a15edc4e762`: корневые документы
исходного архива (`RELEASE-2.5.md`, `CHANGELOG-2.5.md`, `RELEASE-2.6.md`,
`CHANGELOG-2.6.md`, `AGENTS.md`) добавлены в `on.push.paths` quality-audit и в
`REQUIRED` проверки `verify_ci_triggers.py`, потому что новый dry-run staging
копирует и проверяет их. [CI 49772722238](https://github.com/1Hels/ExpSystemRanks/actions/runs/49772722238),
SHA `59b900863c23ff834e16695682362a15edc4e762`: audit job `153335333820` и
windows-perf-capture `153335334307` SUCCESS; журнал 10:15:11Z
`PASS CI trigger coverage: 46 audited inputs matched by 31 patterns ... (45 missing)`;
10:17:19Z dry-run staging снова дал ASI 22, UE4SS 24, source 304,
`structure_and_hashes: PASS`; 672/0/0, 99 legacy, 80 Lua, четыре бинарника
побайтно воспроизведены. Release workflow skipped, upload не выполнялся.

Это HOST-PASS шлюза staging/доказательств, не GAME-PASS и не разрешение на release.

## Регрессия и критерий закрытия

- Fail-before: grep не находит проверок в release workflow; staging с лишним
  файлом проходит inline-проверку и отклоняется verifier-ом.
- Pass-after локально: self-test helper-а PASS; реальный `package_source.sh`
  на LF-клоне + `verify_staged_release.py --source-stage` PASS; отрицательный
  контроль с лишним файлом отклонён.
- CI quality-audit на точном SHA: self-test PASS, dry-run staging PASS,
  оба runtime-архива проходят `verify_vortex_archive`, source-архив проходит
  `verify_source_archive`, 672/0/0 и воспроизводимость сохранены.
- Реальный release workflow остаётся skipped на audit-ветке; его новый шаг
  использует те же проверенные скрипты, но фактическая выгрузка artifact не
  выполнялась. Не CLOSED до разрешённого release-прогона.

## Влияние на прогресс

Новых баллов нет: исправляется шлюз release-доказательств, а не игровая
функциональность. 68/100 общего плана, 66/75 (88%) до боевого теста, стадия
4/7. Runtime-артефакт не создавался и не выгружался.
