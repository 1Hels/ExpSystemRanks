# ExpSystemRanks 1.0.16 — Embedded OOZ / NativeDeathReader 1.1
Частная тестовая сборка. Базовые архивы: ExpSystemRanks 1.0.15b и NativeDeathReader 1.0, соответствующие исходники NativeDeathReader_1.0_GitHub_Review_Source. Внутренний VERSION Lua намеренно оставлен исходным 1.0.21-SPLIT-TEST. Новый протокол: DECODER source=ooz_embedded.

## Сборка
Установить Python 3 и LLVM Clang/LLD 17 x64, добавить в PATH. Выполнить `python build_native.py`. Сборка без Windows SDK: Clang Windows target + LLD, системные KERNEL32.dll и msvcrt.dll. Требуется x64 CPU с SSE4.1. win_support.s реализует проверку страниц стека и служебный символ _fltused. Релизная конфигурация без assert, как предыдущая сборка декомпрессора. Исходный C-парсер сохранён, изменена только часть распаковки, включая выделение общей decode_campaign для тестов. OOZ работает в процессе игры; это не песочница. Не использовать непроверенные сторонние сохранения. Проверка CRC и размеров не гарантирует безопасность при повреждениях. При внутреннем сбое декодера возможен вылет игры. Нативная Windows DLL собрана кросс-компилятором на Linux; исполнение под Windows не проверено. Поддержка путей GOG/STEAM/EOS сохранена, фактическое чтение всех изданий не проверено. Game Pass не поддерживается.

## Пакетирование
`python integration/assemble_private_test.py --main "ExpSystemRanks_1.0.15b.zip" --native "ExpSystemRanks_NativeDeathReader_1.0.zip" --dll winbuild/DCRNativeMulti.dll --out ExpSystemRanks_1.0.16_Vortex_TEST.zip --private-test`
Скрипт проверяет точные SHA256 базовых архивов. Lua отличается от исходника только тремя точечными изменениями (см. integration/main.lua.patch), MCM и enabled.txt побайтово идентичны.

## Тесты
INTEGRATION_TESTS.txt — новый интерфейс C и синтетический контейнер (7 случаев), тесты Linux. TEST_RESULTS.txt — предыдущие тесты OOZ и Lua. WINDOWS_PE_REPORT.txt — анализ Windows PE, импорты и экспорт. PREVIOUS_INTEGRATION_NOTES.md — исторический отчёт предварительного этапа, его прежний блокер устранён. Реальные CampaignsSave.sav и запуск Windows DLL ещё не проверены. OOZ имеет GPLv3+, см. COPYING и THIRD_PARTY_NOTICES.md. Не публиковать объединённый мод на Nexus до проверки прав и лицензионных обязательств.
