# D03 owner authorization и исправление D04-F1 — 2026-12-16

**Статус:** D03 owner-authorized (notices updated); D04-F1 исправлен в исходнике, проверка в CI.
**Прогресс:** 69/100 → 70/100; до боевого теста 67/75 → 68/75 (≈91%); стадия 4/7.

## D03

2026-12-16 владелец в чате заявил: «D03 даю полные права» (ранее: «права на распространение NativeDeathReader/OOZ (D03) — права даю»).

Сделано:
- обе копии `ExpSystemRanks_ASI_2.4/THIRD_PARTY_NOTICES.md` и `ExpSystemRanks_ASI_2.4/Source/THIRD_PARTY_NOTICES.md` обновлены идентично;
- раздел `Outstanding permission` заменён на `Permission status`: сохранена историческая оговорка (архивное review notice само по себе не давало новой публичной лицензии; ранее разрешение не было установлено), затем зафиксировано подтверждение владельца от 2026-12-16 о полных правах на распространение NativeDeathReader-derived кода и модифицированного комбинированного native reader вместе с OOZ, включая соответствующие исходники;
- GPLv3-or-later текст, attribution Powzix и `OOZ_COPYING.txt` сохранены; отметка, что notice фиксирует provenance/owner authorization и не является независимой юридической оценкой;
- `WORK_ITEMS.md` D03 переведён в `OWNER-AUTHORIZED (notice updated)` и зачтён 1 балл блока «Подготовка допуска».

Ограничение: это запись решения владельца, а не независимая юридическая экспертиза; D04 AI review выполнен отдельно.

## D04-F1

В `ExpSystemRanks_ASI_2.4/Source/ooz/kraken.cpp` неиспользуемый helper `BitReader_ReadGammaX` получил явную проверку допустимости `lz`/`forced` и сдвигов вместо assert-only guard, который удаляется в `NDEBUG`. Условие: `lz` в 1..23, `forced` в 0..7, `31-lz-forced >= 0`, `lz+forced+1 < 32`; иначе функция возвращает 0, не меняя bitreader. Достижимые пути декодера helper не использовали (grep по всему Source: единственное вхождение — определение), поэтому поведение рабочих декодеров не меняется.

- `test_ooz_scalar_bounds.py` расширен проверками `ReadGammaX`: ноль, недопустимые `lz`/`forced`, диапазон 1..23 с проверкой результата, `bits` и `bitpos`.
- `THIRD_PARTY_NOTICES.md` дополнен записью о новом guard; обе копии notices идентичны.
- Локально: `py_compile` теста PASS, notices byte-identical PASS. Полный ASan/UBSan и сборка — в CI кандидата.
