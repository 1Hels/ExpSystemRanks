# Проверка лога владельца (локальный, не опубликован) — 2026-12-16

**Файл:** `ExpSystemRanks.log` из установленной игры (локальный путь владельца; сырой лог в публичный репозиторий не добавлялся).
**Размер/время:** 17 725 байт, последняя запись 11.12.2026 20:30:36.
**Заголовок:** `ESR Native Core 2.6; early XP and immediate PDA layout` — это старая версия 2.6, не 2.6.1 audit и не Steam-сборка 2.1.0.
**Профиль:** GOG (по маркеру `PROFILE GOG 2.1 layout`).

## Обезличенная сводка `quality/summarize_game_log.py`

- события: `XP_HOLD` 3, `XP_STABLE_COMMIT` 2, `XP_COMBINED` 2, `TICK_CHAIN_EXTERNAL` 1, `ANALYTICS_LAYOUT_AMBIGUOUS` 1, `MCM_SETTINGS_READY` 1, `MCM_MANAGER_PENDING` 1, `UI_NATIVE_OK` 3, `UI_NATIVE_21_ROW_OK` 1, `UI_PDA_ACTIVE_PAGE_BOUND` 2, `XP_REBASE_CONFIRMED` 1;
- `rank_rejections`: нет;
- `xp_candidate_count` 2: 26693 → 26691; `candidate_changes` 1;
- `last_hold_to_commit_ms`: [54125, 1687]; непарных commit-времён 0;
- маркеров `SETTINGS_SOURCE` и `MCM_SETTINGS_APPLIED` нет (старая версия до A09-маркеров);
- строк с `ERROR`/`EXCEPTION`/`REJECT`/`FAILED`: одна строка содержит `DISPATCH_REJECT` (не XP/rank rejection); фатальных ошибок нет.

## Вывод

Лог подтверждает обычный GOG-запуск старой версии ESR 2.6 с рабочей выдачей XP и UI (в том числе `UI_NATIVE_21_ROW_OK`, два `XP_STABLE_COMMIT`), но не является:

- оригинальным логом Steam 2.1.0 / ESR 2.6 с замиранием на 551 XP (D01/A07);
- логом тестовой сборки 2.6.1 с подтверждённым игровым контекстом (D02/A08);
- новым доказательством для ESR-002/003/004: `ANALYTICS_LAYOUT_AMBIGUOUS`, `TICK_CHAIN_EXTERNAL` и `DISPATCH_REJECT` в нём есть как штатные диагностические маркеры, но без Steam 2.1.0/оригинальной конфигурации они не воспроизводят исходный сбой.

Скриншоты переписки, доступные в GitHub, уже учтены в реестре как REPORT; логов от тестеров нет. D01/A07 и D02/A08 остаются BLOCKED до получения исходного/эквивалентного воспроизведения и реального игрового запуска тестовой сборки.
