# ExpSystemRanks 2.6.1 — Dynamic Compatibility, Stability & Performance Update

## RU

### Изменения

- Добавлена универсальная динамическая разметка ABI для неизвестных сборок игры: параметры проверяются по живым объектам и сигнатурам, при несоответствии мод остаётся в fail-closed состоянии. Известные профили Steam 2.1.1 и GOG 2.1.0 сохранены и используются как проверочные.
- Исправлена работа с пустыми наборами аналитики, blueprint и opaque-данных, включая сохранения с нулевыми убийствами, а также с картой квестов свежей кампании, где есть активные записи с нулевыми счётчиками выполнения (ESR-073, ESR-074, ESR-075).
- Устранены периодические фризы BT17 (~145–178 мс каждые ~4 с на переходах КПК/меню, ESR-077): разметка MCM кэшируется и повторно проверяется проверочными чтениями вместо полного поиска свойств на каждом 4-секундном poll.
- Оптимизированы повторные проверки метаданных, кэширование отражённых свойств и обработка хуков UE4SS; уменьшены задержки планирования задач MCM, ранга и КПК.
- Сохранены утверждённый баланс XP по умолчанию, 8 уровней ESR, 4 игровых ранга, штраф за смерть, 47 настроек MCM, русская локализация и штатный интерфейс КПК. Единый журнал: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.

### Производительность и стабильность (фактические проверки BT18, профиль 100/101)

- **GOG 2.1.0 ASI, внешний PresentMon 2.6.1, 165 с:** среднее 16.742 мс, p50 16.658, p95 18.457, p99 20.187, max 325.048 мс; кадров >50/>100 мс — 3/3 (старт и первое открытие UI) против 44 кадров >100 мс с периодическими фризами у BT17. Повторяющихся ~4-секундных фризов нет.
- **Steam 2.1.1 ASI/UE4SS, 165 с, known:** среднее 16.735/16.744 мс, p95 18.350/17.804, p99 23.154/19.834; отдельные пики только на старте/UI-переходах, повторяющегося 4-секундного паттерна нет.
- **GOG 2.1.0 ASI 100/101:** 100/100 циклов death + штатный auto-reload (4354 с, ~72.6 мин), 0 падений, 0 Lua-ошибок; средний private bytes по сегментам 13 633.5 → 13 638.2 → 13 764.8 МиБ (+~1%; колебания 12.3–16.4 ГиБ только в фазах загрузки), working set средний снизился 17.6 → 12.5 ГиБ.
- **T05 persistence:** `Trainee=200` сохранился после F5, перезапуска и автозагрузки; снимок 47 настроек и перерасчёт XP подтверждены.
- **Ограниченная проверка 101/101 с экспериментальным `PDA-Shadow`:** одиночный 2ч active soak прошёл (7200 с, 0 крашей/Lua-ошибок), но следующий запуск упал с native-ошибкой `UE4SS`/`PDAWarm` (ESR-076).

### Важно и известные ограничения

- Поддерживаемая конфигурация релиза — **активный профиль 100/101 без экспериментального `PDA-Shadow`**. Полный 101/101 с `PDA-Shadow` нестабилен (ESR-076) и не рекомендуется.
- Релиз опубликован по явному решению владельца от 18.12.2026 с зафиксированным waiver и известными ограничениями; это **не** заявление о полном GAME-PASS. Формальные ворота T01–T09/T10/P02 полностью не закрыты: часть сценариев T03/T04/T05/T07/T08/T09, Steam 2ч+ soak/100 циклов/forced-dynamic и полная матрица GOG/Steam × ASI/UE4SS не выполнялись; ESR-076 и ESR-077 остаются OPEN. Подробнее: `RELEASE-2.6.1.md` и `CHANGELOG-2.6.1.md` в поставке.
- Возможны отдельные пики кадров на старте/первом открытии КПК (как у baseline 2.6); это измеренные значения на тестовом стенде, а не гарантия FPS на любом оборудовании.

### Установка

Выберите **одну** редакцию — ASI **или** UE4SS — и установите соответствующий ZIP целиком через Vortex. Отдельно требуются подходящий загрузчик (Ultimate ASI Loader x64 для ASI либо UE4SS для UE4SS) и MCM. Отключите старые редакции ESR и удалите неустановленные файлы прежних версий. В архиве `Stalker2/` находится в корне; исходники поставляются отдельным Source ZIP. Сохраните резервную копию сохранений перед установкой.

## EN

### Changes

- Added universal dynamic ABI discovery for unknown game builds: layouts are derived and validated from live objects and signatures, and the mod stays fail-closed when validation fails. Known Steam 2.1.1 and GOG 2.1.0 profiles are retained as reference profiles.
- Fixed empty analytics, blueprint and opaque-data sets, including zero-kill saves, and fresh-campaign quest maps containing active entries with zero completed counts (ESR-073, ESR-074, ESR-075).
- Removed periodic BT17 frame hitches (~145–178 ms every ~4 s on PDA/menu transitions, ESR-077): validated MCM layout metadata is now cached and revalidated with checked reads instead of repeating full property-name resolution on every 4-second poll.
- Optimized repeated metadata scans, reflected-property caching and UE4SS hook handling; reduced scheduling delays for MCM, rank and PDA jobs.
- Preserved approved default XP balance, 8 ESR tiers, 4 game ranks, death penalty, 47 MCM settings, Russian localization and the native PDA UI. Common log: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.

### Performance and stability (measured BT18 evidence, 100/101 profile)

- **GOG 2.1.0 ASI, external PresentMon 2.6.1, 165 s:** mean 16.742 ms, p50 16.658, p95 18.457, p99 20.187, max 325.048 ms; frames >50/>100 ms — 3/3 (startup and first UI open) versus 44 frames >100 ms with periodic hitches on BT17. No recurring ~4-second hitch pattern.
- **Steam 2.1.1 ASI/UE4SS, 165 s, known:** mean 16.735/16.744 ms, p95 18.350/17.804, p99 23.154/19.834; isolated spikes only at startup/UI transitions, no recurring 4-second pattern.
- **GOG 2.1.0 ASI 100/101:** 100/100 death + native auto-reload cycles (4354 s, ~72.6 min), 0 crashes, 0 Lua errors; segment mean private bytes 13,633.5 → 13,638.2 → 13,764.8 MiB (+~1%; 12.3–16.4 GiB swings only during reload phases), mean working set fell from 17.6 to 12.5 GiB.
- **T05 persistence:** `Trainee=200` persisted across F5, restart and auto-load; the 47-setting snapshot and XP recalculation were confirmed.
- **Limited 101/101 check with experimental `PDA-Shadow`:** a single 2-hour active soak completed (7200 s, 0 crashes/Lua errors), but the next launch crashed with a native `UE4SS`/`PDAWarm` error (ESR-076).

### Important known limitations

- The supported release configuration is the **active 100/101 profile without the experimental `PDA-Shadow` mod**. The full 101/101 profile with `PDA-Shadow` is unstable (ESR-076) and is not recommended.
- This release was published by explicit owner decision on 2026-12-18 with a documented waiver and known limitations; it is **not** a claim of full GAME-PASS. Formal T01–T09/T10/P02 gates are not completely closed: parts of T03/T04/T05/T07/T08/T09, Steam 2-hour+/100-cycle/forced-dynamic runs and the full GOG/Steam × ASI/UE4SS matrix were not performed; ESR-076 and ESR-077 remain OPEN. See `RELEASE-2.6.1.md` and `CHANGELOG-2.6.1.md` in the package.
- Isolated startup/first-PDA-open frame spikes are still possible (as with baseline 2.6); measured values are specific to the test setup and are not an FPS guarantee for every system.

### Installation

Choose **one** edition — ASI **or** UE4SS — and install the complete matching ZIP through Vortex. A compatible loader (Ultimate ASI Loader x64 for ASI or UE4SS for UE4SS) and MCM are required separately. Disable old ESR editions and remove undeployed files from previous versions. `Stalker2/` is at the archive root; corresponding sources are supplied separately in the Source ZIP. Back up saves before installation.
