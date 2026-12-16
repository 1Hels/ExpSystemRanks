# ESR-062 — ownership gate молча пропускался при отсутствии `worker_overrun_sample`

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit`
**HEAD регистрации:** `4eac843111f5522b1dfdcb997792c14800914b3c`
**Статус:** REPRO/CODE; FIXED-SOURCE + HOST-PASS (CI 49748631783); не CLOSED
**Приоритет:** P1 для целостности evidence/ownership-шлюза; это не игровой runtime-дефект
**Issue:** [#13](https://github.com/1Hels/ExpSystemRanks/issues/13)

## Симптом

`quality/audit_ownership.py` содержит единственную fail-closed проверку
пересечения worker/game в условии:

```python
if "worker_overrun_sample" in functions:
    ...
    if unexpected or report["worker_indirect_calls"]:
        print("OWNERSHIP GATE FAIL", ...)
        sys.exit(1)
    print("OWNERSHIP GATE PASS: ...")
```

Если функция `worker_overrun_sample` отсутствует (переименована, удалена или
не попала в AST), скрипт:

- печатает `OWNERSHIP INVENTORY`, `WORKER INDIRECT`, `GAME INDIRECT`;
- **не печатает** `OWNERSHIP GATE PASS`;
- завершается с кодом 0.

То есть CI-шаг считается зелёным, а заявленный ownership gate фактически не
выполняется. Для source-ревизии без этой функции можно незаметно потерять
проверку общего состояния worker/game, которое является частью ESR-010.

## Доказательство (fail-before)

Временная копия `Source` с переименованием `worker_overrun_sample` →
`worker_overrun_sample_removed` (функция и её вызов) была проанализирована
реальным `audit_ownership.py` с clang 19.1.0:

```text
OWNERSHIP INVENTORY: worker=88 functions game=169 functions shared=25
...
WORKER INDIRECT {}
GAME INDIRECT {...}
renamed_function_audit_exit=0
FAIL-BEFORE: ownership gate skipped when worker_overrun_sample is absent
```

Строки `OWNERSHIP GATE PASS` в выводе нет, но exit code 0. Это воспроизведение
на копии source, а не изменение игрового кода. Текущий реальный source с
функцией проходит gate (`OWNERNSHIP GATE PASS` в локальном запуске).

## Причина и уверенность

Условная обёртка и fallback `worker_roots` оставлены для совместимости с
историческими/тестовыми source, но в текущем acceptance-скрипте отсутствие
ожидаемой production-функции должно быть ошибкой, а не поводом пропустить
единственную проверку. Уверенность высокая: exit code и отсутствие PASS-строки
воспроизведены на реальном AST-анализе.

## Исправление

1. Сделать `worker_overrun_sample` обязательной функцией: при отсутствии —
   явный `OWNERSHIP GATE FAIL` и exit 1.
2. Убрать условное выполнение gate; всегда проверять пересечение и indirect
   worker calls.
3. Добавить `--self-test`, который проверяет отказ для пустого/неполного
   набора функций и допуск для набора с `worker_overrun_sample`.
4. Запускать self-test в quality-audit перед фактическим ownership-анализом.
5. Не менять игровой код, баланс, MCM/UI и runtime-бинарники.

## Локальное подтверждение исправления

```text
PASS ownership gate self-test: missing worker_overrun_sample rejected
self_test_exit=0
OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls
real_audit_exit=0
```

Повтор fail-before сценария на исправленном скрипте и той же копии source с
переименованной функцией:

```text
OWNERSHIP GATE FAIL worker_overrun_sample missing; ownership gate cannot run
renamed_function_audit_exit=1
PASS-AFTER: missing worker_overrun_sample is rejected
```

Условные обёртки удалены; `worker_overrun_sample` проверяется сразу после
построения AST, gate выполняется всегда. `quality/verify_ci_triggers.py` PASS
38/25, YAML parse PASS.

## CI после исправления

[Run 49748631783](https://github.com/1Hels/ExpSystemRanks/actions/runs/49748631783),
точный SHA `68d9680b7edd4d926f5774ac300565539ac7b6a5`; audit job
`153254290404` и windows-perf-capture `153254290904` — оба SUCCESS.

- 08:00:03.010Z: `PASS ownership gate self-test: missing worker_overrun_sample rejected`.
- 08:00:03.730Z: `OWNERSHIP INVENTORY: worker=100 functions game=169 functions shared=28`.
- 08:00:03.733Z: `OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls`.
- 07:59:39Z: `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`, 99 legacy, 80 historical Lua, 94 MCM-регистрации/47 маршрутов.
- 08:00:18Z: `PASS four x64 binaries ... version/log markers`; 08:00:25Z: четыре `BINARY_SHA256` пары совпадают, clean rebuild byte identity PASS.

Это HOST-PASS evidence-шлюза, не GAME-PASS и не закрытие ESR-010.

## Регрессия и критерий закрытия

- Fail-before: копия source без `worker_overrun_sample` — exit 0, нет
  `OWNERSHIP GATE PASS`; текущий source — PASS.
- Pass-after: self-test PASS; копия без функции — явный fail и exit 1; текущий
  source — `OWNERSHIP GATE PASS`, независимый inventory не изменился.
- CI quality-audit на точном SHA должен быть зелёным, включая self-test.
- Это HOST-PASS тестового шлюза, не GAME-PASS и не закрытие ESR-010.

## Влияние на прогресс

Новых баллов нет: исправляется fail-open проверки, а не игровая
функциональность. 68/100 общего плана, 66/75 (88%) до боевого теста, стадия
4/7. Runtime-артефакт не создавался.
