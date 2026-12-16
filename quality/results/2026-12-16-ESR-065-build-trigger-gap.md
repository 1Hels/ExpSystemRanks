# ESR-065 — build workflow не запускается при изменении части входов своего gate и source-архива

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `ab97c94360c31787c6e30d6b1e38e83ecd99cb4d`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (CI 49778508510); не CLOSED
**Приоритет:** P1 для целостности release-сборки; это не игровой runtime-дефект
**Issue:** [#16](https://github.com/1Hels/ExpSystemRanks/issues/16)

## Симптом

`build-esr-asi.yml` — единственный workflow, который собирает и выгружает
runtime/source артефакты — запускает обязательный acceptance gate
`quality/audit_runtime.py` и упаковывает соответствующий source-архив.
Однако его `on.push.paths` не покрывает часть фактических входов:

- acceptance harness: `quality/audit_coverage.py`,
  `quality/audit_case_manifest.json`, `quality/fixtures/**` (audit_runtime
  импортирует `audit_coverage` и читает case manifest и C/JSON fixtures);
- source-архив: корневые `RELEASE-2.5.md`, `CHANGELOG-2.5.md`, `RELEASE-2.6.md`,
  `CHANGELOG-2.6.md`, `AGENTS.md` (их копирует и проверяет `package_source.sh` /
  `verify_staged_release.py`).

Если на release-ветке меняется только один из этих файлов, build workflow не
запускается: обязательный gate на новом SHA не выполняется и source-артефакт
не пересобирается под актуальные документы. quality-audit при этом может
запуститься, но release-путь со своим gate и упаковкой остаётся без проверки.

## Доказательство (fail-before)

Probe использовал реальный `parse_paths`/`missing` из
`quality/verify_ci_triggers.py` и реальный `build-esr-asi.yml`:

```text
build_workflow_patterns: ['ExpSystemRanks_ASI_2.4/**', '.github/workflows/build-esr-asi.yml',
 'quality/audit_runtime.py', 'quality/audit_distribution.py',
 'quality/verify_build_marker.py', 'quality/verify_vortex_archive.py',
 'quality/verify_source_archive.py', 'quality/verify_staged_release.py']
missing_count: 9
MISSING acceptance harness quality/audit_coverage.py
MISSING acceptance harness quality/audit_case_manifest.json
MISSING acceptance harness quality/fixtures/dispatch_alpha2_admission.c
MISSING acceptance harness quality/fixtures/progression_before_frame_recheck.c
MISSING source archive RELEASE-2.5.md
MISSING source archive CHANGELOG-2.5.md
MISSING source archive RELEASE-2.6.md
MISSING source archive CHANGELOG-2.6.md
MISSING source archive AGENTS.md
probe_exit=1
```

Это проверка конфигурации workflow, а не запуск release-сборки.

## Причина и уверенность

При добавлении `audit_distribution.py`/`verify_staged_release.py` в
`build-esr-asi.yml` (ESR-063) его `paths` дополнялись только прямыми
скриптами, но не транзитивными входами `audit_runtime.py` и
source-архива. `verify_ci_triggers.py` проверял только quality-audit workflow,
поэтому пробел build workflow не обнаруживался CI. Уверенность высокая:
список шаблонов и реальные зависимости скриптов сверены напрямую.

## Исправление

1. Расширить `verify_ci_triggers.py`: кроме audited inputs quality-audit
   проверять `build-esr-asi.yml` против списка входов его job (acceptance
   harness, provenance, archive verifiers, release source documents,
   упаковываемые ASI-файлы), с positive-контролем точных путей и negative-
   контролем узкого фильтра.
2. Добавить в `build-esr-asi.yml` недостающие `on.push.paths`:
   `quality/audit_coverage.py`, `quality/audit_case_manifest.json`,
   `quality/fixtures/**` и пять корневых release-документов.
3. Не менять runtime-код, упаковку и критерии; release workflow остаётся
   skipped на audit-ветке.

## Локальное подтверждение исправления

```text
PASS CI trigger coverage (quality-audit): 46 inputs matched by 31 patterns; exact-path positive control and narrow-path negative control (45 missing) behaved as required
PASS CI trigger coverage (build-release): 30 inputs matched by 16 patterns; exact-path positive control and narrow-path negative control (29 missing) behaved as required
YAML parse PASS
```

`quality/verify_ci_triggers.py` теперь проверяет оба workflow; для каждого
выполняются positive-контроль точных путей и negative-контроль узкого фильтра.

## CI после исправления

[Run 49778508510](https://github.com/1Hels/ExpSystemRanks/actions/runs/49778508510),
точный SHA `8498ac2582afb77f2d1c931eb594eb443173f609`; audit job
`153355298971` и windows-perf-capture `153355298321` SUCCESS.

- 10:46:42Z: `PASS CI trigger coverage (quality-audit): 46 inputs matched by 31 patterns ... (45 missing) behaved as required`.
- 10:46:42Z: `PASS CI trigger coverage (build-release): 30 inputs matched by 16 patterns ... (29 missing) behaved as required`.
- 10:47:50Z: `PASS META-01`, `PASS META-03`; 10:48:02Z: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`, 80 historical Lua, 94 MCM-регистрации/47 маршрутов; 10:48:37Z `OWNERSHIP GATE PASS`; 10:48:50Z `PASS compiler static diagnostics`.
- 10:48:58Z: `PASS four x64 binaries ...`; 10:49:07Z: четыре `BINARY_SHA256` пары совпадают (ядро `6d191823…`), `PASS same-toolchain clean rebuild byte identity`; dry-run staging: ASI 22, UE4SS 24, source 304, все `structure_and_hashes: PASS`.
- Release workflow `49778508583` skipped на audit-ветке; фактическая выгрузка artifact не выполнялась.

Это HOST-PASS конфигурации/evidence-инструмента, не GAME-PASS и не разрешение на release.

## Регрессия и критерий закрытия

- Fail-before: probe на реальном workflow даёт 9 MISSING, exit 1.
- Pass-after локально: `verify_ci_triggers.py` PASS для обоих workflow
  (quality-audit и build) с positive/negative контролями; YAML parse PASS.
- CI quality-audit на точном SHA должен подтвердить обычные проверки и
  dry-run staging; фактический release push не выполняется (audit-ветка).
- Не CLOSED до независимой повторной ревизии/разрешённого release-прогона.

## Влияние на прогресс

Новых баллов нет: исправляется фильтр запуска release/evidence-инфраструктуры,
игровой код и runtime-бинарники не менялись. 68/100 общего плана, 66/75 (88%)
до боевого теста, стадия 4/7. Runtime-артефакт не создавался.
