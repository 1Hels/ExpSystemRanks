# ESR-066 — metadata scan не завершается: 60-секундный expiry и повтор с нуля, UI/MCM/ранги/XP не привязываются

**Дата:** 2026-12-16
**Ветка:** `dev/2.6.1-quality-audit` (кандидат: `candidate/2.6.1-battle-test-2`, commit `7695aadd4c3b828e1b87f9a7a65bae5c645b5659`)
**Кандидат:** ESR 2.6.1 Battle Test 2, ASI edition, marker `ESR Native Core 2.6.1 Battle Test 2`
**Платформа из лога:** GOG 2.1 layout (`PROFILE GOG 2.1 layout`), `ESR_ADAPTER=ASI`
**Статус:** REPORT/REPRO из игровых логов (Battle Test 2/3/4); причина — CODE (высокая уверенность); первые два фикса HOST-PASS, но боевые тесты BT3/BT4 показали остаточные проблемы (см. ниже); третий фикс HOST-PASS (dev CI 49815329200, SHA `07c738369af0d17ffa087cf00888321b0f3c2ff8`), не CLOSED до боевого теста Battle Test 5.
**Приоритет:** P1 (кандидат не выполняет основные функции на реальной игре владельца)
**Issue:** [#17](https://github.com/1Hels/ExpSystemRanks/issues/17)

## Симптом (сообщение владельца)

- В разделе «Статистика» КПД нет виджетов ESR (скриншот приложен владельцем).
- Изменение параметров MCM ни на что не влияет.
- Изменения, которые должны менять фактический игровой ранг, ни на что не влияют.
- В логах (два запуска) нет ошибок запуска ядра, но мод фактически не работает.

## Доказательство из логов (обезличено, сырые логи не публикуются)

Оба лога начинаются корректно:

```text
ESR Native Core 2.6.1 Battle Test 2
ESR_ADAPTER=ASI
ESR_LOG_FILE=ExpSystemRanks.log
DISCOVERY_OK all addresses resolved; reference verified
PROFILE GOG 2.1 layout
Ready; automatic discovery; F7 reflection, rank sync and PDA
```

Далее в обоих запусках:

- первый metadata-pass завершается очень рано и публикует пустые привязки:
  `UI_EARLY_CONTROLLERS=0`, `UI_EARLY_ENGINES=0`, `UI_EARLY_PAGES=0`, `METADATA_PASS_COMPLETE=<early>`;
- затем идёт повторяющийся цикл:
  `METADATA_RECOVERY_CAUSE=7` → `METADATA_PASS_BEGIN=<t>` → через ~60 c
  `METADATA_PASS_REJECT registry change or expiry` → снова `METADATA_PASS_BEGIN`;
- в основном логе: `METADATA_PASS_BEGIN` 19, `METADATA_PASS_REJECT registry change or expiry` 17; в копии: 17 begin / 16 reject; `METADATA_PASS_COMPLETE` после раннего — 0;
- производительность: `PERF ui_search calls=~130..242 total_us=~17..29 млн max_us=до ~0.6 млн` за 60-секундное окно — сканирование занимает десятки секунд CPU на окно;
- отсутствуют любые рабочие маркеры: нет `XP_LOAD_*`, `XP_MANAGER_SCAN_AT_MS`, `STATS_OK`, `XP_STABLE_COMMIT`, `total_xp_candidate`, `XP_COMBINED`, `MCM_MANAGER_FOUND`, `MCM_SETTINGS_READY`, `MCM_SETTINGS_APPLIED`, `RANK_*`, `UI_PDA_ACTIVE_PAGE_BOUND`, `UI_NATIVE_*`, `UI_LAYOUT_*`;
- `PERF_DISPATCH_QUEUED=0`, `TICK_CACHE_HITS=0`, `TICK_CACHE_MISSES=0` — dispatch/ранги/UI не запускались.

Сводка `summarize_game_log.py`: `profile=GOG`, `events={}`, `rank_rejections={}`, XP candidates 0. То есть ядро загрузилось и discovery прошёл, но привязки к PlayerController/UI/MCM не опубликованы; XP/смерть/ранги/MCM/UI не работают, потому что `context=false`, `engine_matches=0`, `ui_manager_matches=0` (cause=7 = 1|2|4).

## Причина (CODE, высокая уверенность)

`metadata_scan.inc`:

- `metadata_scan_step()` при `!s->active` полностью сбрасывает `MetadataScan` и **очищает весь кэш классов** `metadata_classes[32768]`;
- при `now - s->started > 60000`, изменении `chunks` или уменьшении `num` вызывается `metadata_reject("registry change or expiry")`, после чего следующий вызов снова стартует с `cursor=0` и снова очищает кэш классов;
- каждый `metadata_scan_step()` за один вызов worker-цикла обрабатывает бюджет `META_US=15ms`/`META_ITEMS=4096`, но проверка бюджета стоит только после пачек по 64 объекта/класса; в реальной игре с большим/модифицированным GUObjectArray одна пачка может занимать десятки-сотни миллисекунд (в логе max вызова `ui_search` до ~0.6 c), поэтому за 60 c пасс не успевает пройти весь реестр;
- по истечении 60 c пасс отбрасывается и начинается заново с нуля, снова сбрасывая кэш классов — бесконечный livelock. Ранний пасс успевает завершиться только до загрузки мира, когда реестр ещё мал, и публикует нули (`UI_EARLY_*=0`).

Уверенность высокая: лог показывает точный цикл `METADATA_PASS_BEGIN` → `REJECT registry change or expiry` каждые ~60 c, отсутствие complete-пассов после загрузки мира и полное отсутствие привязок/событий; код однозначно сбрасывает прогресс и кэш на каждом новом пассе.

## Исправление (план)

1. Не сбрасывать полезный кэш классов и прогресс сканирования при бюджетном таймауте/повторе; отличать реальное изменение реестра (chunk/уменьшение num/identity) от превышения 60 c.
2. Устранить дорогие повторные `FName::ToString` для тысяч Function-объектов на каждом пассе (проверять кандидатов по классу/кэшу/имени без полного перебора имён, либо кэшировать результаты по object identity/class).
3. Сохранить консервативную валидацию перед публикацией (все посещённые chunks, class identities, binding revalidation) и корректно обрабатывать рост реестра во время скана.
4. Добавить офлайн-регрессию на реальной функции `metadata_scan_step` с большим реестром/дорогими именами и 60-секундным сценарием: старый код должен не завершать пасс/повторять reject, исправленный — завершать с корректными bindings; плюс отрицательные контроли на реальное изменение registry/identity.
5. После исправления — новый кандидат и повторный боевой тест владельцем.

## Локальное подтверждение исправления

Изменения в `metadata_scan.inc`:
- при `now - started > 60000` пасс больше не отбрасывается: `started` продлевается, курсор и `seen_chunks` сохраняются;
- кэш классов `metadata_classes` сохраняется между пассами; при реальном изменении identity класса кэш очищается и пасс отклоняется (следующий пересоберёт его), реальные изменения `chunks`/уменьшение `num`/`names_ok=false` по-прежнему отклоняют пасс;
- для Function/DelegateFunction введён кэш владельца `metadata_owners` (8192 direct-mapped, ключ owner+owner FName id): имя функции через `FName::ToString` запрашивается только у владельцев, которые могут быть `ui_owners`, `Obj`, `KismetSystemLibrary`, lifecycle-владельцами (`W_StatisticPage_C`, `W_PDABookView_C`, `UserWidget`, LoadingScreen/LoadScreen/SaveLoad); остальные тысячи Function-объектов пропускаются без дорогого резолва имени;
- `test_metadata_scan.py` расширен сценарием длинного пасса (`1000` → `70000+`): старый архивный `test_metadata_final_header_baseline.inc` под `PRIOR` даёт `er == -1` без публикации, исправленный `metadata_scan.inc` завершает пасс `er == 1` с `rank_fn=obj(0)` и `rank_pc=obj(3)`; существующие проверки бюджета/registry/identity сохранены.

Локальный прогон (host clang, без ASan runtime, только удалены sanitizer-флаги во временной копии теста):

```text
BASELINE NEGATIVE REPRO: actual automatic metadata scan consumes full registry before returning
PASS actual staged metadata scan: bounded count/time, retained live state, complete rank/UI/MCM publish, duplicate engine and registry/class/read failures, growth; ambiguous pages not bound
ESR-030 final registry header and ESR-066 long scan expiry replay passed
ESR-030 final registry header and ESR-066 long scan expiry replay passed
local_meta_test_exit=0
```

Это локальная проверка harness; полный ASan/UBSan и игровая перепроверка — в CI и новом кандидате.

## CI и новый кандидат

- Dev: commit `8e8aa521b91d21033ae673b9f9bf392b4b759c8b`, CI [49803105161](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803105161) audit `153440093377` / windows `153440094169` SUCCESS и security screen [49803104761](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803104761) SUCCESS. Журнал: `PASS actual staged metadata scan...`, `ESR-030 final registry header and ESR-066 long scan expiry replay passed` (дважды: PRIOR и исправленный), `AUDIT SUMMARY {'PASS': 672, 'FAIL': 0, 'ERROR': 0}`, clean rebuild byte identity.
- Новый кандидат: ветка `candidate/2.6.1-battle-test-3`, commit `47142f268d20eafade9e1edf5512de13f3efda0f`; build [49803661335](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661335) job `153441997179` SUCCESS, audit [49803661624](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661624) jobs `153441999124`/`153441998646` SUCCESS, security [49803661093](https://github.com/1Hels/ExpSystemRanks/actions/runs/49803661093) SUCCESS. Marker `ESR Native Core 2.6.1 Battle Test 3`, 672/0/0, clean rebuild byte identity; все три ZIP скачаны и проверены `verify_vortex_archive`/`verify_source_archive` PASS. Ссылки и инструкция — в [2026-12-16-battle-test-3-candidate.md](2026-12-16-battle-test-3-candidate.md).
- Реальная игра владельцем ещё не перепроверялась; после установки Battle Test 3 ожидаются `METADATA_PASS_BEGIN` → `METADATA_PASS_COMPLETE` с ненулевыми `UI_EARLY_CONTROLLERS/ENGINES/PAGES`, далее `XP_LOAD_*`, `MCM_*`, `UI_PDA_ACTIVE_PAGE_BOUND`, `XP_COMBINED`/`XP_STABLE_COMMIT`. До подтверждения ESR-066 не CLOSED.

## Повторное наблюдение после Battle Test 3 (2026-12-16)

Владелец установил Battle Test 3 (ASI) и сообщил: снова не работает. Лог (приватный, 104 строки, 3533 байта, GOG 2.1):
- marker `ESR Native Core 2.6.1 Battle Test 3`, `ESR_ADAPTER=ASI`, discovery/Ready OK;
- два ранних paсса завершились с `UI_EARLY_CONTROLLERS=0/ENGINES=0/PAGES=0` (`METADATA_PASS_COMPLETE` в 122965046 и 122971843);
- третий пасс шёл ~3 минуты (видны `UI_LIFECYCLE_METADATA`, `PERF ui_search` 14.6/52.7/29.9 млн us за окна) и завершился `METADATA_PASS_REJECT class cache identity changed` на ~123159796;
- следующий пасс после ~2 минут — `METADATA_PASS_REJECT object metadata unavailable`;
- XP/MCM/RANK/UI-маркеры снова отсутствуют.

Причина остаточного отказа (CODE):
1. первый фикс сохранял `metadata_classes` между пассами, но валидация в конце пасса проверяла **все** старые записи кэша, включая классы, которые в текущем пассе уже не используются; если ранний/транзиентный класс стал недействителен, пасс отклонялся с `class cache identity changed`;
2. `metadata_derived()` для каждого нового класса обходил всю цепочку суперклассов, вызывая `FName::ToString` на каждом предке; на большом реестре это оставляло пасс слишком долгим (десятки секунд CPU в окне), за время которого объекты успевали измениться → `object metadata unavailable`/повтор.

Второй фикс (в исходнике):
- `metadata_classes` переведён на direct-mapped кэш (без линейного probing) с полем `epoch`; при старте пасса epoch увеличивается, lookup/insert помечают запись текущим epoch, валидация проверяет только записи текущего epoch, старые очищаются без отклонения пасса;
- классификация классов стала рекурсивной с мемоизацией (`metadata_class_type_depth`): тип суперкласса (включая PlayerController-наследование) вычисляется один раз и кэшируется, а не обходится заново для каждого класса; `metadata_derived` удалён;
- добавлены регрессии: запись кэша с текущим epoch и невалидным binding отклоняет пасс, запись со старым epoch не мешает завершению пасса; long-scan expiry replay сохранён.

Локальный прогон `test_metadata_scan.py` (host clang, без ASan runtime): PASS всех сценариев, включая новые epoch-проверки. CI: dev [49808967532](https://github.com/1Hels/ExpSystemRanks/actions/runs/49808967532) attempt 2 SUCCESS (attempt 1 — сетевой apt 403), security [49808967423](https://github.com/1Hels/ExpSystemRanks/actions/runs/49808967423) SUCCESS. Новый кандидат **Battle Test 4**: `candidate/2.6.1-battle-test-4`, SHA `e76cde11a914d72d208dc165febd28953ad4fca7`; CI [49809950915](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950915)/[49809950816](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950816)/[49809950919](https://github.com/1Hels/ExpSystemRanks/actions/runs/49809950919) SUCCESS, три ZIP скачаны/сверены; отчёт: [2026-12-16-battle-test-4-candidate.md](2026-12-16-battle-test-4-candidate.md). До боевой проверки BT4 ESR-066 не CLOSED.

## Повторное наблюдение после Battle Test 4 (2026-12-16)

Владелец установил Battle Test 4 (в логе `ESR_ADAPTER=UE4SS`, GOG 2.1) и сообщил «снова не работает». Приватный лог: 65 строк, 2474 байта:
- marker `ESR Native Core 2.6.1 Battle Test 4`, `ESR_ADAPTER=UE4SS`, `PROFILE GOG 2.1 layout`, `LAYOUT_ABI_PREFLIGHT_UNVERIFIED` (известный профиль layout активирован, preflight выборки не прошёл);
- первый metadata-пасс начался `METADATA_PASS_BEGIN=124808984`; через ~60 с — `METADATA_PASS_REJECT class cache identity changed`; далее пассы повторяются (`METADATA_PASS_BEGIN=124869078`, reject; `METADATA_PASS_BEGIN=124943406`), `METADATA_PASS_COMPLETE` нет;
- `PERF ui_search` 19.7/24.9/26.0 млн us за 60-секундные окна; XP/MCM/RANK/UI-маркеры отсутствуют (только early lifecycle metadata).

Причина (CODE):
1. валидация кэша классов по-прежнему **отклоняла весь пасс**, если хотя бы одна запись текущего epoch становилась невалидной к концу длинного пасса (флаги/identity класса меняются во время загрузки/жизни мира); длительность пасса (~60 с) делала это вероятным;
2. несмотря на фильтр владельцев, каждый объект всё ещё требовал несколько отдельных `ReadProcessMemory` (`o+0xc`, `o+8`, `o+0x10`, `cls+0x18`, `owner+0x18`), а бюджет `META_US=15000` при `Sleep(100)` в worker-цикле давал низкую пропускную способность; пасс не успевал завершиться быстро, поэтому попадал в окно изменений реестра.

Третий фикс (в исходнике):
- `metadata_collect` читает 40 байт объекта одним `rd(o,ob,40)` (flags/idx/cls/FName/owner) вместо 3–4 отдельных чтений;
- `metadata_class_type_depth` при попадании в direct-mapped кэш не делает лишний `rd(cls+0x18)`; identity проверяется на финальной валидации;
- owner-кэш Function-объектов индексируется по указателю владельца без чтения `owner+0x18` на каждом Function;
- финальная валидация кэша классов **очищает невалидные/старые записи вместо отклонения пасса**; корректность кандидатов по-прежнему проверяется `valid_binding` в `metadata_commit`, а реальные изменения registry/headers/read failures остаются fail-closed (`registry change`, `chunk changed/read failed`, `object metadata unavailable`, `candidate identity changed before publish`);
- `META_US` увеличен до 60000 для более полного использования разрешённого бюджета скана; `test_metadata_scan.py` обновлён: mode5 использует шаг 100000us, current-epoch и old-epoch невалидные записи очищаются без срыва пасса (проверяется `binding.obj != 0xdead`), long-scan expiry replay сохранён; локальный прогон PASS.

Требуется новый кандидат Battle Test 5 и боевая проверка. До неё ESR-066 не CLOSED.
- Dev CI третьего фикса: SHA `211acb1` упал на неиспользуемой `metadata_cache_clear` (`-Werror,-Wunused-function`); исправлено в `07c738369af0d17ffa087cf00888321b0f3c2ff8` (удалён helper). CI [49815329200](https://github.com/1Hels/ExpSystemRanks/actions/runs/49815329200) audit `153482958115`/windows `153482957386` SUCCESS: metadata tests PASS, `ESR-030 final registry header and ESR-066 long scan expiry replay passed`, 672/0/0, clean rebuild byte identity; security [49815329145](https://github.com/1Hels/ExpSystemRanks/actions/runs/49815329145) SUCCESS. Локальная проверка компиляции `probe.c` host clang с флагами сборки (`-Wall -Wextra -Werror`) PASS.

## Независимое ревью субагентом и четвёртый фикс (2026-12-16)

Перед выдачей очередного кандидата изменения `metadata_scan.inc`/`test_metadata_scan.py` были переданы отдельному субагенту-ревьюеру (read-only). Ревью подтвердило удаление неиспользуемой `metadata_cache_clear` (CI-ошибка `-Wunused-function`) и выявило:

1. **Fail-open при очистке current-epoch записей кэша классов:** если запись, использованная в текущем пассе, теряла identity, валидация просто очищала её и продолжала `metadata_commit`; кандидат мог быть классифицирован по устаревшему типу. Исправлено: при первом использовании записи в новом пассе проверяется `name_id` класса (при несовпадении класс переклассифицируется), а финальная валидация при несовпадении `name_id`/нечитаемости **отклоняет пасс** (`class cache identity changed`); старые epoch-записи по-прежнему безопасно очищаются.
2. **Owner-кэш без identity и fail-open пропуск Function:** кэш владельца был привязан только к указателю, без epoch/name id, а ошибка чтения имени владельца возвращала `1` (пропуск функции), что могло привести к успешному коммиту с нулевым набором функций. Исправлено: `MetaOwner` содержит `owner,id,epoch,flags`; при первом использовании владельца в пассе проверяется `owner+0x18` name id (при смене — перечитывается имя/flags), ошибки чтения owner/имени возвращают `0` (пасс отклоняется, fail-closed), `owner=0` также отклоняется.
3. **Тесты:** добавлены текущий-epoch invalid → reject без публикации, old-epoch invalid → очистка и успешный пасс, owner read failure (`mode=12`) → reject, stale/old-epoch owner cache с нулевыми flags → перечитывается и `uf[0]` находится; long-scan expiry replay сохранён. Локальный `test_metadata_scan.py` PASS, `probe.c` host clang с флагами `build.sh` (`-Wall -Wextra -Werror`) компилируется без ошибок.
4. Замечание ревьюера о пропускной способности worker-цикла (`Sleep(100)`/один slice на итерацию) учтено как остаточный риск; текущий фикс снижает число `ReadProcessMemory` на объект до одного и проверяет owner/class identity один раз за пасс, поэтому ожидается существенное ускорение; при необходимости отдельного изменения worker-цикла — следующий шаг.

Кандидат Battle Test 5 (`172d8a3`) был собран до получения ревью и **не выдавался владельцу**; после четвёртого фикса требуется новый кандидат Battle Test 6. До боевой проверки ESR-066 не CLOSED.

## Влияние на прогресс

Новых баллов нет; D05-кандидат Battle Test 2 не прошёл боевую проверку по основному сценарию. D05 следует считать требующим повторной сборки/проверки нового SHA; оценка подлежит пересмотру после исправления и подтверждения. GAME-PASS не присваивался.
