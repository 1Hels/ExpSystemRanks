# ESR-070 — повторные полные metadata-сканы при закрытом КПК (cause=64)

**Дата:** 2026-12-16
**Кандидат-наблюдение:** Battle Test 8, SHA `8da769c7025dcdfc90299d3745afbc56c02ca1b8`, ASI/GOG 2.1 (реальный приватный лог владельца).
**Статус:** REPORT/REPRO по логу; исправление в dev (CI ожидается); не CLOSED.

## Симптом

После `UI_PDA_VIEW_CLOSED` (закрытие КПК) в логе BT8 пошли повторные циклы:
`METADATA_RECOVERY_CAUSE=64` → `METADATA_PASS_BEGIN` → `UI_EARLY_PAGES=0` → `METADATA_PASS_COMPLETE` каждые ~3–6 с (не менее 6 пассов за ~70 с при закрытом КПК). `PERF ui_search` после закрытия: 14 000 537 мкс и 7 994 877 мкс CPU за 60-секундные окна при простое. Один раз при закрытии страницы: `UI_LAYOUT_RESTORE_RETIRED` ×2, `UI_RESULT=1`, `UI_NATIVE_PENDING_OR_REJECT`.

## Причина (CODE)

- `ui_auto_discover()` при отсутствии bound-страницы/активного view всегда ставит `metadata_page_requested=1`, даже если `ui_check_active_view()` только что достоверно прочитал `OpenViews` и увидел 0 открытых view (КПК закрыт).
- `metadata_commit()` не сбрасывает `metadata_page_requested`, если завершившийся пасс не нашёл ни одной `StatisticPage` (`pages==0`).
- В результате cause-бит 64 остаётся постоянным и worker бесконечно запускает полные сканы реестра (~421k объектов).

## Исправление

- `ui.inc`: добавлен флаг `ui_active_view_closed`.
- `reflection.inc`: `ui_check_active_view()` выставляет `ui_active_view_closed=1` только при успешном чтении `OpenViews` с 0 открытых view; сбрасывает в 0 при открытом view/неопределённости/невалидном менеджере. `ui_auto_discover()` при `ui_active_view_closed` не запрашивает metadata-скан (открытие КПК снова обнаружит active view и привяжет страницу штатным путём).
- `metadata_scan.inc`: завершённый пасс с `pages==0` сбрасывает `metadata_page_requested`.
- Тесты: `test_active_view.py` проверяет closed/uncertain/open; `test_ui_anchor.py` — что при closed флаге запрос metadata не выставляется; `test_metadata_scan.py` — сброс `metadata_page_requested` при `pages==0`; старые baseline-контроли сохранены.
- Локально: `test_active_view.py`, `test_ui_anchor.py`, `test_metadata_scan.py`, `test_metadata_admission.py`, `test_f7.py`, `test_ui_*.py` PASS; `probe.c` боевая компиляция PASS.

## Критерий закрытия

В логе BT9+ при закрытом КПК нет повторяющихся `METADATA_RECOVERY_CAUSE=64`/полных metadata-пассов; повторное открытие КПК привязывает страницу; регрессии UI/page/anchor/f7 проходят; проверка на GOG/Steam ASI/UE4SS.
