# ExpSystemRanks 2.6 — Performance & PDA Update

## RU
- Ускорена инициализация опыта при загрузке сохранений: расчёт выполняется независимо от открытия КПК.
- Карточки опыта и ранга создаются независимо от готовности расчёта XP.
- Исправлено запаздывающее выравнивание интерфейса КПК: размеры рассчитываются в момент создания карточек, когда движок предоставляет необходимые данные.
- Оптимизированы повторные проверки игровых привязок и планирование задач ранга, MCM и интерфейса; добавлено кэширование проверенного Tick-адреса.
- Улучшено восстановление опыта и интерфейса при загрузке более ранних сохранений и после смерти.
- Сохранены баланс XP по умолчанию, система рангов, настройки MCM и штраф за смерть.
- Проверены известные профили Steam и GOG 2.1 на тестовой Alpha 6.

## EN
- Faster XP initialization during save loading, independent of opening the PDA.
- XP and rank cards are created independently of XP calculation readiness.
- Fixed delayed PDA layout adjustments: panel sizes are calculated during card creation whenever the engine provides valid measurements.
- Optimized binding retries and scheduling of rank, MCM and UI tasks, with validated Tick address caching.
- Improved XP and UI recovery when loading earlier saves and after death.
- Preserved default XP balance, rank system, MCM settings and death penalty.
- Known Steam and GOG 2.1 profiles tested on Alpha 6.
