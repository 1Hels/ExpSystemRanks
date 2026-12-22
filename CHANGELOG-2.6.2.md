# ExpSystemRanks 2.6.2 — Dynamic-only ABI, reliability and lifecycle update

## RU

### Изменения
- **Dynamic-only ABI в ядре:** известные профили (`game_profiles[]`), PE-отпечатки, привязка платформ и точные байтовые тела FText удалены из production include graph и скомпилированного ядра; они сохранены только в тестовых фикстурах исходников (`game_profiles.h`, `test_known_text_profiles.h`). Активация и все ABI-пробы выполняются динамически по сигнатурам/живым объектам; `ESR_DISABLE_DYNAMIC_LAYOUT=1` — fail-closed kill switch.
- **ESR-072:** пустая карта квестов новой кампании принимается по структурной проверке (уникальный map-кандидат + reference-валидированная карта с 0 завершённых) без требования известного профиля; иначе fail-closed.
- **ESR-082:** read-only ABI preflight при старте UE4SS повторяется до 10 раз × 100 мс при временной установке hook, затем fail-closed; серия BT24 UE4SS 10/10 (GOG + Steam 2.1.5 с внешним sigfix) без `LAYOUT_ABI_PREFLIGHT_UNVERIFIED`.
- **Платформа:** `esr_death_set_platform(0)` (AUTO); при одновременно существующих сохранениях GOG и STEAM и Death Penalty > 0 требуется явный `DCR_platform.txt` (`GOG`/`STEAM`), иначе fail-closed `multiple_platforms_set_DCR_platform_txt_and_restart`.
- **Сохранены исправления 2.6.1:** кэш разметки MCM (ESR-077, устранение периодических фризов КПК), ускоренное восстановление metadata после reload (ESR-078), 64-слотовая проверка extent, исправления пустых наборов аналитики/blueprint/opaque (ESR-073–075), A09 и прежняя совместимость MCM/сохранений.
- Баланс XP, 8 уровней ESR, 4 игровых ранга, штраф за смерть, 47 настроек MCM, локализация и штатный КПК не изменялись. Единый журнал: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.

### Проверки и ограничения
- BT24 (`a14dfff`) и финальная сборка `v2.6.2`: GOG 2.1.0 ASI/UE4SS visible UI, Steam 2.1.5 ASI/UE4SS (внешний sigfix), полная цепочка КПК до `UI_NATIVE_OK`, XP 27107/tier 8 (GOG) и 534/tier 1 (Steam), 0 ошибок; ESR-078 reload PASS (≈14.3/14.2 с после Continue); T06/T07 (8 уровней/4 ранга, Death Penalty=10, penalty 2340→2350, XP rebase) PASS; T10 death/reload 10/10 PASS; ESR-077 frame-proxy без повторяющегося ~4-секундного паттерна фризов; 30-мин soak и elevated PresentMon — на финальном SHA (см. GitHub Release notes).
- Поддерживаемый профиль — **100/101 без экспериментального `PDA-Shadow`**; `PDA-Shadow`/ESR-076 исключены из проверок и разработки этого релиза.
- Steam 2.1.5 + UE4SS требует внешний совместимый фикс сигнатур (Nexus 3405), в архив не входит; ASI работает без него.
- T11/ESR-004/ESR-079–081 исключены из предрелизных требований по решению владельца (недоступная сборка 27328483 и чужие системы; новые багрепорты ожидаются после публичного распространения). D04 независимая security-ревизия пропущена до новых распоряжений владельца (промт и прежний отчёт сохранены).
- Остаточные time native reference/empty-data fallback константы валидируются рантайм-структурно; отдельный реальный fresh-campaign на неизвестной Steam 2.1.5 фиксируется в отчёте.

## EN

### Changes
- **Dynamic-only ABI core:** known executable profiles (`game_profiles[]`), PE fingerprints, platform mapping and exact FText reference bodies were removed from the production include graph and compiled core; they remain only in Source test fixtures (`game_profiles.h`, `test_known_text_profiles.h`). Activation and all ABI probes are dynamic via signatures/live objects; `ESR_DISABLE_DYNAMIC_LAYOUT=1` remains a fail-closed kill switch.
- **ESR-072:** fresh-campaign empty quest map is accepted through structural validation (unique map candidate + reference-validated zero-completed quest array) with no known-profile requirement; otherwise fail-closed.
- **ESR-082:** UE4SS startup read-only ABI preflight retries up to 10 × 100 ms during transient hook installation, then fails closed; BT24 UE4SS series 10/10 (GOG + Steam 2.1.5 with external sigfix) had no `LAYOUT_ABI_PREFLIGHT_UNVERIFIED`.
- **Platform:** `esr_death_set_platform(0)` (AUTO); if both GOG and STEAM saves exist and Death Penalty > 0, set explicit `DCR_platform.txt` (`GOG`/`STEAM`), otherwise fail-closed `multiple_platforms_set_DCR_platform_txt_and_restart`.
- **2.6.1 fixes retained:** MCM layout cache (ESR-077 hitches), fast metadata recovery after reload (ESR-078), 64-slot extent check, empty analytics/blueprint/opaque fixes (ESR-073–075), A09 and existing MCM/save compatibility. XP balance, 8 tiers, 4 game ranks, death penalty, 47 MCM settings, localization and stock PDA are unchanged. Common log: `Stalker2/Binaries/Win64/ExpSystemRanks.log`.

### Verification and limitations
- BT24 (`a14dfff`) and final `v2.6.2`: GOG 2.1.0 ASI/UE4SS visible UI, Steam 2.1.5 ASI/UE4SS (external sigfix), full PDA chain to `UI_NATIVE_OK`, XP 27107/tier 8 (GOG) and 534/tier 1 (Steam), 0 errors; ESR-078 reload PASS (≈14.3/14.2 s after Continue); T06/T07 (8 tiers/4 ranks, Death Penalty=10, penalty 2340→2350, XP rebase) PASS; T10 death/reload 10/10 PASS; ESR-077 frame proxy showed no recurring ~4 s hitch pattern; 30-min soak and elevated PresentMon are recorded for the final SHA in GitHub Release notes.
- Supported profile: **100/101 without experimental `PDA-Shadow`**; `PDA-Shadow`/ESR-076 are excluded from this release.
- Steam 2.1.5 + UE4SS requires the external compatible signature fix (Nexus 3405), not bundled; ASI needs none.
- T11/ESR-004/ESR-079–081 are excluded from pre-release gating by owner decision (unavailable build 27328483 and foreign systems; new reports expected after public distribution). D04 independent security review is skipped until further owner notice (prompt and prior report preserved).
- Residual time native reference/empty-data fallback constants remain runtime-validated; a separate real fresh-campaign run on unknown Steam 2.1.5 is recorded in the report.
