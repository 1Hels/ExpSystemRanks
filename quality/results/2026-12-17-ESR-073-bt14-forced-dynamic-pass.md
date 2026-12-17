# ESR-073 — forced-dynamic Battle Test 14: реальный PASS (Steam 2.1.1 ASI)

**Дата:** 2026-12-17
**Задача:** ESR-073, [Issue #25](https://github.com/1Hels/ExpSystemRanks/issues/25)
**Кандидат:** Battle Test 14, SHA `de59b1dcc3162a2aa912a8c5bd3a0e007c12d4f3` (код dev `20138234e962102dcfe7a296d4535c0c94601a48`)
**Подтверждение владельца:** «работает» (виджеты КПК заполнились в реальной игре).
**Статус:** ESR-073 GAME-VERIFIED для forced-dynamic ASI Steam 2.1.1; Issue #25 CLOSED. Это не полный GAME-PASS ESR 2.6.1 и не разрешение на релиз. Остальные комбинации differential (Steam UE4SS, GOG 2.1.0 ASI/UE4SS) и default dynamic остаются в ESR-072/этапе 4.

## Реальный лог (приватный, изучен локально)

- Файл `ExpSystemRanks.log` в Steam `Stalker2\Binaries\Win64`: 431 строка, 15 057 байт, mtime 12:21:43.
- Установленные бинарники: `ESRNativeCore.dll` SHA256 `8463426631ebd6fff159716cc4c8c197e4ccf923ca0cc266f4e745b071e884c4` (BT14), `ExpSystemRanksASI.asi` SHA256 `d44f34fc94c8988cbdbb826ad359f45eeb2572e0aeb85be85c30180e454c53a6`.
- Заголовок: `ESR Native Core 2.6.1 Battle Test 14`, `ESR_ADAPTER=ASI`, `PROFILE DYNAMIC layout (experimental)`, `DISCOVERY_OK; DYNAMIC_LAYOUT forced experiment; reference ABI validated at runtime`; env-флаги `ESR_ALLOW_UNKNOWN_LAYOUT=1`/`ESR_FORCE_DYNAMIC_LAYOUT=1` были установлены в User-окружении на момент запуска (после проверки сняты).
- Dynamic probes:
  - `ANALYTICS_KILL_PAIR_COUNT=4` → `ANALYTICS_LAYOUT_REFERENCE_DISAMBIGUATED` → `ANALYTICS_LAYOUT_REFERENCE_MATCH` → `ANALYTICS_DYNAMIC_ACTIVE`;
  - `BLUEPRINT_PAIR_COUNT=0` → `BLUEPRINT_LAYOUT_REFERENCE_VALIDATED` → `BLUEPRINT_DYNAMIC_ACTIVE`;
  - `OPAQUE_CHAIN_PAIRS=0` → `OPAQUE_CHAIN_LAYOUT_REFERENCE_VALIDATED` → `OPAQUE_CHAIN_CANDIDATE artifact=0x4e0 anomaly=0x588 blueprint=0x5d8` → `OPAQUE_CHAIN_DYNAMIC_ACTIVE`;
  - `EXTERNAL_LAYOUT_DYNAMIC_ACTIVE`;
  - `TIME_LAYOUT_DYNAMIC_NATIVE_REFERENCE_CONFIRMED` + `TIME_LAYOUT_REFERENCE_METADATA_CONFIRMED`;
  - `TABLE_LAYOUT_DYNAMIC_ACTIVE`, `TABLE_ARTIFACT_OFFSET=0x4e0`, `TABLE_ANOMALY_OFFSET=0x588`, `TABLE_BLUEPRINT_OFFSET=0x5d8`, `SID_ANCHORS_DYNAMIC_OK`, `SID_ALL_18_VERIFIED`, `XP_SOURCE_FAILURE_MASK=0`.
- XP/UI:
  - `XP_STABLE_SAMPLE=1..3` → `XP_STABLE_COMMIT` → `XP_COMBINED`: `death_penalty_total=0`, `kill_xp=71`, `core_xp=234`, `total_xp_candidate=534`, `preview_tier=1`, `next_threshold=2000`, `main_quests=1`, `locations=6`, `regions=1` (совпадает с known-профилем BT10–BT12);
  - `UI_DATA_READY`, `UI_NATIVE_21_ROW_OK`, `UI_ROW_MOUNT_DATA_READY=1`, `UI_LAYOUT_21_OK`, `UI_RESULT=0`, `UI_NATIVE_OK`, `UI_ICON_CUSTOM_SET=1/9`; виджеты заполнены по подтверждению владельца.
- Шум загрузки/выхода: ранние `METADATA_PASS_REJECT class cache identity changed` / `candidate identity changed before publish` (recovery cause 7/5/19) и финальный `METADATA_PASS_REJECT object metadata unavailable` при выходе — штатное восстановление/завершение, не дефект. `XP_HOLD`/`XP_LOAD_CONTEXT_LOST` в конце — потеря контекста при выходе.

## Сопоставление fail-before / pass-after

- **Fail-before:** BT11–BT13 forced-dynamic логи: UI монтировался, но данных не было (`UI_DATA_PENDING`, нет `UI_DATA_READY`/`XP_COMBINED`); причины последовательно: analytics ambiguity/time metadata-less (BT11), пустой acquired blueprint set (BT12), пустой artifact/anomaly/rare set (BT13). В BT13 подтверждены analytics/blueprint/time/external, оставался `OPAQUE_CHAIN_PAIRS=0`.
- **Pass-after:** BT14 forced-dynamic лог и подтверждение владельца выше: все dynamic probes активированы, `TABLE_LAYOUT_DYNAMIC_ACTIVE`, XP 534 и UI-данные готовы; виджеты заполнены.
- **Закрытие:** ESR-073/Issue #25 переводится в CLOSED по реальному логу BT14 и визуальному подтверждению владельца. Изменения `0f08728`, `c5d0892`, `2013823` проверены в production-пути на реальной игре; отрицательные контроли (BT11–BT13) сохранены.

## Артефакт BT14

- Pre-release: https://github.com/1Hels/ExpSystemRanks/releases/tag/battle-test-14
- ASI ZIP: 756 108 байт, SHA256 `2295302e3bf1469a2cc5bd0ecdbd5377cf48851b268daea2b4cd5e29d38061e0`;
- UE4SS ZIP: 757 143 байт, SHA256 `65c25fb02d0e0e52b47320537b5dbb74d0590582080c147fecb31eff2a51f6b7`;
- Source ZIP: 1 000 707 байт, SHA256 `08ddde50f015cd437e2194e36457c6fce4dd43ea02e89d34a35295b6082887bd`.

## Остаток ESR-072 (этап 4)

- Steam 2.1.1 ASI forced dynamic — PASS (этот отчёт).
- Steam 2.1.1 UE4SS forced dynamic — NOT RUN.
- GOG 2.1.0 ASI/UE4SS forced dynamic — NOT RUN.
- Known-профиль на BT14 без env-флагов — ожидается штатный `PROFILE STEAM 2.1.1 layout`; BT12 known PASS, изменения BT13–BT14 затрагивают только dynamic-ветки.
- После дифференциального PASS во всех комбинациях — решение о dynamic по умолчанию для неизвестных сборок. Неизвестные сборки без env-флагов пока остаются read-only.

**Прогресс:** 72/100, подготовка 70/75 (≈93%), стадия 4/7; новых весовых баллов нет (D05 уже зачтён, полный GAME-PASS не присвоен). Рекомендуемый уровень размышлений — high.
