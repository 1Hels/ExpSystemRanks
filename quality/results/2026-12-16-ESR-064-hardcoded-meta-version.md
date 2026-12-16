# ESR-064 — acceptance-тест META-01/META-03 жёстко фиксирует версию и stage вместо header

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `654a1bdce2aab474aa9e4e6bc686db8a43b95d9e`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (fixture 672/0/0 и CI 49773952587); не CLOSED
**Приоритет:** P2 для release-пути; это не игровой runtime-дефект и не текущий отказ CI
**Issue:** [#15](https://github.com/1Hels/ExpSystemRanks/issues/15)

## Симптом

`quality/audit_runtime.py` (обязательный acceptance gate в quality-audit и в
`build-esr-asi.yml`) проверяет фактический экспорт состояния строками:

- META-01: `"edition=unknown\r\nversion=2.6.1\r\nbuild_stage=audit\r\n"`;
- META-03: `"edition=UE4SS\r\nversion=2.6.1\r\n"`.

При этом production-функция `export_state` в `probe.c` пишет
`"version=" ESR_RUNTIME_VERSION "\r\nbuild_stage=" ESR_BUILD_STAGE "\r\n"`, где
макросы задаются единственным источником истины `adapter_provenance.h`.
`build-esr-asi.yml` после ESR-061 запрещает упаковывать stage `audit`
(`--forbid-stage audit`), поэтому любой реальный release-кандидат обязан
изменить `ESR_BUILD_STAGE`; при смене stage или версии META-01 и META-03
начнут падать на корректном поведении production-кода и заблокируют
mandatory gate и release-сборку. Это та же причина расхождения, что в ESR-061,
но в обратную сторону: не release-проверка отстала от исходника, а тест
фиксирует текущее audit-значение.

## Доказательство (fail-before)

Исполнение реального `quality/audit_runtime.py` на временной LF-копии
регистрационного SHA с изменённым только header (`ESR_RUNTIME_VERSION "9.9.9"`,
`ESR_BUILD_STAGE "Release Fixture"`) и реальным host clang 19.1.0
(Windows target; из временной копии harness сняты только
`-fsanitize=address,undefined` флаги, поскольку на хосте отсутствует
Windows ASan runtime; META-проверки — строковые сравнения):

```text
fixture_header= ('9.9.9', 'Release Fixture')
FAIL	META-01	export explicitly distinguishes unknown adapter and audit version without changing format
FAIL	META-03	actual export reports UE4SS instead of hardcoded ASI
AUDIT SUMMARY {'PASS': 670, 'FAIL': 2, 'ERROR': 0}
before_exit=1
```

То есть при корректной смене version/stage в header падают ровно две проверки
и весь acceptance gate возвращает exit 1. Это воспроизведение на копии
исходников, игровой код и header репозитория не изменялись.

## Причина и уверенность

META-01/META-03 были добавлены для ESR-034 и продублировали текущие
version/stage литералами. После появления `verify_build_marker.py` (ESR-061)
единственным источником истины остаётся header, а тест должен проверять
формат и использование макросов, а не конкретное audit-значение. Уверенность
высокая: расхождение воспроизведено реальным запуском harness.

## Исправление

1. В `quality/audit_runtime.py` читать `ESR_RUNTIME_VERSION`/`ESR_BUILD_STAGE`
   из `adapter_provenance.h` через `verify_build_marker.read_provenance`.
2. Подставлять эти значения (с C-экранированием) в ожидаемые строки META-01 и
   META-03, сохранив проверку `format_version=1`, `edition=unknown`/`UE4SS` и
   отсутствие hardcoded ASI.
3. Локально повторить тот же fixture-header запуск на исправленном harness:
   ожидается 672 PASS / 0 FAIL / 0 ERROR.
4. CI quality-audit на точном SHA должен подтвердить обычный прогон
   672/0/0 и неизменность четырёх бинарников.

## Локальное подтверждение (pass-after)

Тот же fixture-header (`9.9.9` / `Release Fixture`) и тот же host clang 19.1.0
на исправленном `quality/audit_runtime.py` (во временной копии также сняты
ASan/UBSan флаги):

```text
fixture_header= ('9.9.9', 'Release Fixture')
after_exit=0
PASS	META-01	export explicitly distinguishes unknown adapter and source version/stage without changing format
PASS	META-02	adapter provenance cannot change after first admission
PASS	META-03	actual export reports UE4SS instead of hardcoded ASI
AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}
```

Обычный заголовок репозитория не менялся; в production-коде изменений нет.

## CI после исправления

[Run 49773952587](https://github.com/1Hels/ExpSystemRanks/actions/runs/49773952587),
точный SHA `821e93efb99a7f09f6f301e2031136aab4b468d3`; audit job
`153339544621` и windows-perf-capture `153339545080` SUCCESS.

- 10:21:37Z: `PASS CI trigger coverage: 46 audited inputs matched by 31 patterns ... (45 missing)` и `PASS staged release verification ...`.
- 10:22:50Z: `PASS META-01 export explicitly distinguishes unknown adapter and source version/stage without changing format`; `PASS META-03 actual export reports UE4SS instead of hardcoded ASI`.
- 10:23:02Z: `PASS acceptance inventory: 672 observed cases`; `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`; 80 historical Lua, 94 MCM-регистрации/47 маршрутов.
- 10:23:38Z: `OWNERSHIP GATE PASS`; 10:23:52Z: `PASS compiler static diagnostics`.
- 10:24:00Z: `PASS four x64 binaries ...`; 10:24:09Z: четыре `BINARY_SHA256` пары совпадают (ядро `6d191823…`), `PASS same-toolchain clean rebuild byte identity`; dry-run staging: ASI 22, UE4SS 24, source 304, все `structure_and_hashes: PASS`.
- Release workflow `49773952502` skipped на audit-ветке; runtime-артефакт не создавался.

Это HOST-PASS acceptance-инструмента, не GAME-PASS и не разрешение на release.

## Регрессия и критерий закрытия

- Fail-before: fixture-header (`9.9.9`/`Release Fixture`) — 670 PASS / 2 FAIL,
  META-01 и META-03, exit 1.
- Pass-after: тот же fixture-header на исправленном harness — 672 PASS /
  0 FAIL / 0 ERROR; обычный CI с текущим header — 672/0/0, бинарники не
  изменились.
- Это HOST-PASS acceptance-инструмента, не GAME-PASS и не разрешение на release.

## Влияние на прогресс

Новых баллов нет: исправляется acceptance-инструмент, игровой код, баланс, UI
и runtime-бинарники не менялись. 68/100 общего плана, 66/75 (88%) до боевого
теста, стадия 4/7. Runtime-артефакт не создавался.
