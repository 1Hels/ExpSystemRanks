# Mandatory ESR project instructions (AGENTS.md)

Read this file before any change, build, packaging or delivery. These are owner requirements, not optional suggestions.

- Every playable test or release must be directly installable using Vortex. The actual downloadable ZIP must contain Stalker2/ at archive root, never a nested ZIP or an extra version/repository directory. ASI runtime: Stalker2/Binaries/Win64/ExpSystemRanksASI.asi and DCRNativeMultiASI.dll; include required icons and MCM assets in their existing game-relative paths. UE4SS runtime must use its appropriate mod paths.
- Keep source archives separate. Runtime archive must not contain source, build intermediates, old binaries or logs. Preserve required license notices.
- GitHub Actions artifact downloads must themselves be the installable ZIP: upload the staged directory CONTENTS, not a prebuilt ZIP. Validate the downloaded archive layout before delivering whenever accessible. No manual extraction or repacking by the owner.
- Always provide a direct download link in chat for the exact tested build. Check successful CI, artifact existence, commit SHA, required files, nonempty binaries, PE x64, archive root and hashes. Do not claim a build exists if not verified. Delete previous compiled binaries before compiling. Embed and verify version marker in the new binary and log. Stable log name: ExpSystemRanks.log.
- Use GitHub as canonical source and CI for compilation. Work in a dev branch; do not overwrite approved stable versions or publish to Nexus without owner approval.
- Primary manual test platform is GOG. Steam only for material changes to signatures/dispatch/platform compatibility and final release validation; avoid redundant switches. Reuse existing diagnostic logs for offline tests.
- ESR 2.5 target: one native core shared by ASI and UE4SS thin loader wrappers, not duplicated Lua logic. Dynamic address resolution, safe runtime layout validation, unified dispatch. Keep approved XP balance, ranks, death penalty, MCM, localization and PDA UI intact unless owner requests changes.
- Preserve working releases; clearly distinguish compile tests, offline tests and real game tests. No unsupported success claims. Investigate logs before asking owner to repeat a test. Keep updates concise and in Russian.

## Mandatory quality and acceptance gate (owner directive, 2026-12-15)

- Every development branch must carry forward `quality/DEFECT_REGISTER.md`,
  `quality/TEST_MATRIX.md`, `quality/ACCEPTANCE.md` and the audit harness.
  No deletion of old evidence; append entries or explicitly supersede them.
- Use durable ESR-NNN IDs. For every defect record symptom, affected version,
  environment, evidence (commit/log and exact event or line), root cause
  confidence, correction, regression test, all failed and passed attempts,
  and closure evidence. Distinguish reported, reproduced, fixed in source,
  host-tested, game-tested and verified on original failing configuration.
- Never mark an issue closed from successful compilation or a model of its
  logic. Exercise the actual production function, include a negative control,
  and preserve the fail-before/pass-after evidence. If actual UE behavior
  cannot be tested offline, explicitly mark that scenario blocked.
- Before a runtime change, read historical fixes, the current defect ledger,
  last accepted baseline and test results. Preserve balance, UI, platform
  guard, validated save behavior, old fixes and compatible packaging.
- Release requires green regression and acceptance checks, no open P0/P1
  affecting normal use, real-game GOG and Steam ASI/UE4SS matrix, failed-user
  configuration evidence or a demonstrated equivalent reproduction, fault
  recovery, performance and memory-growth checks. Explicit owner approval.
  A waiver must name risk/evidence and may not hide a failure.
- Keep a results log keyed to exact tested SHA/build, not just version name.
  Record negative, positive, skipped and blocked cases; do not overwrite
  earlier results. Do not publish raw user saves, logs, personal data or memory
  addresses to this public repository.
- Current audit baseline: `0ae54017c2b0f5265f32f8571d9ccd3a8f77f71e`.
  Alpha 2 is not accepted. Do not publish a new runtime artifact merely for
  changing documentation or to silence a failing audit test.

## Continuous audit gate clarification (owner directive, 2026-12-15)
- The instruction to continue without intermediate confirmation is a work-depth/cycle instruction, NOT permission to lower the acceptance gate or jump to packaging. Repeat review, negative reproduction, source correction, regression, independent re-review and coverage review until every available pre-game check is complete. A passing subset or a green CI is not sufficient. Record explicit blockers separately and do not classify unfinished offline work as game-only.
- Battle Test 1 (1d25bce672cd) was prematurely prepared and is WITHDRAWN from recommended game testing. Preserve its evidence, do not distribute/recommend it. No new runtime candidate while reproducible offline P0/P1 defects, unresolved offline architectural review or incomplete pre-game coverage remain. No automatic packaging from this audit branch. Release gate remains unchanged.
- End each execution report with exact verified results, outstanding blockers, next audit focus and recommended reasoning level (medium/high). Do not promise unbounded or background execution.

## Постоянное правило непрерывной разработки (уточнение владельца, 2026-12-15)

- Команды владельца «продолжай», «делай», «приступай» и запрос на исправление/ревизию означают продолжение фактической разработки с последней подтверждённой контрольной точки, а не выдачу очередного отчёта. Это правило сохраняется между чатами и версиями; повторного напоминания не требуется. В начале новой сессии прочитать AGENTS.md, quality/ACCEPTANCE.md, актуальный реестр, матрицу и последний отчёт из рабочей ветки GitHub; сверить HEAD и точный SHA последнего проверенного runtime.
- В рамках доступного исполнения продолжать самостоятельно по всем этапам: анализ исходников → воспроизведение дефекта на старом коде → исправление → отрицательный и положительный регрессионные тесты → полный обязательный CI → анализ фактических логов → независимая повторная ревизия → исправление новых замечаний и повторный полный прогон. Не останавливаться после одного коммита, одного зелёного теста, зелёного CI, отчёта о прогрессе или перехода на следующий этап, если остаётся выполнимая работа. Не запрашивать промежуточного подтверждения для уже согласованных действий.
- Не подменять продолжение работы обещаниями, перечислением планов, повторением прежних результатов или преждевременной выдачей боевой сборки. Обновления о ходе работ не заменяют работу. Не пропускать этапы и не менять критерии допуска; сохранять все отрицательные и положительные результаты с точным SHA. Если тест упал — выяснить причину, исправить и повторить, не ослабляя критерии ради зелёного статуса.
- Цель текущего цикла — кандидат, прошедший все доступные предыгровые проверки и допускаемый к реальному боевому тесту по регламенту; не путать этот допуск с GAME-PASS или разрешением на публичный релиз. Только после исчерпания доступных предыгровых проверок и выполнения предусмотренных разрешений формировать проверяемый Vortex-архив. Полный релиз по-прежнему требует игровых испытаний и явного одобрения владельца.
- Допустимые причины остановки до цели: обязательная внешняя зависимость (реальная игра, недоступные данные/инструменты, решение владельца) либо фактический предел времени/контекста/исполнения текущего сеанса. Внешний блокер одного сценария не отменяет остальные доступные независимые проверки. При вынужденном завершении записать в GitHub точный HEAD, проверенный SHA, фактические результаты, незавершённые тесты, блокеры и конкретный следующий шаг; следующий запрос «продолжай» возобновляет работу оттуда без повторного согласования. Не утверждать, что работа идёт в фоне или что недоступные тесты выполнены.
- В каждом отчёте указывать стадию/этап и долю завершённых этапов (не выдумывать процент трудоёмкости), рекомендуемый уровень размышлений, новые фактически выполненные действия, ссылки на коммиты и CI, а также оставшиеся реальные блокеры. Не повышать готовность за отчёт без выполненных проверок.

## Уточнение владельца: общий процент запланированной работы (2026-12-15)

- В каждом отчёте первым показателем готовности указывать оценочный взвешенный процент всей запланированной работы, а не отношение номера текущего этапа к числу этапов. Номер этапа и число завершённых этапов оставлять отдельным справочным показателем.
- Использовать фиксированные блоки, веса, начисленные баллы и основания из `quality/WORK_PROGRESS.md`; отдельно показывать оценку подготовки до боевого теста. Это инженерная оценка трудоёмкости, не измеренные часы, не вероятность безошибочной работы и не разрешение на выпуск. Не засчитывать BLOCKED/NOT RUN как PASS. Изменять баллы только по фактически новым результатам или явно обоснованной переоценке; изменения весов фиксировать отдельно. Зелёный повтор без нового результата не повышает процент.
- Новая система отчётности не меняет ни одного критерия допуска, не сокращает тесты и не отменяет внешние зависимости. Стадия 4/7 может сохраняться при изменении общего процента.

## Прозрачная пооперационная отчётность (уточнение владельца, 2026-12-15)

- Вести `quality/WORK_ITEMS.md` вместе с `quality/WORK_PROGRESS.md`: стабильный ID операции, вес, зачтённые баллы, фактический статус, ссылки на доказательства, оставшийся критерий и ответственный. Перед работой сообщать ID/цель и текущий прогресс; в ходе сообщать реальные наблюдения; по завершении — изменения файлов и точные SHA/CI, отрицательные и положительные результаты, что осталось, изменение баллов до/после. Отдельно различать разработку, подготовку тестов, HOST-PASS, GAME-PASS и внешние блокеры. Не начислять баллы за повтор отчёта, повтор зелёного CI без нового результата или обещание. При блокере ясно указать конкретный необходимый материал или решение. Изменения объёма/весов только с обоснованием и сохранением истории. Это дополнение к регламенту, не разрешение на преждевременный выпуск.

## Обязательная регистрация всех багрепортов (решение владельца, 2026-12-15)

- Каждый багрепорт ESR, присланный владельцем (в том числе пересланный отзыв тестера, текст, скриншот, журнал или видеозапись), регистрировать в GitHub в текущей рабочей ветке в `quality/DEFECT_REGISTER.md` до начала исправления. Не оставлять сообщение только в чате. Правило действует для всех последующих версий и должно переноситься вместе с регламентом в новые рабочие ветки.
- Новый самостоятельный дефект получает следующий свободный постоянный ESR-ID; повторное проявление существующего дефекта дополняет его историю новым наблюдением, не стирая предыдущие записи. При неоднозначной связи помечать её как предполагаемую, а не объединять неподтверждённые случаи. Не пропускать неполные отчёты: регистрировать REPORT и отмечать неизвестные поля.
- Фиксировать дату поступления, версию игры и ESR, платформу, редакцию, известную конфигурацию, симптомы, ожидаемое/фактическое поведение, условия и шаги воспроизведения, предварительный приоритет, статус, ссылку на обезличенное доказательство, недостающие данные и критерий закрытия. Отделять сообщение пользователя от установленной причины. Вести историю исправлений, отрицательных/положительных тестов, SHA и CI, включая повторные появления после исправления.
- Репозиторий публичный: размещать только безопасное обезличенное описание и допустимые выдержки. Не публиковать сырые пользовательские журналы, сохранения, персональные данные, секреты, адреса памяти или приватные вложения; оригиналы сохранять вне публичного GitHub, если они доступны. Для чувствительных деталей оставить отметку о наличии приватного материала. Не публиковать эксплуатационные подробности потенциальных уязвимостей.
- В ответе владельцу указывать ESR-ID (или существующий ID при повторе), фактический статус и ссылку на запись/коммит. Если GitHub недоступен или запись не подтверждена, сообщить об этом явно, не утверждать, что репорт зарегистрирован. Не менять статус на CLOSED до выполнения ACCEPTANCE.md. Регистрация сама по себе не увеличивает процент готовности.

- Дополнительно к реестру: для каждого нового самостоятельного багрепорта создавать GitHub Issue с ESR-ID в заголовке, а для повторного случая добавлять обезличенное наблюдение в существующий Issue (если его нет, создать). Перед публикацией проверить открытые и закрытые Issues на дубли; не раскрывать приватные материалы и потенциально эксплуатационные технические детали. Связывать Issue и запись реестра, коммиты исправлений и результаты CI. Если Issues отключены или недоступны, сохранить запись в реестре и явно сообщить ограничение; не утверждать, что Issue создан. Закрывать Issue только при выполнении критериев закрытия дефекта. В ответе давать ссылку на Issue и/или подтверждённую запись реестра.

## Область проекта и точность рабочих заданий

- ExpSystemRanks — мод одиночной игры S.T.A.L.K.E.R. 2, разрабатываемый владельцем репозитория. Рабочие задачи относятся к его исходникам, расчёту опыта, рангам, MCM, КПК, совместимости сохранений, устойчивости, производительности, сборке и тестированию. Не расширять область работы на сторонние системы.
- В начале каждой итерации указывать конкретный ID задачи, ожидаемое игровое поведение, допустимые изменения и критерий проверки. Предпочитать тесты изолированных функций игровой логики на синтетических данных и штатные интерфейсы игры/инструментов, где они доступны. Если проверка требует внешней игровой среды или специализированного разрешённого инструмента, отметить это явно и продолжить независимые доступные задачи.
- Описывать результаты точно и по существу: симптом, причина (если подтверждена), изменение, тесты, доказательства. Не заменять существенные технические факты эвфемизмами, не скрывать ограничения и не пытаться обходить средства безопасности. Не включать в публичные отчёты лишние чувствительные детали. Все существующие проверки безопасности, права авторов, регрессии, история дефектов и шлюзы приёмки сохраняются.

## Сохранение контрольных точек разработки

- При возобновлении работы сверять фактический HEAD рабочей ветки, последний проверенный SHA и результаты завершённых CI: ответ в чате может быть неполным, хотя изменения уже сохранены в репозитории.
- После существенного завершённого этапа (изменение исходников, завершение регрессии, подтверждение исправления) сохранять в `quality/WORK_PROGRESS.md` или соответствующем отчёте ID задачи, результат, SHA, ссылки на доказательства, невыполненные проверки и следующий шаг. Не считать незавершённый этап пройденным. При отсутствии новых результатов не создавать дублирующие записи и не начислять баллы.
- Если рабочий сеанс прерван, восстанавливать работу по последней подтверждённой контрольной точке. Причину прерывания указывать только при наличии достоверной информации; по одному факту прерывания её не устанавливать. Соблюдать все действующие ограничения и проверки безопасности.

## Формат взаимодействия с владельцем: GitHub как основной журнал (2026-12-15)

- По решению владельца полные инженерные отчёты о разработке, тестировании и приёмке сохранять в GitHub в существующих документах `quality/` и, при необходимости, в отдельном датированном файле `quality/results/`. Указывать всё, что требовалось в развёрнутом отчёте в чате: этап, ID задачи, взвешенный процент, рекомендуемый уровень размышлений, выполненные действия, положительные и отрицательные результаты, причины и исправления, SHA, CI, оставшиеся проверки, блокеры и следующую контрольную точку. Не публиковать приватные материалы или недопустимые технические сведения.
- Обычный итог в чате делать кратким: «Выполнено» и ссылка на подтверждённый отчёт соответствующей итерации. Если работа завершена лишь частично или заблокирована, сообщать это явно вместо ложного подтверждения полного выполнения. Существенные ограничения, ошибки доступа и необходимые решения владельца сообщать непосредственно. Вопросы, выбор направления и ссылки на реально подготовленные файлы для скачивания оставлять в чате; краткие уведомления о ходе работы — по необходимости.
- Это изменение места и формата отчётности, а не изменение правил разработки, тестирования, приёмки, лицензирования, безопасности, регистрации багрепортов и расчёта прогресса. Все прежние критерии сохраняются. Не использовать GitHub как способ обхода ограничений; не переносить туда недопустимое содержание. Не скрывать невыполненные работы. Выполнять доступные согласованные операции в текущем сеансе, без обещаний фоновой работы.

## Решение владельца: D04 — AI-ревизия безопасности (2026-12-16)

- У владельца нет возможности привлечь внешнего человеческого эксперта для независимой security-ревизии. Решением владельца независимая security-ревизия D04 может быть выполнена AI-агентом/моделью, не участвовавшими в разработке и аудите проверяемой ревизии (предпочтительно другой агент/вендор, например Muse Ember).
- Обязательные условия: замороженный точный commit SHA и SHA256 артефактов; read-only проверка исходников, бинарников, workflow и CI-логов; промт `quality/D04_AI_REVIEWER_PROMPT.md`; письменный отчёт с методологией, ограничениями, находками/severity/доказательствами, остаточными рисками и вердиктом; запрет менять runtime-код, бинарники, баланс, UI/MCM и создавать новый runtime-кандидат/архив. Отчёт сохраняется в `quality/results/` и фиксируется коммитом.
- Саморевизия того же агента/модели, которая выполняла исправления или аудит, не считается независимой. Если другого агента/модели нет, владелец может явно назначить AI-ревизором ту же модель в новом чистом сеансе, но это фиксируется как ограничение/waiver с остаточным риском, а не как полная независимость.
- AI-ревизия D04 не заменяет реальные игровые проверки, проверку архива/платформ и финальное одобрение владельца. Она закрывает только пункт D04 в оговорённом объёме; 1 балл D04 начисляется только после принятия письменного отчёта ревизора, а исправления находок требуют повторной проверки.

## Ссылки на скачивание в чате (решение владельца, 2026-12-16)

- При сборке любой релизной или тестовой версии (runtime/source ZIP, артефакты GitHub Actions) всегда указывать в ответе в чате прямые ссылки на скачивание всех подготовленных артефактов: минимум ASI и UE4SS, при наличии — Source, с именем файла, размером и SHA256. Не ограничиваться ссылкой на отчёт или общую страницу запуска.
- Ссылки должны вести на точные проверенные артефакты конкретного SHA; если прямая ссылка недоступна, явно сообщить об этом и дать ссылку на run/страницу с артефактами.
- Дополнительно сохранять проверенные ZIP в `C:\Users\РусланПК\Downloads\ESR-<version>-<stage>\` и указывать локальный путь в чате: встроенный браузер OpenCode не может войти в Google/GitHub, и ссылки Actions-артефактов без авторизации дают 404.
- В той же папке создавать Windows `.url`-ярлыки на точные ссылки скачивания/страницу запуска (двойной клик открывает браузер по умолчанию, а не боковую панель OpenCode); при выдаче результата можно также открыть точный URL в браузере по умолчанию через `Start-Process`.
- **Публичная доставка (решение владельца, 2026-12-17, ESR-037):** GitHub Actions artifacts — только CI/внутреннее зеркало; их ссылки не давать пользователям как основной канал (требуют входа/истекают, редиректят на временный `productionresultssa*.blob.core.windows.net`, Chrome Safe Browsing периодически ложно блокирует скачивание). Для пользователей и ссылок в чате публиковать проверенные ZIP как вложения **GitHub Release**: тестовые кандидаты — только `prerelease` с явной пометкой «test candidate, not final release»; стабильный release — только после выполнения ворот приёмки и явного одобрения владельца; существующие release/tag не перезаписывать. В release прикладывать ASI, UE4SS и отдельный Source ZIP, сохраняя notices.
- После публикации Release обязательно проверить каждый asset по публичному URL без авторизации (HTTP 200, размер и SHA256 совпадают с проверенными CI/локальными файлами) и давать в чате прямые ссылки `https://github.com/<owner>/<repo>/releases/download/<tag>/<asset>` с именем, размером и SHA256; локальные `.url`-ярлыки направлять на Release-ссылки, Actions-ссылку на run оставлять только как зеркало/диагностику.
- Если Chrome Safe Browsing заблокирует и Release-asset, не отключать защиту браузера и не объявлять проблему решённой: использовать локальный проверенный файл и отдельно решать вопрос доверенного канала/подписи кода (Nexus/Vortex — только с одобрения владельца).
