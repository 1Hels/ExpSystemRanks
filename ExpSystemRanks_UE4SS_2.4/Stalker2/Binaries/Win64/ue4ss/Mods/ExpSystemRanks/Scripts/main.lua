-- ExpSystemRanks 2.2 - standalone live progression and native PDA statistics.
-- Uses ESRLive and DCRNativeMulti; no ZoneRanking dependency.
-- Statistics source: live native game data; PDA is display only.
-- Game rank: KismetSystemLibrary.ExecuteConsoleCommand("XSwitchPlayerRank ...")
-- State/API: <LOCALAPPDATA>\\Stalker2\\Saved\\ExpSystemRanks_State.txt
-- Use only one rank-changing mod. Tested with UE4SS 3.0.1 Beta / STALKER 2 2.1.

local VERSION = '2.2.2'
local TAG = '[EXPSYSTEMRANKS]'
local function log(m) print(TAG .. ' ' .. tostring(m) .. '\n') end
local function valid(o)
    if not o then return false end
    local ok, v = pcall(function() return o:IsValid() end)
    return ok and v == true
end
local function objname(o)
    if not valid(o) then return '' end
    local ok, s = pcall(function() return o:GetFullName() end)
    return (ok and s) and tostring(s) or ''
end
local function childClass(o)
    if not valid(o) then return '' end
    local ok, s = pcall(function() return o:GetClass():GetFullName() end)
    return (ok and s) and tostring(s) or ''
end
local function textOf(o)
    if not valid(o) then return nil end
    local ok, s = pcall(function() return o:GetText():ToString() end)
    return (ok and s) and tostring(s) or nil
end
local function fieldText(slot, name)
    local ok, s = pcall(function() return slot.Data[name]:ToString() end)
    return (ok and s) and tostring(s) or nil
end
local function trim(s)
    return (s:gsub('^%s+',''):gsub('%s+$',''))
end
local function normalize(s)
    if not s then return '' end
    return trim(s:gsub('\194\160',' '):gsub('\226\128\175',' '):gsub('\226\128\137',' '):gsub('%s*\239\188\154%s*$', ''):gsub('%s*:%s*$', ''))
end
local function asNumber(s)
    if not s then return nil end
    s = tostring(s):gsub('[^%d]','')
    return tonumber(s)
end
local function asHours(s)
    local chunks = {}
    for n in tostring(s):gmatch('%d+') do chunks[#chunks+1] = tonumber(n) end
    if #chunks >= 3 then return chunks[1]*24 + chunks[2] + chunks[3]/60 end
    if #chunks == 2 then return chunks[1] + chunks[2]/60 end
    return chunks[1]
end
local cachedPC
local function playerController()
    if valid(cachedPC) then return cachedPC end
    local ok, obj = pcall(FindFirstOf, 'PlayerController')
    cachedPC=(ok and valid(obj)) and obj or nil
    return cachedPC
end
local function playerPawn()
    local pc = playerController()
    if not pc then return nil, nil end
    local ok,p = pcall(function() return pc.Pawn end)
    return pc, ((ok and valid(p)) and p or nil)
end
local function getGameRank()
    local _, pawn = playerPawn()
    if not pawn then return nil end
    local ok, r = pcall(function() return pawn:GetRank() end)
    return (ok and r) and tonumber(r) or nil
end

-- GAMMA rank names/thresholds. Only 4 actual engine values exist.
local XP_THRESHOLDS = {0,2000,3000,5000,8000,12000,17000,24000}
local NAMES = {
    ru={'Новичок','Стажёр','Опытный','Профессионал','Ветеран','Эксперт','Мастер','Легенда'},
    en={'Rookie','Trainee','Experienced','Professional','Veteran','Expert','Master','Legend'},
    uk={'Новачок','Стажер','Досвідчений','Професіонал','Ветеран','Експерт','Майстер','Легенда'},
}
-- Translations for the eight ESR tiers, not the four vanilla engine tiers.
local UI_TEXT = {
    ru={'Звание:', 'Опыт:'}, en={'Rank:', 'Experience:'}, uk={'Звання:', 'Досвід:'},
    ar={'الرتبة:', 'الخبرة:'}, cs={'Hodnost:', 'Zkušenosti:'}, de={'Rang:', 'Erfahrung:'},
    es={'Rango:', 'Experiencia:'}, fr={'Rang:', 'Expérience:'}, it={'Grado:', 'Esperienza:'},
    ja={'ランク：', '経験値：'}, ko={'계급:', '경험치:'}, pl={'Ranga:', 'Doświadczenie:'},
    ['pt-BR']={'Patente:', 'Experiência:'}, sr={'Чин:', 'Искуство:'}, tr={'Rütbe:', 'Deneyim:'},
    ['zh-Hans']={'等级：', '经验：'}, ['zh-Hant']={'等級：', '經驗：'},
}
UI_TEXT['es-419']=UI_TEXT.es
NAMES.ar={'مبتدئ','متدرب','متمرس','محترف','مخضرم','خبير','أستاذ','أسطورة'}
NAMES.cs={'Nováček','Učeň','Zkušený','Profesionál','Veterán','Expert','Mistr','Legenda'}
NAMES.de={'Neuling','Anwärter','Erfahren','Profi','Veteran','Experte','Meister','Legende'}
NAMES.es={'Novato','Aprendiz','Experimentado','Profesional','Veterano','Experto','Maestro','Leyenda'}
NAMES['es-419']=NAMES.es
NAMES.fr={'Novice','Apprenti','Expérimenté','Professionnel','Vétéran','Expert','Maître','Légende'}
NAMES.it={'Novizio','Apprendista','Esperto','Professionista','Veterano','Specialista','Maestro','Leggenda'}
NAMES.ja={'新人','見習い','熟練者','プロ','ベテラン','エキスパート','マスター','レジェンド'}
NAMES.ko={'신참','수습생','숙련자','전문가','베테랑','고수','마스터','전설'}
NAMES.pl={'Nowicjusz','Stażysta','Doświadczony','Profesjonalista','Weteran','Ekspert','Mistrz','Legenda'}
NAMES['pt-BR']={'Novato','Aprendiz','Experiente','Profissional','Veterano','Especialista','Mestre','Lenda'}
NAMES.sr={'Почетник','Приправник','Искусни','Професионалац','Ветеран','Стручњак','Мајстор','Легенда'}
NAMES.tr={'Acemi','Çırak','Deneyimli','Profesyonel','Veteran','Uzman','Usta','Efsane'}
NAMES['zh-Hans']={'新手','见习者','老手','专业人士','老兵','专家','大师','传奇'}
NAMES['zh-Hant']={'新手','見習者','老手','專業人士','老兵','專家','大師','傳奇'}
local displayLanguage='en'
local languageDiagnostic=nil
local GAME_RANK = {0,0,1,1,2,2,3,3}
local COMMANDS={'Newbie','Experienced','Veteran','Master'}

-- XP is counted from independent in-game statistics without a global multiplier.
-- We intentionally omit the ZoneRanking-only faction bonus and real-rank bonus:
-- the latter causes feedback loops; the former requires a ZoneRanking-native DLL.
-- Fixed final XP per in-game statistic, no multiplier.
-- Do not add quest-failure penalties, faction bonuses, or rank bonuses.
-- Kill fallback applies only when both per-type kill counters are zero.
local XP_REWARDS = {
    mutants_Rat = 1,
    mutants_Tushkan = 1,
    mutants_Blinddog = 2,
    mutants_Flesh = 3,
    mutants_Boar = 4,
    mutants_Snork = 5,
    mutants_PseudoDog = 6,
    mutants_Bayun = 8,
    mutants_Bloodsucker = 10,
    mutants_Poltergeist = 10,
    mutants_Burer = 20,
    mutants_Controller = 25,
    mutants_Chimera = 40,
    mutants_Pseudogiant = 50,
    mutants_Deer = 50,
    stalkers_BandFallback = 2,
    stalkers_BandSoft = 4,
    stalkers_BandStandard = 6,
    stalkers_BandReinforced = 8,
    stalkers_BandHeavy = 10,
    stalkers_BandExtreme = 12,
    stalkers_Named = 8,
    stalkers_Unknown = 8,
    stalkers_Zombie = 4,
    headshot = 4,
    stealth = 6,
    knife = 6,
    grenadeThrown = 3,
    mainQuest = 100,
    sideQuest = 40,
    artifact = 60,
    anomaly = 8,
    region = 80,
    location = 20,
    hub = 40,
    blueprint = 40,
    equipmentRepair = 6,
    moneyEarnedPer2500 = 1,
    timeInZonePerHour = 2,
}
local KILL_KEYS = {"mutants_Rat","mutants_Tushkan","mutants_Blinddog","mutants_Flesh","mutants_Boar","mutants_Snork","mutants_PseudoDog","mutants_Bayun","mutants_Bloodsucker","mutants_Poltergeist","mutants_Burer","mutants_Controller","mutants_Chimera","mutants_Pseudogiant","mutants_Deer","FIXED_MOLDY","FIXED_JADED","FIXED_OBJECT","FIXED_COLLAR","stalkers_BandFallback","stalkers_BandSoft","stalkers_BandStandard","stalkers_BandReinforced","stalkers_BandHeavy","stalkers_BandExtreme","stalkers_Named","stalkers_Unknown","stalkers_Zombie","FIXED_PHANTOM"}
local KILL_DEFAULTS = {1,1,2,3,4,5,6,8,10,10,20,25,40,50,50,4,100,100,50,2,4,6,8,10,12,8,8,4,0}
-- Read-only autonomous reader. Opt-in for this session; bind explicitly to loaded slot.
local DEATH_PENALTY_XP = 0
local LEGACY_DEATH_RATE = 25
local deathEnabled, deathBinding, deathSnapshot = false, nil, nil
local deathGeneration, deathPending = 0, false
local deathStart, deathStop, deathStatusPath
local deathError = 'disabled'
local deathObservedPawn, deathCandidateLogged = nil, nil
local deathCandidateKey, deathCandidateAt, deathCandidateStable = nil, nil, false
local function deathConfigPath()
    local base=os.getenv('LOCALAPPDATA')
    if base and base~='' then return base..'\\Stalker2\\Saved\\ExpSystemRanks_DeathPenalty.txt' end
end
local function validDeathRate(value)
    local n=tonumber(value)
    if n and n>=0 and n<=2147483647 and n==math.floor(n) then return math.floor(n) end
    return nil
end
local function deathReadPreference()
    local path=deathConfigPath(); if not path then return 0 end
    local f=io.open(path,'rb'); if not f then return 0 end
    local value=trim(f:read(64) or ''); f:close()
    -- v1.0.18/19 stored only the old Boolean flag.
    if value=='1' then return LEGACY_DEATH_RATE end
    return validDeathRate(value:match('^xp_per_death=(%d+)$')) or 0
end
local function deathWritePreference(rate)
    local path=deathConfigPath(); if not path then return false end
    local f=io.open(path,'wb'); if not f then return false end
    local ok=f:write('xp_per_death='..tostring(rate)..'\n'); local closed=f:close(); return ok~=nil and closed~=nil
end
local function deathLog(t) log('[DEATH] '..t) end
local function deathLocate()
    local candidates={'.\\Mods\\ExpSystemRanks','.\\ue4ss\\Mods\\ExpSystemRanks','.\\Stalker2\\Binaries\\Win64\\ue4ss\\Mods\\ExpSystemRanks'}
    if debug and debug.getinfo then
        local info=debug.getinfo(1,'S')
        local src=info and info.source or ''
        if src:sub(1,1)=='@' then
            local base=src:sub(2):gsub('/','\\'):match('^(.*)\\[Ss]cripts\\[^\\]+$')
            if base then table.insert(candidates,1,base) end
        end
    end
    for _,base in ipairs(candidates) do
        local dll=base..'\\DCRNativeMulti.dll'
        local f=io.open(dll,'rb')
        if f then
            f:close()
            return dll,base..'\\DCR_multi_status.txt'
        end
    end
end
local function deathNativeInit()
    if deathStart and deathStop then return true end
    if not package or type(package.loadlib)~='function' then return false,'package.loadlib missing' end
    local dll,status=deathLocate(); if not dll then return false,'DCRNativeMulti.dll missing' end
    local start,e=package.loadlib(dll,'luaopen_dcr_native'); if not start then return false,tostring(e) end
    local stop,e2=package.loadlib(dll,'luaopen_dcr_stop'); if not stop then return false,tostring(e2) end
    deathStart,deathStop,deathStatusPath=start,stop,status
    return true
end
local function deathParse(text)
    if #text>4096 then return nil,'native status too large' end
    text=text:gsub('\r',''):gsub('\n+$','')
    local gen,at,body=text:match('^GEN (%d+) AT (%d+)\n(.*)$')
    gen,at=tonumber(gen),tonumber(at)
    if gen~=deathGeneration or not at or os.time()-at>12 or at-os.time()>3 then return nil,'waiting for fresh native status' end
    text=body
    if #text>4096 or not text:match('\nOK$') or not text:find('\nDECODER source=ooz_embedded\n',1,true) then return nil,'reader protocol/error: '..text:sub(1,180) end
    local active,count=text:match('^HEADER active_candidate=(%d+) slots=(%d+) raw=%d+\n')
    active,count=tonumber(active),tonumber(count)
    if not active or active>2 or not count or count<1 or count>3 then return nil,'invalid header' end
    local slots,ids,seen={}, {},0
    for line in text:gmatch('[^\n]+') do
        if line:match('^SLOT ') then
            local slot,id=line:match('^SLOT Slot_([012]) id=([A-F0-9]+) deaths=')
            if not slot or #id~=32 or slots[tonumber(slot)] or ids[id] then return nil,'invalid/duplicate slot' end
            slot=tonumber(slot); ids[id]=true; seen=seen+1
            local deaths,penalty=line:match(' deaths=(%d+) penalty=(%d+) analytics_offset=%d+$')
            deaths,penalty=tonumber(deaths),tonumber(penalty)
            if deaths and (deaths>2147483647 or penalty~=deaths*25) then return nil,'invalid penalty' end
            if not deaths and not line:find(' deaths=UNKNOWN',1,true) then return nil,'invalid count' end
            slots[slot]={id=id,deaths=deaths}
        end
    end
    if seen~=count or not slots[active] then return nil,'active slot unavailable' end
    local platform=text:match('\nPLATFORM ([A-Z]+)\n')
    if platform~='GOG' and platform~='STEAM' and platform~='EOS' then return nil,'missing/invalid platform' end
    return {active=active,slots=slots,at=at,count=count,platform=platform}
end
local function deathAccept(snapshot,err)
    local prev=deathSnapshot
    local previousError=deathError
    deathSnapshot=snapshot; deathError=err
    if not snapshot then
        deathCandidateKey=nil; deathCandidateAt=nil; deathCandidateStable=false
        if prev or deathBinding or previousError~=err then deathLog('Unavailable: '..tostring(err)) end
        -- Transient reader failure does not by itself prove a campaign switch.
        -- deathPenalty still refuses to use a missing/stale snapshot.
        return
    end
    if not prev or prev.platform~=snapshot.platform then deathLog('Save platform='..snapshot.platform..' path=%LOCALAPPDATA%\\Stalker2\\Saved\\'..snapshot.platform..'\\SaveGames\\CampaignsSave.sav') end
    local current=snapshot.slots[snapshot.active]
    local candidateKey=tostring(snapshot.active)..':'..current.id
    if deathCandidateKey~=candidateKey or (deathCandidateAt and snapshot.at<deathCandidateAt) then
        deathCandidateKey=candidateKey; deathCandidateAt=snapshot.at; deathCandidateStable=false
    elseif snapshot.at>deathCandidateAt then
        deathCandidateStable=true
    end
    local old=prev and prev.slots[prev.active]
    if not prev or prev.active~=snapshot.active or old.id~=current.id or old.deaths~=current.deaths then
        deathLog(string.format('selected=%d id=%s deaths=%s',snapshot.active,current.id,tostring(current.deaths)))
    end
    if deathBinding and (deathBinding.slot~=snapshot.active or deathBinding.id~=current.id or current.deaths==nil or (old and old.id==current.id and old.deaths and current.deaths<old.deaths)) then
        deathBinding=nil; deathLog('Binding invalidated; automatic rebinding pending')
    end
end
local function deathPoll()
    -- ExecuteInGameThread serializes the small status read with settings and PDA calculations.
    if not deathEnabled or deathPending then return false end
    deathPending=true
    local queued,e=pcall(ExecuteInGameThread,function()
        local ok,err=pcall(function()
            if not deathEnabled or not deathStatusPath then return end
            local _,pawn=playerPawn(); local pawnName=objname(pawn)
            if deathBinding and (pawnName=='' or pawnName~=deathBinding.pawn) then
                deathBinding=nil; deathCandidateLogged=nil
                deathCandidateKey=nil; deathCandidateAt=nil; deathCandidateStable=false
                deathLog('Gameplay context changed; waiting for fresh selected candidate')
            end
            local f=io.open(deathStatusPath,'rb')
            if not f then deathAccept(nil,'waiting for native status'); return end
            local text=f:read(4097) or ''; f:close()
            local snap,why=deathParse(text); deathAccept(snap,why)
        end)
        deathPending=false
        if not ok then deathAccept(nil,tostring(err)) end
    end)
    if not queued then deathPending=false; deathLog('poll scheduling error: '..tostring(e)) end
    return false
end
local function deathObserveGameplay()
    if not deathEnabled then return end
    local _,pawn=playerPawn()
    local pawnName=objname(pawn)
    if pawnName=='' or getGameRank()==nil then return end
    if deathObservedPawn and deathObservedPawn~=pawnName then
        deathBinding=nil; deathCandidateLogged=nil
        deathCandidateKey=nil; deathCandidateAt=nil; deathCandidateStable=false
        deathLog('Pawn changed; waiting for fresh selected candidate')
    end
    deathObservedPawn=pawnName
    local snap=deathSnapshot
    if not snap or os.time()-snap.at>12 then return end
    local slot=snap.slots[snap.active]
    if not slot or slot.deaths==nil then return end
    local key=tostring(snap.active)..':'..slot.id..':'..pawnName
    if deathCandidateLogged~=key then
        deathCandidateLogged=key
        deathLog('PDA candidate slot='..snap.active..' id='..slot.id..' count='..snap.count..' pawn='..pawnName)
    end
    if not deathBinding and (snap.count==1 or (deathCandidateStable and deathCandidateKey==tostring(snap.active)..':'..slot.id)) then
        deathBinding={slot=snap.active,id=slot.id,pawn=pawnName}
        deathLog('Automatic selected-candidate binding (TEST): slot='..snap.active..' id='..slot.id..' deaths='..slot.deaths)
    end
end
local function deathPenalty()
    if not deathEnabled then return 0 end
    local snap=deathSnapshot
    if not deathBinding or not snap or os.time()-snap.at>12 then return nil end
    local slot=snap.slots[snap.active]
    if not slot or deathBinding.slot~=snap.active or deathBinding.id~=slot.id or slot.deaths==nil then return nil end
    return slot.deaths*DEATH_PENALTY_XP
end
local STATS = nil
local LIVE_FRAME, LIVE_READY = nil, false
local STATE = nil
local lastConfirmedDisplay = nil
local LAST_COMMAND_TIME = 0
local lastLogged = ''
local WIDGETS = { parent = nil, title = nil, xp = nil }
local localStateFile = nil
local currentWorld = nil
local lastRightColumnLog = ''

local LABELS = {
    { key = "totalKills", sid = "sid_misc_statisticspack_pda_statistics_totalKills_BTI", texte = { "إجمالي عمليات القتل", "Zářezy celkem", "Gesamte Kills", "Total kills", "Total de muertes", "Asesinatos totales", "Éliminations au total", "Uccisioni totali", "合計キル：", "전체 처치", "Łączna liczba zabójstw", "Total de abatimentos", "Всего убийств", "Укупно убистава", "Toplam öldürme", "Убивств загалом", "总击杀：", "總擊殺：" } },
    { key = "totalKills_stalkers", sid = "sid_misc_statisticspack_pda_statistics_totalKills_stalkers_sBTI", texte = { "أفراد الستالكر", "Stalkeři", "Stalker", "Stalkers", "ストーカー", "스토커", "Stalkerzy", "Сталкеры", "Сталкери", "潜行者", "潛行者" } },
    { key = "totalKills_mutants", sid = "sid_misc_statisticspack_pda_statistics_totalKills_mutants_sBTI", texte = { "مسوخ", "Mutanti", "Mutanten", "Mutants", "Mutantes", "ミュータント", "돌연변이", "Mutanty", "Мутанты", "Мутанти", "Mutant", "变异体", "變異體" } },
    { key = "headshots", sid = "sid_misc_statisticspack_pda_statistics_headshots_BTI", texte = { "إصابات الرأس", "Zásahy do hlavy", "Kopfschüsse", "Headshots", "Tiros a la cabeza", "Disparos a la cabeza", "Tirs en pleine tête", "Colpi alla testa", "ヘッドショット：", "헤드샷", "Strzały w głowę", "Tiros na cabeça", "Выстрелов в голову", "Погодака у главу", "Kafadan vuruş", "Пострілів у голову", "爆头：", "爆頭：" } },
    { key = "stealthKills", sid = "sid_misc_statisticspack_pda_statistics_stealthKills_BTI", texte = { "القتل المتخفي", "Tiché zářezy", "Heimliches Töten", "Stealth kills", "Muertes con sigilo", "Asesinatos con sigilo", "Éliminations furtives", "Uccisioni furtive", "ステルスキル：", "은신 처치", "Zabójstwa po cichu", "Assassinatos furtivos", "Скрытных убийств", "Убистава кришом", "Sessiz öldürme", "Прихованих убивств", "潜行击杀：", "潛行擊殺：" } },
    { key = "knifeKills", sid = "sid_misc_statisticspack_pda_statistics_knifeKills_BTI", texte = { "القتل بالسكين", "Zářezy nožem", "Messer-Kills", "Knife kills", "Muertes a cuchillo", "Asesinatos con cuchillo", "Éliminations au couteau", "Uccisioni con il coltello", "ナイフによるキル：", "대검 처치", "Zabójstwa nożem", "Abatimentos com faca", "Убийств ножом", "Убистава ножем", "Bıçakla öldürme", "Убито ножем", "匕首击杀：", "用刀擊殺：" } },
    { key = "mainQuestsCompleted", sid = "sid_misc_statisticspack_pda_statistics_mainQuestsCompleted_BTI", texte = { "المهام الرئيسيّة المُكتملة", "Dokončené hlavní mise", "Abgeschlossene Hauptmissionen", "Main missions complete", "Misiones principales completadas", "Missions principales accomplies", "Missioni principali completate", "完遂したメインミッション：", "주요 임무 완료", "Wypełnione główne misje", "Missões principais finalizadas", "Завершено основных заданий", "Извршено главних задатака", "Tamamlanan ana görev", "Виконано основних завдань", "主线任务完成：", "完成的主線任務：" } },
    { key = "sideQuestsCompleted", sid = "sid_misc_statisticspack_pda_statistics_sideQuestsCompleted_BTI", texte = { "المهام الجانبية المُكتملة", "Dokončené vedlejší mise", "Abgeschlossene Nebenmissionen", "Side missions complete", "Misiones secundarias completadas", "Missions annexes accomplies", "Missioni secondarie completate", "完遂したサブミッション：", "보조 임무 완료", "Ukończone misje poboczne", "Missões secundárias finalizadas", "Завершено побочных заданий", "Извршено споредних задатака", "Tamamlanan yan görev", "Виконано другорядних завдань", "支线任务完成：", "完成的支線任務：" } },
    { key = "questsFailed", sid = "sid_misc_statisticspack_pda_statistics_questsFailed_BTI", texte = { "المهام الفاشلة", "Neúspěšné mise", "Gescheiterte Missionen", "Missions failed", "Misiones fallidas", "Missions échouées", "Missioni fallite", "任務失敗：", "임무 실패", "Nieudane misje", "Missões fracassadas", "Заданий провалено", "Неуспелих задатака", "Başarısız olunan görev", "Завдань провалено", "任务失败：", "失敗的任務：" } },
    { key = "artifactsFound", sid = "sid_misc_statisticspack_pda_statistics_artifactsFound_BTI", texte = { "القطع الأثرية المُكتشفة", "Nalezené artefakty", "Gefundene Artefakte", "Artifacts found", "Artefactos encontrados", "Artefacts trouvés", "Reperti trovati", "発見したアーティファクト：", "아티팩트 발견", "Znalezione artefakty", "Artefatos encontrados", "Найдено артефактов", "Пронађено артефаката", "Bulunan artefakt", "Знайдено артефактів", "已发现的超自然体：", "已找到的神器：" } },
    { key = "anomaliesDiscovered", sid = "sid_misc_statisticspack_pda_statistics_anomaliesDiscovered_BTI", texte = { "حالات الشذوذ المُكتشفة", "Nalezené anomálie", "Gefundene Anomalien", "Anomalies found", "Anomalías encontradas", "Anomalies trouvées", "Anomalie trovate", "発見したアノマリー：", "이상 현상 발견", "Znalezione anomalie", "Anomalias encontradas", "Найдено аномалий", "Пронађено аномалија", "Bulunan anomali", "Знайдено аномалій", "已发现的特异点：", "已找到的特異點：" } },
    { key = "regionsDiscovered", sid = "sid_misc_statisticspack_pda_statistics_regionsDiscovered_BTI", texte = { "الأقاليم المُكتشفة", "Objevené oblasti", "Entdeckte Regionen", "Regions discovered", "Regiones descubiertas", "Régions découvertes", "Regioni scoperte", "発見した地域：", "지역 발견", "Odkryte regiony", "Regiões descobertas", "Открыто регионов", "Откривено региона", "Keşfedilen bölge", "Відкрито регіонів", "已发现区域：", "已發現的區域：" } },
    { key = "blueprintsFound", sid = "sid_misc_statisticspack_pda_statistics_blueprintsFound_BTI", texte = { "المخططات المُكتشفة", "Nalezené nákresy", "Gefundene Blaupausen", "Blueprints found", "Planos encontrados", "Plans trouvés", "Progetti trovati", "発見した設計図：", "설계도 발견", "Znalezione schematy", "Projetos encontrados", "Чертежей найдено", "Пронађено нацрта", "Bulunan şema", "Знайдено креслень", "已发现的蓝图：", "已找到的藍圖：" } },
    -- Additional PDA counters. Do not depend on localized string IDs being present.
    { key = "equipmentRepairs", sid = "sid_esr_equipmentRepairs", texte = { "Починок снаряжения", "Починок спорядження", "Equipment repairs", "Equipment repaired", "Gear repairs", "Repairs performed" } },
    { key = "grenadesThrown", sid = "sid_esr_grenadesThrown", texte = { "Гранат брошено", "Кинуто гранат", "Grenades thrown", "Grenades used", "Thrown grenades" } },
    { key = "timeInZone", sid = "sid_misc_statisticspack_pda_statistics_timeInZone_BTI", texte = { "الوقت في المنطقة", "Čas strávený v Zóně", "Zeit in der Zone", "Time in the Zone", "Tiempo en la Zona", "Temps passé dans la Zone", "Tempo trascorso nella Zona", "ゾーン滞在時間：", "존의 시간", "Czas spędzony w Zonie", "Tempo na Zona", "Время в Зоне", "Времена у Зони", "Bölge'de geçirilen zaman", "Часу в Зоні", "在变异区度过的时间：", "身處特異區的時間：" } },
    { key = "moneyEarned", sid = "sid_misc_statisticspack_pda_statistics_moneyEarned_BTI", texte = { "القسائم المستلمة", "Obdržené kupony", "Erhaltene Marken", "Coupons received", "Cupones recibidos", "Coupons reçus", "Buoni ricevuti", "受け取ったクーポン：", "쿠폰 획득", "Otrzymane kupony", "Cupons recebidos", "Купонов получено", "Добијено купона", "Alınan kupon", "Купонів отримано", "收到配给券：", "已取得代金券：" } },
}
local SPIELTEXT = {
    ["ar"] = { totalKills = "إجمالي عمليات القتل", totalKills_stalkers = "أفراد الستالكر", totalKills_mutants = "مسوخ", headshots = "إصابات الرأس", stealthKills = "القتل المتخفي", knifeKills = "القتل بالسكين", mainQuestsCompleted = "المهام الرئيسيّة المُكتملة", sideQuestsCompleted = "المهام الجانبية المُكتملة", questsFailed = "المهام الفاشلة", artifactsFound = "القطع الأثرية المُكتشفة", anomaliesDiscovered = "حالات الشذوذ المُكتشفة", regionsDiscovered = "الأقاليم المُكتشفة", blueprintsFound = "المخططات المُكتشفة", timeInZone = "الوقت في المنطقة", moneyEarned = "القسائم المستلمة", statistik = "الإحصائيات" },
    ["cs"] = { totalKills = "Zářezy celkem", totalKills_stalkers = "Stalkeři", totalKills_mutants = "Mutanti", headshots = "Zásahy do hlavy", stealthKills = "Tiché zářezy", knifeKills = "Zářezy nožem", mainQuestsCompleted = "Dokončené hlavní mise", sideQuestsCompleted = "Dokončené vedlejší mise", questsFailed = "Neúspěšné mise", artifactsFound = "Nalezené artefakty", anomaliesDiscovered = "Nalezené anomálie", regionsDiscovered = "Objevené oblasti", blueprintsFound = "Nalezené nákresy", timeInZone = "Čas strávený v Zóně", moneyEarned = "Obdržené kupony", statistik = "Statistiky" },
    ["de"] = { totalKills = "Gesamte Kills", totalKills_stalkers = "Stalker", totalKills_mutants = "Mutanten", headshots = "Kopfschüsse", stealthKills = "Heimliches Töten", knifeKills = "Messer-Kills", mainQuestsCompleted = "Abgeschlossene Hauptmissionen", sideQuestsCompleted = "Abgeschlossene Nebenmissionen", questsFailed = "Gescheiterte Missionen", artifactsFound = "Gefundene Artefakte", anomaliesDiscovered = "Gefundene Anomalien", regionsDiscovered = "Entdeckte Regionen", blueprintsFound = "Gefundene Blaupausen", timeInZone = "Zeit in der Zone", moneyEarned = "Erhaltene Marken", statistik = "Statistik" },
    ["en"] = { totalKills = "Total kills", totalKills_stalkers = "Stalkers", totalKills_mutants = "Mutants", headshots = "Headshots", stealthKills = "Stealth kills", knifeKills = "Knife kills", mainQuestsCompleted = "Main missions complete", sideQuestsCompleted = "Side missions complete", questsFailed = "Missions failed", artifactsFound = "Artifacts found", anomaliesDiscovered = "Anomalies found", regionsDiscovered = "Regions discovered", blueprintsFound = "Blueprints found", timeInZone = "Time in the Zone", moneyEarned = "Coupons received", statistik = "Statistics" },
    ["es"] = { totalKills = "Total de muertes", totalKills_stalkers = "Stalkers", totalKills_mutants = "Mutantes", headshots = "Tiros a la cabeza", stealthKills = "Muertes con sigilo", knifeKills = "Muertes a cuchillo", mainQuestsCompleted = "Misiones principales completadas", sideQuestsCompleted = "Misiones secundarias completadas", questsFailed = "Misiones fallidas", artifactsFound = "Artefactos encontrados", anomaliesDiscovered = "Anomalías encontradas", regionsDiscovered = "Regiones descubiertas", blueprintsFound = "Planos encontrados", timeInZone = "Tiempo en la Zona", moneyEarned = "Cupones recibidos", statistik = "Estadísticas" },
    ["es-419"] = { totalKills = "Asesinatos totales", totalKills_stalkers = "Stalkers", totalKills_mutants = "Mutantes", headshots = "Disparos a la cabeza", stealthKills = "Asesinatos con sigilo", knifeKills = "Asesinatos con cuchillo", mainQuestsCompleted = "Misiones principales completadas", sideQuestsCompleted = "Misiones secundarias completadas", questsFailed = "Misiones fallidas", artifactsFound = "Artefactos encontrados", anomaliesDiscovered = "Anomalías encontradas", regionsDiscovered = "Regiones descubiertas", blueprintsFound = "Planos encontrados", timeInZone = "Tiempo en la Zona", moneyEarned = "Cupones recibidos", statistik = "Estadísticas" },
    ["fr"] = { totalKills = "Éliminations au total", totalKills_stalkers = "Stalkers", totalKills_mutants = "Mutants", headshots = "Tirs en pleine tête", stealthKills = "Éliminations furtives", knifeKills = "Éliminations au couteau", mainQuestsCompleted = "Missions principales accomplies", sideQuestsCompleted = "Missions annexes accomplies", questsFailed = "Missions échouées", artifactsFound = "Artefacts trouvés", anomaliesDiscovered = "Anomalies trouvées", regionsDiscovered = "Régions découvertes", blueprintsFound = "Plans trouvés", timeInZone = "Temps passé dans la Zone", moneyEarned = "Coupons reçus", statistik = "Statistiques" },
    ["it"] = { totalKills = "Uccisioni totali", totalKills_stalkers = "Stalker", totalKills_mutants = "Mutanti", headshots = "Colpi alla testa", stealthKills = "Uccisioni furtive", knifeKills = "Uccisioni con il coltello", mainQuestsCompleted = "Missioni principali completate", sideQuestsCompleted = "Missioni secondarie completate", questsFailed = "Missioni fallite", artifactsFound = "Reperti trovati", anomaliesDiscovered = "Anomalie trovate", regionsDiscovered = "Regioni scoperte", blueprintsFound = "Progetti trovati", timeInZone = "Tempo trascorso nella Zona", moneyEarned = "Buoni ricevuti", statistik = "Statistiche" },
    ["ja"] = { totalKills = "合計キル", totalKills_stalkers = "ストーカー", totalKills_mutants = "ミュータント", headshots = "ヘッドショット", stealthKills = "ステルスキル", knifeKills = "ナイフによるキル", mainQuestsCompleted = "完遂したメインミッション", sideQuestsCompleted = "完遂したサブミッション", questsFailed = "任務失敗", artifactsFound = "発見したアーティファクト", anomaliesDiscovered = "発見したアノマリー", regionsDiscovered = "発見した地域", blueprintsFound = "発見した設計図", timeInZone = "ゾーン滞在時間", moneyEarned = "受け取ったクーポン", statistik = "統計" },
    ["ko"] = { totalKills = "전체 처치", totalKills_stalkers = "스토커", totalKills_mutants = "돌연변이", headshots = "헤드샷", stealthKills = "은신 처치", knifeKills = "대검 처치", mainQuestsCompleted = "주요 임무 완료", sideQuestsCompleted = "보조 임무 완료", questsFailed = "임무 실패", artifactsFound = "아티팩트 발견", anomaliesDiscovered = "이상 현상 발견", regionsDiscovered = "지역 발견", blueprintsFound = "설계도 발견", timeInZone = "존의 시간", moneyEarned = "쿠폰 획득", statistik = "통계" },
    ["pl"] = { totalKills = "Łączna liczba zabójstw", totalKills_stalkers = "Stalkerzy", totalKills_mutants = "Mutanty", headshots = "Strzały w głowę", stealthKills = "Zabójstwa po cichu", knifeKills = "Zabójstwa nożem", mainQuestsCompleted = "Wypełnione główne misje", sideQuestsCompleted = "Ukończone misje poboczne", questsFailed = "Nieudane misje", artifactsFound = "Znalezione artefakty", anomaliesDiscovered = "Znalezione anomalie", regionsDiscovered = "Odkryte regiony", blueprintsFound = "Znalezione schematy", timeInZone = "Czas spędzony w Zonie", moneyEarned = "Otrzymane kupony", statistik = "Statystyki" },
    ["pt-BR"] = { totalKills = "Total de abatimentos", totalKills_stalkers = "Stalkers", totalKills_mutants = "Mutantes", headshots = "Tiros na cabeça", stealthKills = "Assassinatos furtivos", knifeKills = "Abatimentos com faca", mainQuestsCompleted = "Missões principais finalizadas", sideQuestsCompleted = "Missões secundárias finalizadas", questsFailed = "Missões fracassadas", artifactsFound = "Artefatos encontrados", anomaliesDiscovered = "Anomalias encontradas", regionsDiscovered = "Regiões descobertas", blueprintsFound = "Projetos encontrados", timeInZone = "Tempo na Zona", moneyEarned = "Cupons recebidos", statistik = "Estatísticas" },
    ["ru"] = { totalKills = "Всего убийств", totalKills_stalkers = "Сталкеры", totalKills_mutants = "Мутанты", headshots = "Выстрелов в голову", stealthKills = "Скрытных убийств", knifeKills = "Убийств ножом", mainQuestsCompleted = "Завершено основных заданий", sideQuestsCompleted = "Завершено побочных заданий", questsFailed = "Заданий провалено", artifactsFound = "Найдено артефактов", anomaliesDiscovered = "Найдено аномалий", regionsDiscovered = "Открыто регионов", blueprintsFound = "Чертежей найдено", timeInZone = "Время в Зоне", moneyEarned = "Купонов получено", statistik = "Статистика" },
    ["sr"] = { totalKills = "Укупно убистава", totalKills_stalkers = "Сталкери", totalKills_mutants = "Мутанти", headshots = "Погодака у главу", stealthKills = "Убистава кришом", knifeKills = "Убистава ножем", mainQuestsCompleted = "Извршено главних задатака", sideQuestsCompleted = "Извршено споредних задатака", questsFailed = "Неуспелих задатака", artifactsFound = "Пронађено артефаката", anomaliesDiscovered = "Пронађено аномалија", regionsDiscovered = "Откривено региона", blueprintsFound = "Пронађено нацрта", timeInZone = "Времена у Зони", moneyEarned = "Добијено купона", statistik = "Статистика" },
    ["tr"] = { totalKills = "Toplam öldürme", totalKills_stalkers = "Stalker", totalKills_mutants = "Mutant", headshots = "Kafadan vuruş", stealthKills = "Sessiz öldürme", knifeKills = "Bıçakla öldürme", mainQuestsCompleted = "Tamamlanan ana görev", sideQuestsCompleted = "Tamamlanan yan görev", questsFailed = "Başarısız olunan görev", artifactsFound = "Bulunan artefakt", anomaliesDiscovered = "Bulunan anomali", regionsDiscovered = "Keşfedilen bölge", blueprintsFound = "Bulunan şema", timeInZone = "Bölge'de geçirilen zaman", moneyEarned = "Alınan kupon", statistik = "İstatistikler" },
    ["uk"] = { totalKills = "Убивств загалом", totalKills_stalkers = "Сталкери", totalKills_mutants = "Мутанти", headshots = "Пострілів у голову", stealthKills = "Прихованих убивств", knifeKills = "Убито ножем", mainQuestsCompleted = "Виконано основних завдань", sideQuestsCompleted = "Виконано другорядних завдань", questsFailed = "Завдань провалено", artifactsFound = "Знайдено артефактів", anomaliesDiscovered = "Знайдено аномалій", regionsDiscovered = "Відкрито регіонів", blueprintsFound = "Знайдено креслень", timeInZone = "Часу в Зоні", moneyEarned = "Купонів отримано", statistik = "Статистика" },
    ["zh-Hans"] = { totalKills = "总击杀", totalKills_stalkers = "潜行者", totalKills_mutants = "变异体", headshots = "爆头", stealthKills = "潜行击杀", knifeKills = "匕首击杀", mainQuestsCompleted = "主线任务完成", sideQuestsCompleted = "支线任务完成", questsFailed = "任务失败", artifactsFound = "已发现的超自然体", anomaliesDiscovered = "已发现的特异点", regionsDiscovered = "已发现区域", blueprintsFound = "已发现的蓝图", timeInZone = "在变异区度过的时间", moneyEarned = "收到配给券", statistik = "统计数据" },
    ["zh-Hant"] = { totalKills = "總擊殺", totalKills_stalkers = "潛行者", totalKills_mutants = "變異體", headshots = "爆頭", stealthKills = "潛行擊殺", knifeKills = "用刀擊殺", mainQuestsCompleted = "完成的主線任務", sideQuestsCompleted = "完成的支線任務", questsFailed = "失敗的任務", artifactsFound = "已找到的神器", anomaliesDiscovered = "已找到的特異點", regionsDiscovered = "已發現的區域", blueprintsFound = "已找到的藍圖", timeInZone = "身處特異區的時間", moneyEarned = "已取得代金券", statistik = "統計數據" },
}

-- Language evidence comes from the same native FText labels used by the XP reader.
-- No OS locale, new UObject reflection, or settings mutation is needed.
local function detectDisplayLanguage(slots, source)
    local root=objname(source):match('(/Engine/Transient.-%.StatisticPage)')
    local evidence={}
    for _,slot in ipairs(slots or {}) do
        local name=objname(slot)
        if name:find('.StatisticPage.',1,true) and (not root or name:find(root,1,true)) then
            local label=normalize(textOf(slot.Text))
            if label~='' then evidence[label:lower()]=true end
        end
    end
    local scores={}
    local best,bestScore,tie=nil,0,false
    for locale,dict in pairs(SPIELTEXT) do
        local score,seen=0,{}
        for key,label in pairs(dict) do
            if key~='statistik' then
                local normalized=normalize(label):lower()
                if evidence[normalized] and not seen[normalized] then
                    score=score+1; seen[normalized]=true
                end
            end
        end
        scores[locale]=score
        if score>bestScore then best,bestScore,tie=locale,score,false
        elseif score==bestScore and score>0 then
            -- Both Spanish variants deliberately have the same ESR translations.
            if best and UI_TEXT[locale]==UI_TEXT[best] then
                if locale=='es' then best=locale end
            else tie=true end
        end
    end
    local chosen=(bestScore>=2 and not tie and best) or 'en'
    local diagnostic=chosen..' matches='..bestScore..' tie='..tostring(tie)
    if languageDiagnostic~=diagnostic then
        languageDiagnostic=diagnostic
        log('[LANG] '..diagnostic..' source=native_PDA_labels')
    end
    displayLanguage=chosen
    return chosen
end

local keyMap = nil
local function metricKey(s)
    if not s or s == '' then return nil end
    if not keyMap then
        keyMap = {}
        for _,entry in ipairs(LABELS) do
            keyMap[entry.sid] = entry.key
            for _,text in ipairs(entry.texte) do
                local normalized = normalize(text)
                if keyMap[normalized] == nil then keyMap[normalized] = entry.key end
            end
        end
    end
    return keyMap[s] or keyMap[normalize(s)]
end
local function readStatistics()
    local ok, slots = pcall(FindAllOf, 'PDAStatisticsSlot')
    if not ok or not slots then return false, nil end
    local samples={}
    for _,slot in ipairs(slots) do
        if valid(slot) and objname(slot):find('/Engine/Transient',1,true)
            and objname(slot):find('.StatisticPage.',1,true) then
            samples[#samples+1]=slot
        end
    end
    return #samples>0,samples
end
-- All historical counters come from the native live snapshot, not the PDA.
local function xpFromStats(s)
    if not LIVE_READY or not LIVE_FRAME then return nil end
    local v,r=LIVE_FRAME,XP_REWARDS
    local killXP=0
    for i,key in ipairs(KILL_KEYS) do killXP=killXP+v[22+i]*(r[key] or KILL_DEFAULTS[i]) end
    local xp = killXP + v[5]*r.headshot + v[6]*r.stealth + v[7]*r.knife
        + v[8]*r.equipmentRepair + v[9]*r.grenadeThrown
        + math.floor(v[10]/2500)*r.moneyEarnedPer2500
        + v[11]*r.artifact + v[12]*r.anomaly + v[14]*r.blueprint
        + v[17]*r.mainQuest + v[18]*r.sideQuest + v[19]*r.timeInZonePerHour
        + v[20]*r.location + v[21]*r.hub + v[22]*r.region
    local penalty=deathPenalty()
    if penalty==nil then return nil,math.floor(xp),nil end
    return math.max(0, math.floor(xp-penalty)), math.floor(xp), penalty
end
local function tierFor(xp)
    local tier=1
    for i=2,#XP_THRESHOLDS do
        if xp >= XP_THRESHOLDS[i] then tier=i else break end
    end
    return tier
end
local function titleFor(tier)
    return (NAMES[displayLanguage] or NAMES.en)[tier] or '?'
end
local function stateFile()
    if localStateFile then return localStateFile end
    local path = os.getenv('LOCALAPPDATA')
    if path and path ~= '' then
        localStateFile=path .. '\\Stalker2\\Saved\\ExpSystemRanks_State.txt'
    end
    return localStateFile
end
local function saveExternalState(state)
    local path=stateFile()
    if not path then return end
    local ok,err=pcall(function()
        local f=io.open(path,'w')
        if not f then return end
        f:write('format_version=1\n')
        f:write('status=ready\n')
        f:write('language='..displayLanguage..'\n')
        f:write('death_penalty_per_death='..tostring(DEATH_PENALTY_XP)..'\n')
        f:write('experience=' .. tostring(state.xp) .. '\n')
        f:write('death_penalty_enabled=' .. tostring(deathEnabled) .. '\n')
        f:write('death_penalty_total=' .. tostring(state.death_penalty) .. '\n')
        f:write('experience_before_death_penalty=' .. tostring(state.base_xp) .. '\n')
        f:write('death_campaign_id=' .. tostring(deathBinding and deathBinding.id or 'NONE') .. '\n')
        f:write('next_rank_experience=' .. tostring(state.next_xp or 'MAX') .. '\n')
        f:write('experience_to_next_rank=' .. tostring(state.remaining_xp) .. '\n')
        f:write('experience_display=' .. tostring(state.xp_display) .. '\n')
        f:write('gamma_tier=' .. tostring(state.tier) .. '\n')
        f:write('gamma_title_ru=' .. tostring(NAMES.ru[state.tier]) .. '\n')
        f:write('gamma_title_en=' .. tostring(NAMES.en[state.tier]) .. '\n')
        f:write('gamma_title_localized=' .. tostring(state.title) .. '\n')
        f:write('game_rank=' .. tostring(state.actual or -1) .. '\n')
        f:write('game_rank_target=' .. tostring(state.target) .. '\n')
        f:close()
    end)
    if not ok then log('state export error: '..tostring(err)) end
end
local function recalc()
    local xp,base,penalty=xpFromStats(STATS)
    if xp==nil then
        if base==nil then return nil end
        -- Unverified campaign: keep both cards visible, but do not publish a fake
        -- score, reuse a score from another campaign, or issue a rank command.
        STATE=nil
        local signature='pending|'..displayLanguage..'|'..tostring(base)..'|'..tostring(DEATH_PENALTY_XP)
        if lastLogged~=signature then
            lastLogged=signature
            deathLog('Waiting for confirmed campaign; PDA cards remain visible; rank update suspended')
            local path=stateFile()
            if path then
                local f=io.open(path,'w')
                if f then
                    f:write('format_version=1\nstatus=pending\nlanguage='..displayLanguage..'\n')
                    f:write('death_penalty_enabled=true\ndeath_penalty_per_death='..tostring(DEATH_PENALTY_XP)..'\n')
                    f:close()
                end
            end
        end
        -- Never blank the values while the native reader or binding is pending.
        -- A provisional display must not be exported or change the real rank.
        local _,pawn=playerPawn()
        local pawnName=objname(pawn)
        local cached=lastConfirmedDisplay
        local shown=base
        local snap=deathSnapshot
        if cached and pawnName~='' and cached.pawn==pawnName
           and deathBinding and cached.id==deathBinding.id
           and cached.rate==DEATH_PENALTY_XP
           and (not snap or (snap.active==deathBinding.slot and snap.slots[snap.active] and snap.slots[snap.active].id==cached.id)) then
            shown=math.max(0,base-cached.penalty)
        end
        local tier=tierFor(shown)
        local threshold=XP_THRESHOLDS[tier+1]
        return {pending=true,tier=tier,title=titleFor(tier)..' *',xp_display=tostring(shown)..' / '..(threshold and tostring(threshold) or 'MAX')..' *'}
    end
    local t=tierFor(xp)
    local nextThreshold=XP_THRESHOLDS[t+1]
    local nextState={ base_xp=base, death_penalty=penalty, xp=xp, tier=t, title=titleFor(t), target=GAME_RANK[t], actual=getGameRank(),
        next_xp=nextThreshold, remaining_xp=nextThreshold and math.max(0,nextThreshold-xp) or 0,
        xp_display=tostring(xp)..' / '..(nextThreshold and tostring(nextThreshold) or 'MAX') }
    local signature=string.format('%d|%d|%s|%d|%d|%s|%s|%s|%d',xp,t,tostring(nextState.actual),base,penalty,tostring(deathEnabled),deathBinding and deathBinding.id or '',displayLanguage,DEATH_PENALTY_XP)
    STATE=nextState
    if deathEnabled and deathBinding then
        local _,pawn=playerPawn()
        lastConfirmedDisplay={pawn=objname(pawn),id=deathBinding.id,rate=DEATH_PENALTY_XP,penalty=penalty}
    else
        lastConfirmedDisplay=nil
    end
    if lastLogged ~= signature then
        lastLogged=signature
        log(string.format('XP=%d title=%s game=%s target=%s',xp,nextState.title,tostring(nextState.actual),tostring(nextState.target)))
        deathLog(string.format('baseXP=%d penalty=%d finalXP=%d enabled=%s',base,penalty,xp,tostring(deathEnabled)))
        saveExternalState(nextState)
    end
    return nextState
end
local function updateEngineRank(state)
    if not state or state.pending or state.actual == nil or state.actual == state.target then return end
    local pc,pawn=playerPawn()
    if not pc or not pawn then return end
    local now=os.time()
    if (now-LAST_COMMAND_TIME)<20 then return end
    local command=COMMANDS[state.target+1]
    if not command then return end
    local ok,lib=pcall(StaticFindObject,'/Script/Engine.Default__KismetSystemLibrary')
    if not ok or not valid(lib) then log('KismetSystemLibrary missing'); return end
    LAST_COMMAND_TIME=now
    log('COMMAND XSwitchPlayerRank '..command)
    local sent,err=pcall(function()
        lib:ExecuteConsoleCommand(pc,'XSwitchPlayerRank '..command,nil)
    end)
    if not sent then log('command error '..tostring(err)); return end
    local after=getGameRank()
    log('VERIFY actual='..tostring(after)..' target='..tostring(state.target))
    if after == state.target then recalc() end
end

-- Compact utilities retained from the safe tested builds.
local function short(s, maxLen)
    s=tostring(s or ''):gsub('%c',' ')
    maxLen=maxLen or 150
    if #s>maxLen then return s:sub(1,maxLen)..'...' end
    return s
end
local function describe(o)
    if not valid(o) then return '<invalid>' end
    local ok,fullname=pcall(function() return o:GetFullName() end)
    return ok and short(fullname,180) or '<fullname-unavailable>'
end
local function safeRead(o, getter)
    if not valid(o) then return nil, 'invalid' end
    local ok,v=pcall(getter,o)
    if not ok then return nil,short(v,75) end
    return valid(v) and v or nil,valid(v) and 'ok' or 'nil-or-invalid'
end

-- 0.1.5: Use the already-working game-authored W_StatsBarSlot_C for both
-- cards. Mount them inside ONE HorizontalBox, attached to the same VerticalBox
-- that previously hosted the two stacked cards. No vanilla widget is removed.
-- The HorizontalBox is constructed with the original WidgetTree as Outer;
-- constructing a UMG panel with another panel as Outer caused crashes in 0.1.0.
local rows = { page = '' }
local function sameWidget(a,b)
    if not valid(a) or not valid(b) then return false end
    local ok,match=pcall(function() local x,y=a:GetAddress(),b:GetAddress(); return x~=nil and x~=0 and x==y end)
    return ok and match
end
local function attached(child,parent)
    return valid(child) and sameWidget(safeRead(child,function(w) return w:GetParent() end),parent)
end
local function mountedRows()
    return rows.rank and rows.xp and attached(rows.container,rows.panel)
        and attached(rows.rank.widget,rows.container) and attached(rows.xp.widget,rows.container)
        and valid(rows.rank.value) and valid(rows.xp.value)
end
local function visibleChain(w)
    for i=1,24 do
        if not valid(w) then break end
        local ok,v=pcall(function() return w:GetVisibility() end)
        if ok and (tonumber(v)==1 or tonumber(v)==2) then return false end
        w=safeRead(w,function(o) return o:GetParent() end)
    end
    return true
end
local function ftext(s)
    local ok,lib=pcall(StaticFindObject,'/Script/Engine.Default__KismetTextLibrary')
    if not ok or not valid(lib) then return nil end
    local success,t=pcall(function() return lib:Conv_StringToText(s) end)
    return success and t or nil
end
local function setWidgetText(w,s)
    if not valid(w) then return false end
    local txt=ftext(s)
    if not txt then return false end
    return pcall(function() w:SetText(txt) end)
end
-- 1.0.11: find the real RIGHT statistics COLUMN, not the first statistical row.
-- Find the nearest common VerticalBox ancestor of multiple native right-column
-- stat slots (coupons + artifact/region/blueprint counters). We do not rely on
-- FindAllOf() iteration order, nor on the immediate parent type of the slot.
-- Fail closed rather than insert cards into the left/middle column.
local function statAncestors(slot)
    local chain={}
    local w=slot
    for depth=1,20 do
        if not valid(w) then break end
        local name=objname(w)
        if name:find('.StatisticPage.',1,true) == nil then break end
        chain[#chain+1]={widget=w,name=name,cls=childClass(w)}
        w=safeRead(w,function(o) return o:GetParent() end)
    end
    return chain
end
local function nativePageRow(slots, allowHidden)
    local anchors={}
    local root=nil
    for _,s in ipairs(slots or {}) do
        if valid(s) and objname(s):find('.StatisticPage.',1,true) and (allowHidden or visibleChain(s)) then
            local label=textOf(s.Text) or fieldText(s,'Text')
            local key=metricKey(label) or metricKey(fieldText(s,'Text'))
            if key and (key=='moneyEarned' or key=='artifactsFound'
                    or key=='anomaliesDiscovered' or key=='regionsDiscovered'
                    or key=='blueprintsFound') then
                local candidate=objname(s):match('(/Engine/Transient.-%.StatisticPage)')
                if candidate then
                    if root and root~=candidate then return nil,nil end
                    root=candidate; anchors[key]=s
                end
            end
        end
    end
    local coupon=anchors.moneyEarned
    if not valid(coupon) then
        -- Not ready: caller performs bounded retries.
        return nil,nil
    end
    local firstChain=statAncestors(coupon)
    local otherKeys={'artifactsFound','regionsDiscovered','blueprintsFound','anomaliesDiscovered'}
    local chains={}
    for _,key in ipairs(otherKeys) do
        if valid(anchors[key]) then chains[#chains+1]=statAncestors(anchors[key]) end
    end
    -- Find the deepest common native right-column VerticalBox, spanning
    -- the upper artifact counter and lower coupon counter.
    for _,entry in ipairs(firstChain) do
        if entry.cls:find('VerticalBox',1,true) or entry.cls:find('ScrollBox',1,true) then
            local matched=0
            local upperArtifactMatch=false
            for index,chain in ipairs(chains) do
                for _,other in ipairs(chain) do
                    if entry.name==other.name then
                        matched=matched+1
                        if index==1 and valid(anchors.artifactsFound) then upperArtifactMatch=true end
                        break
                    end
                end
            end
            if upperArtifactMatch then
                local msg='UI111 RIGHT COLUMN selected matched='..matched..' target='..short(entry.name,180)
                if msg~=lastRightColumnLog then lastRightColumnLog=msg; log(msg) end
                return coupon,entry.widget
            end
        end
    end
    return nil,nil
end
local function copyStyling(target, source)
    if not valid(target) or not valid(source) then return end
    -- Copy the existing PDA font and colors onto the two *new* text widgets.
    pcall(function() target:SetFont(source:GetFont()) end)
    pcall(function() target:SetColorAndOpacity(source:GetColorAndOpacity()) end)
    pcall(function() target:SetShadowColorAndOpacity(source:GetShadowColorAndOpacity()) end)
    pcall(function() target:SetShadowOffset(source:GetShadowOffset()) end)
    pcall(function() target:SetJustification(source:GetJustification()) end)
end
local function copyPanelAppearance(dst,src,depth)
    if not valid(dst) or not valid(src) or depth>8 then return end
    -- A game-authored row can carry an uninitialized white background when
    -- instantiated outside its usual blueprint setup. Reuse the styles from
    -- a nearby existing row instead of inventing arbitrary colors/assets.
    pcall(function() dst:SetBrush(src:GetBrush()) end)
    pcall(function() dst:SetBrushColor(src:GetBrushColor()) end)
    pcall(function() dst:SetBackgroundColor(src:GetBackgroundColor()) end)
    pcall(function() dst:SetColorAndOpacity(src:GetColorAndOpacity()) end)
    local okA,a=pcall(function() return dst:GetChildrenCount() end)
    local okB,b=pcall(function() return src:GetChildrenCount() end)
    if okA and okB and type(a)=='number' and type(b)=='number' then
        for i=0,math.min(a,b,16)-1 do
            local o=select(1,safeRead(dst,function(x) return x:GetChildAt(i) end))
            local s=select(1,safeRead(src,function(x) return x:GetChildAt(i) end))
            copyPanelAppearance(o,s,depth+1)
        end
    elseif depth==0 then
        -- UserWidgets may expose their visual root only via WidgetTree.
        local oa=safeRead(dst,function(x) return x.WidgetTree.RootWidget end)
        local ob=safeRead(src,function(x) return x.WidgetTree.RootWidget end)
        if valid(oa) and valid(ob) then copyPanelAppearance(oa,ob,depth+1) end
    end
end
-- 0.1.7: Copy real visual elements from a live, dark vanilla PDA widget.
-- The previous color factory was unavailable in this UE4SS environment.
-- Using the actual source widget avoids constructing FLinearColor.
local function widgetChildren(widget)
    if not valid(widget) then return {} end
    local out,seen={},{}
    local function add(w)
        if not valid(w) then return end
        local id=objname(w)
        if id~='' and seen[id] then return end
        if id~='' then seen[id]=true end
        out[#out+1]=w
    end
    local tree=safeRead(widget,function(x) return x.WidgetTree end)
    if valid(tree) then
        local root=safeRead(tree,function(x) return x.RootWidget end)
        local function traverse(w,d)
            if d>12 or not valid(w) then return end
            add(w)
            local ok,n=pcall(function() return w:GetChildrenCount() end)
            if ok and type(n)=='number' and n>=0 and n<=64 then
                for i=0,n-1 do
                    traverse(safeRead(w,function(x) return x:GetChildAt(i) end),d+1)
                end
            end
        end
        traverse(root,0)
        local ok,all=pcall(function() return tree:GetAllWidgets() end)
        if ok and all then
            local yes,n=pcall(function() return #all end)
            if yes and type(n)=='number' and n>=0 and n<=256 then
                for i=1,n do add(all[i]) end
            end
        end
    end
    return out
end
-- 0.1.8: UE4SS can marshal Lua tables to Unreal UScriptStruct parameters.
-- Avoid previous FLinearColor factory failure and rejected brush struct copies.
-- Only paint freshly-created card backgrounds, never existing PDA widgets.
local function copyVisuals(dst,src)
    if not valid(dst) then return 0,0 end
    local widgets=widgetChildren(dst)
    local matched,painted=0,0
    for _,w in ipairs(widgets) do
        local cls=childClass(w)
        if (cls:find('Border',1,true) or cls:find('Image',1,true))
            and not (cls:find('Image',1,true) and objname(w):match('%.Icon$')) then
            matched=matched+1
            local success=0
            local black={R=0.025,G=0.025,B=0.025,A=1.0}
            -- UBorder uses SetBrushColor and UImage uses SetColorAndOpacity.
            local methods= cls:find('Border',1,true)
                and {'SetBrushColor','SetBackgroundColor'}
                or {'SetColorAndOpacity','SetBrushTintColor'}
            for _,method in ipairs(methods) do
                local ok,err=pcall(function() w[method](w,black) end)
                if ok then
                    success=success+1
                else
                end
            end
            if success>0 then painted=painted+1 end
        end
    end
    return matched,painted
end

local function makeNativeCard(sample,caption,value)
    local pc=playerController()
    if not valid(pc) then return nil,'no player controller' end
    local ok,lib=pcall(StaticFindObject,'/Script/UMG.Default__WidgetBlueprintLibrary')
    if not ok or not valid(lib) then return nil,'UMG widget factory unavailable' end
    local co,typ=pcall(function() return sample:GetClass() end)
    if not co or not valid(typ) then return nil,'game row class unavailable' end
    local created,w=pcall(function() return lib:Create(pc,typ,pc) end)
    if not created or not valid(w) then return nil,'native row Create failed: '..tostring(w) end
    local l=safeRead(w,function(x) return x.Text end)
    local r=safeRead(w,function(x) return x.AdditionalText end)
    if not valid(l) or not valid(r) then return nil,'native text fields unavailable' end
    -- Existing game row is our safe source of style and font settings.
    copyPanelAppearance(w,sample,0)
    copyStyling(l,safeRead(sample,function(x) return x.Text end))
    copyStyling(r,safeRead(sample,function(x) return x.AdditionalText end))
    local count,painted=copyVisuals(w,sample)
    if painted==0 then
        log('UI18 WARNING: inline color methods failed; card may remain white')
    end
    if not (setWidgetText(l,caption) and setWidgetText(r,value)) then
        return nil,'unable to populate native card'
    end
    return {widget=w,label=l,value=r},nil
end
local function makeHorizontalContainer(sample)
    local tree=safeRead(sample,function(x) return x:GetOuter() end)
    if not valid(tree) or not childClass(tree):find('WidgetTree',1,true) then
        return nil,'source WidgetTree unavailable'
    end
    local ok,typ=pcall(StaticFindObject,'/Script/UMG.HorizontalBox')
    if not ok or not valid(typ) then
        ok,typ=pcall(StaticFindObject,'/Script/UMG.Default__HorizontalBox')
    end
    if not ok or not valid(typ) then return nil,'HorizontalBox class unavailable' end
    local made,hb=pcall(StaticConstructObject,typ,tree)
    if not made or not valid(hb) then
        return nil,'HorizontalBox construction failed: '..tostring(hb)
    end
    return hb,nil
end
local function setHalfWidth(boxSlot)
    -- UE5 UHorizontalBoxSlot uses FSlateChildSize; prefer Fill (1) and 1.0.
    -- All attempts are isolated, so unsupported reflected setters are skipped.
    pcall(function()
        local sz=boxSlot.Size
        sz.Value=1.0
        sz.SizeRule=1
        boxSlot:SetSize(sz)
    end)
    pcall(function() boxSlot:SetHorizontalAlignment(3) end) -- HAlign_Fill
    pcall(function() boxSlot:SetVerticalAlignment(3) end)   -- VAlign_Fill
end
local function safeRemove(panel,child)
    if valid(panel) and valid(child) then
        pcall(function() panel:RemoveChild(child) end)
    end
end

-- 2.2: Same nine original PNGs as ASI 1.0.1. All calls occur inside the
-- existing ExecuteInGameThread callback. Only our two new cards are touched.
-- No global root pins, new hook, native DLL or additional timer.
local updateCardIcons = (function()
    local roots
    local white={R=1.0,G=1.0,B=1.0,A=1.0}
    local function paths()
        if roots then return roots end
        roots={}
        local seen={}
        local function add(p)
            if type(p)~='string' or p=='' then return end
            p=p:gsub('/','\\'):gsub('\\+$','')..'\\ESRIcons'
            if not seen[p] then roots[#roots+1]=p;seen[p]=true end
        end
        -- The source path is preferred, including custom UE4SS mod directories.
        if debug and debug.getinfo then
            local info=debug.getinfo(1,'S')
            local src=info and info.source or ''
            if src:sub(1,1)=='@' then
                add(src:sub(2):gsub('/','\\'):match('^(.*)\\[Ss]cripts\\[^\\]+$'))
            end
        end
        -- UE4SS's directory API gives the absolute executable directory.
        if type(IterateGameDirectories)=='function' then
            pcall(function()
                local dirs=IterateGameDirectories()
                local game=dirs.Game or dirs.Stalker2
                local win64=game and game.Binaries and game.Binaries.Win64
                local base=win64 and win64.__absolute_path
                if type(base)=='string' then
                    add(base..'\\ue4ss\\Mods\\ExpSystemRanks')
                    add(base..'\\Mods\\ExpSystemRanks')
                end
            end)
        end
        add('.\\ue4ss\\Mods\\ExpSystemRanks')
        add('.\\Mods\\ExpSystemRanks')
        add('.\\Stalker2\\Binaries\\Win64\\ue4ss\\Mods\\ExpSystemRanks')
        return roots
    end
    local function iconOf(card)
        if not valid(card.widget) then return nil end
        -- W_StatsBasicSlot_C has a uniquely named Image "Icon". Never
        -- fall back to Background or an arbitrary Image on a vanilla card.
        local direct=safeRead(card.widget,function(w) return w.Icon end)
        if valid(direct) and childClass(direct):find('Image',1,true)
            and objname(direct):match('%.Icon$') then return direct end
        local found=nil
        for _,w in ipairs(widgetChildren(card.widget)) do
            if childClass(w):find('Image',1,true) and objname(w):match('%.Icon$') then
                if found and not sameWidget(found,w) then return nil end
                found=w
            end
        end
        return found
    end
    local function texture(index)
        local pc=playerController()
        if not valid(pc) then return nil,'player controller unavailable' end
        local ok,lib=pcall(StaticFindObject,'/Script/Engine.Default__KismetRenderingLibrary')
        if not ok or not valid(lib) then return nil,'KismetRenderingLibrary unavailable' end
        local filename=tostring(index)..'.png'
        local candidates,other={},{}
        for _,base in ipairs(paths()) do
            local path=base..'\\'..filename
            local f=io.open(path,'rb')
            if f then f:close();candidates[#candidates+1]=path
            else other[#other+1]=path end
        end
        -- io.open may not support all Unicode installation paths; Unreal's
        -- file API can still resolve them. Try the remaining paths if needed.
        for _,path in ipairs(other) do candidates[#candidates+1]=path end
        for _,path in ipairs(candidates) do
            local yes,tex=pcall(function() return lib:ImportFileAsTexture2D(pc,path) end)
            if yes and valid(tex) and childClass(tex):find('Texture2D',1,true) then
                return tex
            end
        end
        return nil,'PNG import failed: '..filename
    end
    local function apply(card,index)
        if not card or not valid(card.widget) or type(index)~='number'
            or index%1~=0 or index<1 or index>9 then return end
        if card.iconTarget~=index then
            card.iconTarget=index;card.iconAttempts=0
        end
        if card.iconApplied==index and valid(card.icon) then return end
        if (card.iconAttempts or 0)>=3 then return end
        card.iconAttempts=(card.iconAttempts or 0)+1
        local icon=iconOf(card)
        if not valid(icon) then
            if card.iconAttempts==1 then log('UI_ICON_PENDING missing Icon field index='..index) end
            return
        end
        -- Hide a stale/empty glyph on a failed import; never hide its card.
        pcall(function() icon:SetRenderOpacity(0.0) end)
        card.iconApplied=nil -- a failed swap must not leave the old glyph marked current
        local tex,err=texture(index)
        if not valid(tex) then
            if card.iconAttempts==1 or card.iconAttempts==3 then log('UI_ICON_PENDING '..tostring(err)) end
            return
        end
        local success,why=pcall(function() icon:SetBrushFromTexture(tex,false) end)
        if not success then
            if card.iconAttempts==1 or card.iconAttempts==3 then log('UI_ICON_PENDING setter: '..tostring(why)) end
            return
        end
        -- false = retain native icon dimensions, identical to ASI.
        pcall(function() icon:SetBrushTintColor({SpecifiedColor=white,ColorUseRule=0}) end)
        pcall(function() icon:SetColorAndOpacity(white) end)
        pcall(function() icon:SetRenderOpacity(1.0) end)
        card.icon=icon;card.iconApplied=index;card.iconAttempts=0
        -- Brush owns the texture reference; don't pin all imported textures.
        log('UI_ICON_CUSTOM_SET='..index)
    end
    return function(current,state)
        -- Icon failures must not abort original XP/rank text or panel sizing.
        local ok,err=pcall(function() apply(current.rank,state.tier) end)
        if not ok then log('UI_ICON_RANK_ERROR '..tostring(err)) end
        ok,err=pcall(function() apply(current.xp,9) end)
        if not ok then log('UI_ICON_XP_ERROR '..tostring(err)) end
    end
end)()

local function updateStatsUI(slots,state,source,panel)
    if not state then return end
    if not valid(source) or not valid(panel) then source,panel=nativePageRow(slots) end
    local labels=UI_TEXT[displayLanguage] or UI_TEXT.en
    if not valid(source) or not valid(panel) then return end
    local page=objname(panel)
    if mountedRows() and sameWidget(rows.panel,panel) then
        if rows.language~=displayLanguage then
            local a=setWidgetText(rows.rank.label,labels[1])
            local b=setWidgetText(rows.xp.label,labels[2])
            if a and b then rows.language=displayLanguage end
        end
        if rows.title~=state.title and setWidgetText(rows.rank.value,state.title) then rows.title=state.title end
        if rows.value~=state.xp_display and setWidgetText(rows.xp.value,state.xp_display) then rows.value=state.xp_display end
        updateCardIcons(rows,state)
        return true
    end
    if rows.container and attached(rows.container,rows.panel) then safeRemove(rows.panel,rows.container) end
    rows={page=''}
    log('UI18 building horizontal rank/XP cards on '..describe(panel))
    local rank,err=makeNativeCard(source,labels[1],state.title)
    if not rank then log('UI18 card creation aborted: '..tostring(err)); return end
    local xp,xerr=makeNativeCard(source,labels[2],state.xp_display)
    if not xp then log('UI18 card creation aborted: '..tostring(xerr)); return end
    local hb,herr=makeHorizontalContainer(source)
    if not hb then log('UI18 horizontal container unavailable: '..tostring(herr)); return end
    local ok1,slot1=pcall(function() return hb:AddChildToHorizontalBox(rank.widget) end)
    local ok2,slot2=pcall(function() return hb:AddChildToHorizontalBox(xp.widget) end)
    if not (ok1 and valid(slot1) and ok2 and valid(slot2)) then
        log('UI18 card attachment to horizontal container failed')
        return
    end
    setHalfWidth(slot1)
    setHalfWidth(slot2)
    -- 1.0.3: Preserve grid width/gap, shift rank alone 2 units to the left,
    -- and move both cards down 10 units to meet the bottom of vanilla panels.
    -- Equal/opposite margins retain the total desired size and parent layout.
    local nativeGap = 10
    local rankNudgeLeft = 2
    local rowNudgeDown = 10
    local gapOK,gapError=pcall(function()
        slot1:SetPadding({Left=-rankNudgeLeft, Top=0, Right=nativeGap+rankNudgeLeft, Bottom=0})
    end)
    local mounted,mountSlot=pcall(function() return panel:AddChild(hb) end)
    if not mounted or not valid(mountSlot) then
        safeRemove(panel,hb)
        log('UI18 panel attachment failed: '..tostring(mountSlot))
        return
    end
    pcall(function() mountSlot:SetHorizontalAlignment(3) end)
    local insetOK,insetError=pcall(function()
        mountSlot:SetPadding({Left=-nativeGap, Top=rowNudgeDown, Right=0, Bottom=-rowNudgeDown})
    end)
    if not gapOK or not insetOK then
        log('GRID103 WARNING: gap='..tostring(gapOK)..' leftOffset='..tostring(insetOK)
            ..' reason='..tostring(not gapOK and gapError or insetError))
    else
        log('GRID103 configured: gap=10 leftOffset=-10 rankLeft=-2 rowDown=10')
    end
    rows={page=page,rank=rank,xp=xp,panel=panel,container=hb,language=displayLanguage,title=state.title,value=state.xp_display}
    updateCardIcons(rows,state)
    log('UI18 inserted SIDE BY SIDE cards: '..state.title..' | '..state.xp_display)
    return true
end

-- Live originals: only known native SizeBox_85 containers may be resized.
local function panelXY(w)
    local ok,v=pcall(function() return w:GetDesiredSize() end)
    if not ok or not v then return nil,nil end
    return tonumber(v.X),tonumber(v.Y)
end
local function liveNative(w)
    local p=objname(w)
    return p:find('.StatisticPage.WidgetTree',1,true)~=nil
       and p:find('ExpSystemRanks',1,true)==nil
end

-- The old layout cache used page names and marked success before SetHeightOverride.
-- Track actual widget identities, defer until the next layout pass, verify writes,
-- and keep the original +90-unit sizing without accumulating height on retries.
local adjustOriginalPanels, resetOriginalPanels, layoutStatus = (function()
    local history={}
    local session=nil
    local lastPair=nil
    local status='idle'
    local labels={'StatsWeapon','StatsMutants'}
    local function reset()
        session=nil
    end
    local function height(w)
        local ok,h=pcall(function() return w:GetHeightOverride() end)
        h=ok and tonumber(h) or nil
        if h and h==h then return h end
        ok,h=pcall(function() return w.HeightOverride end)
        h=ok and tonumber(h) or nil
        return h and h==h and h or nil
    end
    local function near(a,b) return a and math.abs(a-b)<0.6 end
    local function report(s)
        status=s
    end
    local function matches(w,root,label)
        if not valid(w) or not liveNative(w) then return false end
        local n=objname(w)
        return n:find(root..'.',1,true)~=nil and n:find('.'..label..'.',1,true)~=nil
            and n:match('%.SizeBox_85$')~=nil
    end
    local function key(w)
        local ok,a=pcall(function() return w:GetAddress() end)
        if ok and a and a~=0 then return tostring(a)..'|'..objname(w) end
    end
    local function findPair(root)
        local ok,all=pcall(FindAllOf,'SizeBox')
        if not ok or not all then return nil,'SizeBox enumeration failed' end
        local found={StatsWeapon={},StatsMutants={}}
        for _,w in ipairs(all) do
            if valid(w) then
                local n=objname(w)
                if n:find(root..'.',1,true) and n:match('%.SizeBox_85$')
                    and n:find('.StatisticPage.WidgetTree',1,true) and not n:find('ExpSystemRanks',1,true) then
                    for _,label in ipairs(labels) do
                        if n:find('.'..label..'.',1,true) then
                            found[label][#found[label]+1]=w
                        end
                    end
                end
            end
        end
        if #found.StatsWeapon~=1 or #found.StatsMutants~=1 then
            return nil,string.format('targets weapon=%d mutants=%d',#found.StatsWeapon,#found.StatsMutants)
        end
        return {StatsWeapon=found.StatsWeapon[1],StatsMutants=found.StatsMutants[1]}
    end
    local function baseline(w,label)
        local k=key(w)
        if not k then return nil,'missing widget address' end
        local old=history[k]
        if old and sameWidget(old.widget,w) then return old end
        local x,y=panelXY(w)
        -- Exact unique paths are the primary guard; allow modest layout/DPI
        -- variation rather than the old narrow dimension window.
        if not x or not y or x~=x or y~=y or x<450 or x>850 or y<250 or y>650 then
            return nil,string.format('%s desired size not ready (%s x %s)',label,tostring(x),tostring(y))
        end
        local rec={widget=w,base=math.floor(y+0.5),target=math.floor(y+0.5)+90}
        history[k]=rec
        return rec
    end
    local function apply(rec)
        local w=rec.widget
        if not valid(w) then return false end
        local h=height(w)
        local _,y=panelXY(w)
        -- Verify after a separate Slate pass, not immediately after a setter.
        -- A reflected override can exist even while the actual layout is stale.
        if near(y,rec.target) and (near(h,rec.target) or (not h and rec.written)) then
            return true
        end
        local ok=pcall(function() w:SetHeightOverride(rec.target) end)
        if not ok then return false end
        rec.written=true
        pcall(function() w:InvalidateLayoutAndVolatility() end)
        return false
    end
    local function adjust(source,panel)
        if not valid(source) or not liveNative(source) or not valid(panel)
            or not mountedRows() or not sameWidget(panel,rows.panel) then return end
        local root=objname(source):match('(/Engine/Transient.-%.StatisticPage)')
        if not root then return end
        if not session or not sameWidget(session.source,source)
            or not sameWidget(session.panel,panel) or not sameWidget(session.row,rows.container) then
            session={source=source,panel=panel,row=rows.container,root=root,calls=0,attempt=0}
            if lastPair and sameWidget(lastPair.source,source) and sameWidget(lastPair.panel,panel)
                and matches(lastPair.pair.StatsWeapon,root,'StatsWeapon')
                and matches(lastPair.pair.StatsMutants,root,'StatsMutants') then
                session.pair=lastPair.pair
            end
            report('preparing layout')
        end
        local s=session
        if s.done then return end
        s.calls=s.calls+1
        if s.attempt>=12 then return end
        s.attempt=s.attempt+1
        if not s.pair then
            local pair,why=findPair(root)
            if not pair then report(why);return end
            s.pair=pair
            lastPair={source=source,panel=panel,pair=pair}
        end
        for _,label in ipairs(labels) do
            if not matches(s.pair[label],root,label) then
                s.pair=nil;s.records=nil;lastPair=nil;report('native widgets replaced');return
            end
        end
        if not s.records then
            -- Prune dead widgets, retain live original heights across reopen/load.
            for k,rec in pairs(history) do if not valid(rec.widget) then history[k]=nil end end
            local records={}
            for _,label in ipairs(labels) do
                local rec,why=baseline(s.pair[label],label)
                if not rec then report(why);return end
                records[label]=rec
            end
            s.records=records
        end
        local w,m=s.records.StatsWeapon,s.records.StatsMutants
        local a,b=apply(w),apply(m)
        report(string.format('attempt=%d weapon=%d->%d %s mutants=%d->%d %s',s.attempt,w.base,w.target,tostring(a),m.base,m.target,tostring(b)))
        if a and b then
            s.done=true
        end
    end
    return adjust,reset,function() return status end
end)()

local cachedUI
local function pdaOpen()
    if not valid(cachedUI) then local ok,ui=pcall(FindFirstOf,'UIManagerEx');if not ok or not valid(ui) then return false end;cachedUI=ui end
    local ui=cachedUI
    local okViews, views=pcall(function() return ui.OpenViews end)
    if not okViews or not views then return false end
    local okSize,n=pcall(function() return #views end)
    if not okSize or n<0 or n>64 then return false end
    for i=1,n do
        local okV,v=pcall(function() return views[i] end)
        if okV and valid(v) then
            local cn=childClass(v)
            if cn:find('PDABookView',1,true) or cn:find('PDAView',1,true) then return true,v end
        end
    end
    return false
end

-- Optional in-state Lua API. UE4SS Lua state separation is not guaranteed;
-- external mods should prefer Saved/ExpSystemRanks_State.txt for interop.
_G.ExpSystemRanks = {
    GetState=function()
        if not STATE then return nil end
        return {experience=STATE.xp, nextRankExperience=STATE.next_xp, remainingExperience=STATE.remaining_xp, experienceDisplay=STATE.xp_display, tier=STATE.tier, title=NAMES.ru[STATE.tier], localizedTitle=STATE.title, language=displayLanguage, gameRank=STATE.actual}
    end,
    GetExperience=function() return STATE and STATE.xp or nil end,
    GetExperienceDisplay=function() return STATE and STATE.xp_display or nil end,
    GetNextRankExperience=function() return STATE and STATE.next_xp or nil end,
    GetTitle=function() return STATE and NAMES.ru[STATE.tier] or nil end,
    GetLocalizedTitle=function() return STATE and STATE.title or nil end,
    GetLanguage=function() return displayLanguage end,
}

-- MCM -> UE4SS console-command bridge. All XP coefficients are retroactive:
-- xpFromStats(STATS) recomputes the full historical total with current rewards.
-- This bridge changes only coefficients; the existing PDA update loop recalculates XP,
-- updates rank and refreshes the two original tiles when Statistics is opened.
-- Supported: ESRSetXP <key> <value>, ESRSetRankThreshold <tier> <xp>, ESRSetDeathPenalty <value>.
-- Intentionally do not use unsafe reflection into MCM UI objects.
local ESR_MCM_XP_KEYS = {}
for key in pairs(XP_REWARDS) do ESR_MCM_XP_KEYS[key]=true end
local function esrMcmApplyXP(key, raw, fullCommand, outputDevice)
    if not ESR_MCM_XP_KEYS[key] then
        log('[MCM] rejected unknown XP source: '..tostring(key))
        return true
    end
    local amount=tonumber(raw)
    -- All XP rates are nonnegative integral amounts. Prevent runaway input.
    if not amount or amount~=math.floor(amount) or amount<0 or amount>100000 then
        log('[MCM] rejected '..tostring(fullCommand)..' (integer 0..100000 required)')
        if outputDevice then
            pcall(function() outputDevice:Log('[ExpSystemRanks] Invalid XP (allowed 0..100000)') end)
        end
        return true
    end
    local before=XP_REWARDS[key]
    if before==amount then return true end
    XP_REWARDS[key]=amount
    return true
end
local function esrRegisterConsole(name, handler)
    local ok,err=pcall(function() RegisterConsoleCommandHandler(name,handler) end)
    if ok then
        log('[MCM] command registered: '..name)
    else
        log('[MCM] command FAILED: '..name..' - '..tostring(err))
    end
end
local function deathSetRate(rate,persist)
    rate=validDeathRate(rate)
    if rate==nil then deathLog('Invalid XP per death (integer 0..2147483647 required)'); return end
    local requested=rate>0
    if requested==deathEnabled then
        local before=DEATH_PENALTY_XP
        DEATH_PENALTY_XP=rate
        if before~=rate then
            deathLog('XP per recorded death '..before..' -> '..rate)
            if persist and not deathWritePreference(rate) then deathLog('Preference write failed') end
        end
        return
    end
    if requested then
        local ok,e=deathNativeInit()
        if not ok then deathLog('Optional Native Death Reader unavailable; base XP/ranks remain active: '..tostring(e)); return end
        local started,why=pcall(deathStart)
        if not started then deathLog('Native start failed: '..tostring(why)); return end
        deathGeneration=deathGeneration+1; deathEnabled=true
        deathBinding=nil; deathSnapshot=nil; deathError='waiting for native status'
        deathLog('Enabled; automatic selected-candidate binding on PDA (TEST)')
    else
        local stopped,why=pcall(deathStop)
        if not stopped then deathLog('Native stop failed: '..tostring(why)) end
        deathGeneration=deathGeneration+1; deathEnabled=false
        deathBinding=nil; deathSnapshot=nil; deathError='disabled'
        deathLog('Disabled; reopen PDA Statistics to restore base XP')
    end
    lastConfirmedDisplay=nil
    DEATH_PENALTY_XP=rate
    deathLog('XP per recorded death='..rate)
    deathObservedPawn=nil; deathCandidateLogged=nil
    deathCandidateKey=nil; deathCandidateAt=nil; deathCandidateStable=false
    if persist and not deathWritePreference(rate) then deathLog('Preference write failed') end
end
if type(RegisterConsoleCommandHandler)=='function' then
    esrRegisterConsole('ESRSetXP',function(fullCommand,parameters,outputDevice)
        local key=parameters and parameters[1] or nil
        local value=parameters and parameters[2] or nil
        return esrMcmApplyXP(key,value,fullCommand,outputDevice)
    end)
    -- Rank thresholds (1=Rookie fixed at 0, 2..8 configurable).
    -- The entire accumulated XP is re-evaluated against these thresholds
    -- when the Statistics screen refreshes. Existing rank/PDA code is unchanged.
    esrRegisterConsole('ESRSetRankThreshold',function(fullCommand,parameters,outputDevice)
        local tier=tonumber(parameters and parameters[1])
        local amount=tonumber(parameters and parameters[2])
        if not tier or tier~=math.floor(tier) or tier<2 or tier>8
            or not amount or amount~=math.floor(amount) or amount<1 or amount>100000000 then
            log('[MCM] rejected rank threshold: '..tostring(fullCommand)..' (tier 2..8, integer XP 1..100000000 required)')
            if outputDevice then
                pcall(function() outputDevice:Log('[ExpSystemRanks] Invalid rank tier or threshold') end)
            end
            return true
        end
        local previous=XP_THRESHOLDS[tier-1]
        local following=XP_THRESHOLDS[tier+1]
        if amount<=previous or (following and amount>=following) then
            log(string.format('[MCM] rejected rank %d threshold %d: must be >%d%s',tier,amount,previous,
                following and (' and <'..tostring(following)) or ''))
            if outputDevice then
                pcall(function() outputDevice:Log('[ExpSystemRanks] Rank thresholds must be strictly increasing') end)
            end
            return true
        end
        local before=XP_THRESHOLDS[tier]
        if before==amount then return true end
        XP_THRESHOLDS[tier]=amount
        return true
    end)
    esrRegisterConsole('ESRDeathPenalty',function(_,parameters)
        local value=parameters and parameters[1]
        if value~='0' and value~='1' then deathLog('Usage: ESRDeathPenalty 0 or 1'); return true end
        ExecuteInGameThread(function() deathSetRate(value=='1' and (DEATH_PENALTY_XP>0 and DEATH_PENALTY_XP or LEGACY_DEATH_RATE) or 0,true) end)
        return true
    end)
    esrRegisterConsole('ESRSetDeathPenalty',function(_,parameters)
        local rate=validDeathRate(parameters and parameters[1])
        if rate==nil then deathLog('Usage: ESRSetDeathPenalty <non-negative integer>'); return true end
        ExecuteInGameThread(function() deathSetRate(rate,true) end)
        return true
    end)
    esrRegisterConsole('ESRDeathConfirm',function(_,parameters)
        local slot=tonumber(parameters and parameters[1])
        ExecuteInGameThread(function()
            local snap=deathSnapshot
            local _,pawn=playerPawn(); local pawnName=objname(pawn)
            if pawnName=='' or getGameRank()==nil or not deathEnabled or not snap or os.time()-snap.at>12 or slot~=snap.active or not snap.slots[slot] or snap.slots[slot].deaths==nil then
                deathLog('Confirmation refused: enable penalty and verify loaded slot; fresh known count required'); return
            end
            deathObservedPawn=pawnName
            deathBinding={slot=slot,id=snap.slots[slot].id,pawn=pawnName}
            deathLog('Confirmed slot='..slot..' id='..deathBinding.id..'; reopen PDA Statistics')
        end)
        return true
    end)
    esrRegisterConsole('ESRDeathStatus',function()
        ExecuteInGameThread(function()
            local snap=deathSnapshot
            deathLog('enabled='..tostring(deathEnabled)..' rate='..tostring(DEATH_PENALTY_XP)..' selected='..tostring(snap and snap.active)..' binding='..tostring(deathBinding and deathBinding.id)..' penalty='..tostring(deathPenalty())..' error='..tostring(deathError))
        end)
        return true
    end)

else
    log('[MCM] console bridge unavailable: RegisterConsoleCommandHandler is missing')
end

if type(LoopAsync)=='function' and type(ExecuteInGameThread)=='function' and package and type(package.loadlib)=='function' then
    LoopAsync(1000,deathPoll)
    deathLog('Native reader ready; penalty OFF unless saved rate is positive')
    local savedRate=deathReadPreference()
    if savedRate>0 then ExecuteInGameThread(function() deathSetRate(savedRate,false) end) end
else deathLog('Reader unavailable; penalty cannot be applied') end

-- One-shot MCM migration, independent of XP state.
local mcmMigration = (function()
-- ESR MCM Cleaner 0.1: manual, guarded migration
local old, current = {}, {}
old["Death_Penalty"]=true
old["Rank_Experienced"]=true
old["Rank_Expert"]=true
old["Rank_Legend"]=true
old["Rank_Master"]=true
old["Rank_Professional"]=true
old["Rank_Trainee"]=true
old["Rank_Veteran"]=true
old["XP_Anomaly"]=true
old["XP_Artifact"]=true
old["XP_Blueprint"]=true
old["XP_EquipmentRepair"]=true
old["XP_GrenadeThrown"]=true
old["XP_Headshot"]=true
old["XP_KillMutant"]=true
old["XP_KillStalker"]=true
old["XP_KnifeKill"]=true
old["XP_MainQuest"]=true
old["XP_MoneyEarnedPer2500"]=true
old["XP_Region"]=true
old["XP_SideQuest"]=true
old["XP_StealthKill"]=true
old["XP_TimeInZonePerHour"]=true
old["XP_UnknownKill"]=true
current["Rat"]=true
current["Tushkano"]=true
current["Blind Dog"]=true
current["Flesh"]=true
current["Boar"]=true
current["Snork"]=true
current["Pseudodog"]=true
current["Bayun"]=true
current["Bloodsucker"]=true
current["Poltergeist"]=true
current["Burer"]=true
current["Controller"]=true
current["Chimera"]=true
current["Pseudogiant"]=true
current["Deer"]=true
current["Fallback Stalker"]=true
current["Soft Stalker"]=true
current["Standard Stalker"]=true
current["Reinforced Stalker"]=true
current["Heavy Stalker"]=true
current["Extreme Stalker"]=true
current["Named NPC"]=true
current["Unclassified NPC"]=true
current["Zombified Stalker"]=true
current["Headshot"]=true
current["Stealth Kill"]=true
current["Knife Kill"]=true
current["Grenade Throw"]=true
current["Main Quest"]=true
current["Side Quest"]=true
current["Artifact Found"]=true
current["Anomaly Discovery"]=true
current["Region Discovery"]=true
current["Location Discovery"]=true
current["Hub Discovery"]=true
current["Blueprint Discovery"]=true
current["Equipment Repair"]=true
current["Coupons Earned (per 2500)"]=true
current["Time in Zone (per Hour)"]=true
current["Death Penalty"]=true
current["Trainee"]=true
current["Experienced"]=true
current["Professional"]=true
current["Veteran"]=true
current["Expert"]=true
current["Master"]=true
current["Legend"]=true
local fields={
{"ModID_19_16F2EB904B3610C78A68FE94C1064C9B","StrProperty"},
{"SettingID_20_5CDB958A4AF1113D73FA76BF15153E78","StrProperty"},
{"SettingHoverText_49_D70C549A49F21031F72C20A2897412B5","StrProperty"},
{"AuthorName_46_43C738034EF7062D6409F693394C94DE","StrProperty"},
{"ModHeaderTexture_42_C01538A843C60BE6C47FADBFB6BB34F1","ObjectProperty"},
{"Category_22_574B9CD64DB2C582A76FF0B3931B7C75","StrProperty"},
{"CategoryHeaderTexture_43_30703B2641BF6F0194D7BFA044B78A7B","ObjectProperty"},
{"SettingType_23_629A87B04F265CA7EDD1F4AB00AAEE7B","ByteProperty"},
{"BoolValue_18_561E7B474E51CDC6C657A89251AA5995","BoolProperty"},
{"IntValue_17_0D2F1A424DF2F1BD9AA5E18762523F12","IntProperty"},
{"FloatValue_16_E0EA58D748E2B9B186FCED891767F185","DoubleProperty"},
{"FloatControllerStepValue_70_D5976EB44F6BED76812D9D8C25252961","DoubleProperty"},
{"StringValue_26_B78D47C643D5E3E436C23D80FA592A41","StrProperty"},
{"TransformValue_29_CFF54D14442AC9794F0459B4926FC79B","StructProperty"},
{"VectorValue_32_C00B547D4EC00C3F81D3418BB9D9AD60","StructProperty"},
{"RotatorValue_35_8E8EE5974F468D44BFDEDFBAF8F60C78","StructProperty"},
{"ComboBoxOptions_53_5EBDFEA044448AAD292EC981AA43310D","ArrayProperty"},
{"ComboBoxSelectedOption_57_D7B948B548CA91D7BF231A96A185553A","IntProperty"},
{"Keybind_62_CF901DBB4A4DAA21E77F54AD4ED29C34","StrProperty"},
{"ButtonText_67_21D8F572484BED8668FD0380085B5437","StrProperty"},
}
local modkey=fields[1][1]
local idkey=fields[2][1]
local savekey='AllSettings_12_4E52E2454EBD01BFA33E28B2D4A0A40C'
local busy=false
local function valid(o) return o~=nil and o:IsValid() end
local function text(v)
 if type(v)=='string' then return v end
 assert(v~=nil,'missing string'); local s=v:ToString(); assert(type(s)=='string','invalid string'); return s
end
local function enc(s) s=tostring(s); return #s..':'..s end
local function scalar(v)
 local t=type(v)
 if t=='string' or t=='boolean' then return t..enc(v) end
 if t=='number' then return t..enc(string.format('%.17g',v)) end
 return 'string'..enc(text(v))
end
local function components(v,names)
 local r={}; for _,n in ipairs(names) do local x=v[n]; assert(type(x)=='number','invalid component '..n); r[#r+1]=scalar(x) end; return table.concat(r)
end
local function fingerprint(row)
 local r={}
 for _,f in ipairs(fields) do
  local name,kind=f[1],f[2]; local v=row[name]; local s
  if kind=='ObjectProperty' then
   s=valid(v) and v:GetFullName() or '<null>'
  elseif kind=='ArrayProperty' then
   local n=#v; assert(n>=0 and n<=10000,'invalid nested array'); local parts={enc(n)}; for i=1,n do parts[#parts+1]=scalar(v[i]) end; s=table.concat(parts)
  elseif kind=='StructProperty' then
   if name:find('TransformValue_',1,true)==1 then
    s=components(v.Rotation,{'X','Y','Z','W'})..components(v.Translation,{'X','Y','Z'})..components(v.Scale3D,{'X','Y','Z'})
   elseif name:find('VectorValue_',1,true)==1 then s=components(v,{'X','Y','Z'})
   elseif name:find('RotatorValue_',1,true)==1 then s=components(v,{'Pitch','Yaw','Roll'})
   else error('unknown struct '..name) end
  else s=scalar(v) end
  r[#r+1]=enc(s)
 end
 return table.concat(r)
end
local function unique(name)
 local found={}; for _,o in ipairs(FindAllOf(name) or {}) do
  if valid(o) then local n=o:GetFullName(); if n:find('WorldMap_WP',1,true) and not n:find('Default__',1,true) and not n:find('REINST_',1,true) then found[#found+1]=o end end
 end
 assert(#found==1,'expected one live '..name..', got '..#found); return found[1]
end
local function scan(a,filter)
 local n=#a; assert(n>=0 and n<=10000,'invalid array size'); local rows,sigs,removed,seen={},{},{},{}
 for i=1,n do
  local row=a[i]; local m,k=text(row[modkey]),text(row[idkey]); local sig=fingerprint(row)
  if m=='ExpSystemRanks' then seen[k]=(seen[k] or 0)+1 end
  if filter and m=='ExpSystemRanks' and old[k] then removed[#removed+1]=k else rows[#rows+1]=row; sigs[#sigs+1]=sig end
 end
 return {rows=rows,sigs=sigs,removed=removed,seen=seen,n=n}
end
local function verify(a,expected)
 assert(#a==#expected,'array length mismatch '..#a..' / '..#expected)
 for i=1,#expected do assert(fingerprint(a[i])==expected[i],'row verification failed at '..i) end
end
local function clscheck(c)
 return valid(c) and c:GetFullName():find('BlueprintGeneratedClass /ModConfigurationMenu/SG_MCM_Settings.SG_MCM_Settings_C',1,true)==1
end
local function scratchclass()
 local path='/ModConfigurationMenu/SG_MCM_Settings.SG_MCM_Settings_C'
 local c=StaticFindObject(path)
 if not clscheck(c) and type(LoadAsset)=='function' then
  pcall(LoadAsset,path); c=StaticFindObject(path)
 end
 assert(clscheck(c),'scratch SaveGame class not available; no live changes'); return c
end
local function run(apply,put)
 local manager=unique('BP_MCM_Manager_C'); local subsystem=unique('MWS_MCM_C'); unique('BP_ExpSystemRanksMCM_C')
 assert(manager['UI Visible?']==false,'close MCM before running')
 local defaults=scan(manager.DefaultSettings,false)
 for id in pairs(current) do assert(defaults.seen[id]==1,'current default missing/duplicate: '..id) end
 for id in pairs(old) do assert(not defaults.seen[id],'legacy default still registered: '..id) end
 local defaultBefore=defaults.sigs
 local st=subsystem.MCMSetting
 local targets={{owner=manager,key='AllSettings',label='AllSettings'},{owner=manager,key='PendingSettings',label='PendingSettings'},{owner=st,key=savekey,label='MWS.MCMSetting.AllSettings'}}
 local total=0
 for _,t in ipairs(targets) do
  local a=t.owner[t.key]; t.before=scan(a,false); t.after=scan(a,true)
  assert(#t.after.removed<=24,'unexpected duplicate legacy records')
  for id,count in pairs(t.before.seen) do assert(count==1,'duplicate ESR ID: '..id) end
  if t.label=='AllSettings' then for id in pairs(current) do assert(t.before.seen[id]==1,'current setting missing: '..id) end end
  total=total+#t.after.removed
  put('PLAN',t.label,t.before.n,#t.after.rows,#t.after.removed)
  for _,id in ipairs(t.after.removed) do put('REMOVE',t.label,id) end
 end
 if total==0 then put('NO_LEGACY_ROWS'); return end
 if not apply then put('PREVIEW_ONLY'); return end
 local cls=scratchclass()
 local function make()
  local o=StaticConstructObject(cls,manager,0,0x40)
  assert(valid(o),'scratch allocation failed')
  assert(#o.AllSettings==0,'scratch not empty')
  return o
 end
 -- Build independent copies and test both table->array and array->array conversion
 -- on scratch SaveGame objects before any live property is assigned.
 for _,t in ipairs(targets) do if #t.after.removed>0 then
  t.backup=make(); t.clean=make(); t.probe=make()
  t.backup.AllSettings=t.before.rows; verify(t.backup.AllSettings,t.before.sigs)
  t.clean.AllSettings=t.after.rows; verify(t.clean.AllSettings,t.after.sigs)
  local src=t.owner[t.key]
  local ba,ca=t.backup.AllSettings:GetArrayDataAddress(),t.clean.AllSettings:GetArrayDataAddress()
  assert(ba~=ca and ba~=src:GetArrayDataAddress() and ca~=src:GetArrayDataAddress(),'array alias')
  t.probe.AllSettings=t.backup.AllSettings; verify(t.probe.AllSettings,t.before.sigs)
  t.probe.AllSettings=t.clean.AllSettings; verify(t.probe.AllSettings,t.after.sigs)
  verify(t.backup.AllSettings,t.before.sigs); verify(t.clean.AllSettings,t.after.sigs); verify(src,t.before.sigs)
  put('SCRATCH_OK',t.label)
 end end
 local attempted={}
 local ok,err=pcall(function()
  for _,t in ipairs(targets) do if #t.after.removed>0 then
   verify(t.owner[t.key],t.before.sigs)
   attempted[#attempted+1]=t
   t.owner[t.key]=t.clean.AllSettings
   verify(t.owner[t.key],t.after.sigs)
   put('CLEANED',t.label,#t.owner[t.key])
  end end
  verify(manager.DefaultSettings,defaultBefore)
  for _,t in ipairs(targets) do verify(t.owner[t.key],t.after.sigs) end
 end)
 if not ok then
  put('COMMIT_FAILED',err)
  local all=true
  for i=#attempted,1,-1 do local t=attempted[i]; local good,e=pcall(function() t.owner[t.key]=t.backup.AllSettings; verify(t.owner[t.key],t.before.sigs) end); put('ROLLBACK',t.label,good,e or ''); all=all and good end
  put('ROLLBACK_COMPLETE',all); error('cleanup failed; do not save; restart game')
 end
 put('SUCCESS_IN_MEMORY','Use normal game save only after verifying MCM. No save callback called.')
end

-- Bounded readiness retries, independent of opening the menu.
local done,failed=false,false
local attempts,nextTry=0,0
local hooks={}
local managerBase='/ModConfigurationMenu/BP_MCM_Manager.BP_MCM_Manager_C:'
local subsystemBase='/ModConfigurationMenu/MWS_MCM.MWS_MCM_C:'
local paths={managerBase..'RegisterMCMSettings',managerBase..'RegisterMCMDefaultSettings',managerBase..'UIDown',subsystemBase..'OnSaveDataLoaded'}
local function reset() done=false;failed=false;attempts=0;nextTry=0 end
local function signal() if not done and not failed then attempts=0;nextTry=0 end end
local function install()
 if type(RegisterHook)~='function' then return end
 for _,path in ipairs(paths) do if not hooks[path] then
  local ok,fn=pcall(StaticFindObject,path)
  if ok and valid(fn) then
   local good,a,b=pcall(RegisterHook,path,path==paths[4] and reset or signal)
   if good and type(a)=='number' and type(b)=='number' then hooks[path]={a,b} end
  end
 end end
end
local function quick(a)
 local seen,legacy={},0;local n=#a;assert(n>=0 and n<=10000,'invalid array size')
 for i=1,n do local r=a[i];if text(r[modkey])=='ExpSystemRanks' then local k=text(r[idkey]);seen[k]=(seen[k] or 0)+1;if old[k] then legacy=legacy+1 end end end
 return seen,legacy
end
local function ready()
 local m=unique('BP_MCM_Manager_C');local s=unique('MWS_MCM_C');unique('BP_ExpSystemRanksMCM_C')
 if m['UI Visible?']~=false then return nil,'UI open' end
 local d=quick(m.DefaultSettings);local a,al=quick(m.AllSettings);local _,pl=quick(m.PendingSettings)
 for id in pairs(current) do if d[id]~=1 or a[id]~=1 then return nil,'missing current/default '..id end end
 for id in pairs(old) do if d[id] then return nil,'legacy default '..id end end
 local _,sl=quick(s.MCMSetting[savekey]);return al+pl+sl
end
local function report(lines)
 pcall(function() local f=assert(io.open(assert(os.getenv('LOCALAPPDATA'))..'\\Stalker2\\Saved\\ESR_MCM_Migration.log','a'));f:write(table.concat(lines,'\n'),'\n');f:close() end)
end
local function tick()
 if done or failed or attempts>=90 or os.time()<nextTry then return end
 attempts=attempts+1;nextTry=os.time()+2;install()
 local ok,n,why=pcall(ready)
 if not ok or n==nil then
  if attempts==1 or attempts==90 then report({'ESR_MCM_MIGRATION 2.0 WAIT '..tostring(ok and why or n)}) end
  return
 end
 if n==0 then done=true;return end
 local lines={}
 local function put(...) local x={};for i=1,select('#',...) do x[i]=tostring(select(i,...)):gsub('[\r\n\t]',' ') end;lines[#lines+1]=table.concat(x,'\t') end
 put('ESR_MCM_MIGRATION','2.0',os.date('%Y-%m-%d %H:%M:%S'))
 local good,err=pcall(run,true,put);put('END',good,err or '')
 done=good;failed=not good;report(lines)
end
if type(NotifyOnNewObject)=='function' then
 for _,path in ipairs({managerBase:sub(1,-2),subsystemBase:sub(1,-2)}) do pcall(NotifyOnNewObject,path,reset) end
end
if type(RegisterConsoleCommandHandler)=='function' then
 pcall(RegisterConsoleCommandHandler,'ESRMCMClean',function() reset();return true end)
end
return {tick=tick,reset=reset}

end)()

-- Native integration. Only a single scheduled game-thread callback may be pending.
do
    local running, bindings, managers, initialized = false, nil, nil, false
    local step, retryAt, lastError, unavailable = 0, 0, nil, false
    local queuedAt, ticket, loopGeneration = 0, 0, 0
    local uiSource,uiPanel,uiView,uiRetry=nil,nil,nil,0
    local uiAttempts,uiWasOpen,uiLayoutBudget=0,false,0
    local reportSeq=0
    local displayState=nil
    local function resetUI()
        uiSource,uiPanel,uiView,uiRetry=nil,nil,nil,0
        uiAttempts,uiWasOpen,uiLayoutBudget=0,false,0
        cachedUI=nil
        resetOriginalPanels() -- retain original per-widget heights
    end
    local dummy={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}
    local function count(fn) return select('#',fn(table.unpack(dummy))) end
    local function pending(reason)
        LIVE_READY=false; STATE=nil
        if unavailable then return end
        unavailable=true; lastLogged='';displayState=nil;resetUI();cachedPC=nil
        local path=stateFile()
        if path then local f=io.open(path,'w'); if f then f:write('format_version=1\nstatus=pending\n');f:close() end end
        log('Live XP pending: '..tostring(reason))
    end
    local function getManager(name)
        local o=FindFirstOf(name); assert(valid(o),name..' missing')
        local n=objname(o);assert(n:find('/Engine/Transient',1,true) and not n:find('Default__',1,true),name..' not live')
        return o
    end
    local function bind()
        if bindings then return end
        local roots={'.\\Mods\\ExpSystemRanks','.\\ue4ss\\Mods\\ExpSystemRanks','.\\Stalker2\\Binaries\\Win64\\ue4ss\\Mods\\ExpSystemRanks'}
        if debug and debug.getinfo then local s=debug.getinfo(1,'S').source; if s:sub(1,1)=='@' then local p=s:sub(2):gsub('/','\\'):match('^(.*)\\[Ss]cripts\\[^\\]+$');if p then table.insert(roots,1,p) end end end
        local b={}
        for _,p in ipairs(roots) do local d=p..'\\ESRLive.dll'; local f=io.open(d,'rb');if f then f:close();for _,n in ipairs({'start','tick','begin','next','end','report'}) do b[n]=assert(package.loadlib(d,'luaopen_esr_'..n)) end;b.probe=assert(package.loadlib(d,'luaopen_amp_bridge'));b.zero=assert(package.loadlib(d,'luaopen_amp_bridge_zero'));b.timeBegin=assert(package.loadlib(d,'luaopen_amp_callback_begin'));b.timeEnd=assert(package.loadlib(d,'luaopen_amp_callback_end'));for _,n in ipairs({'bridge','rank','ui'}) do b[n..'Begin']=assert(package.loadlib(d,'luaopen_esr_'..n..'_begin'));b[n..'End']=assert(package.loadlib(d,'luaopen_esr_'..n..'_end')) end;break end end
        assert(b.start,'ESRLive.dll missing');assert(count(b.probe)==7 and count(b.zero)==0,'bridge protocol unsupported');bindings=b
    end
    local function start()
        bind()
        local m={getManager('AnalyticsManager'),getManager('SaveLoadManager'),getManager('TimeManager'),getManager('WorldMapManager')}
        local path=assert(os.getenv('LOCALAPPDATA'))..'\\Stalker2\\Saved\\ESR2_live_request.txt'
        local f=assert(io.open(path,'w'));assert(f:write(string.format('%016X %016X %016X %016X 0 0',m[1]:GetAddress(),m[2]:GetAddress(),m[3]:GetAddress(),m[4]:GetAddress())));assert(f:close())
        local ready=bindings.start(true);os.remove(path);assert(ready==true,'native build or layout rejected')
        managers=m; initialized=true;LIVE_FRAME=nil;step=0;lastError=nil;cachedPC=nil;resetUI();log('Live native sources bound')
    end
    local function readFrame()
        if bindings.begin(true)~=true then return end
        local v={}
        for i=1,51 do local n=0;for shift=0,60,4 do n=n | (count(bindings.next)<<shift) end;assert(n>=0,'bridge integer overflow');v[i]=n end
        assert(bindings['end'](true)==true,'incomplete frame')
        assert(v[1]==v[2]+v[3],'kill totals mismatch')
        local m,o,mxp,oxp=0,0,0,0
        for i=1,29 do if i<=19 then m=m+v[22+i];mxp=mxp+v[22+i]*KILL_DEFAULTS[i] else o=o+v[22+i];oxp=oxp+v[22+i]*KILL_DEFAULTS[i] end end
        assert(m==v[2] and o==v[3] and mxp==v[4] and oxp==v[15],'category totals mismatch')
        local expected=v[4]+v[15]+v[5]*4+v[6]*6+v[7]*6+v[8]*6+v[9]*3+v[10]//2500+v[11]*60+v[12]*8+v[14]*40
        assert(expected==v[16],'native core XP mismatch')
        assert(v[22]<=23,'region count outside verified range')
        LIVE_FRAME=v
        log(string.format('LIVE core=%d main=%d side=%d hours=%d locations=%d hubs=%d regions=%d',v[16],v[17],v[18],v[19],v[20],v[21],v[22]))
    end
    local function tick()
        step=step+1
        if not initialized then
            if os.time()<retryAt then return end
            retryAt=os.time()+5
            local _,pawn=playerPawn();if not pawn then pending('waiting for loaded game');return end
            start()
        end
        for _,m in ipairs(managers) do if not valid(m) then initialized=false;pending('manager changed');return end end
        if bindings.tick(true)~=true then pending('native snapshot stabilizing');return end
        local function measured(name,fn)
            bindings[name..'Begin']()
            local ok,err=pcall(fn)
            bindings[name..'End']()
            if not ok then error(err) end
        end
        measured('bridge',readFrame)
        if not LIVE_FRAME then pending('no complete frame');return end
        LIVE_READY=true;unavailable=false
        -- Gameplay calculation stays independent of all widget discovery.
        if step%4==0 or (not STATE and step%4==1) then
            measured('rank',function()
                local _,pawn=playerPawn();if not pawn then pending('no player pawn');return end
                deathObserveGameplay()
                displayState=recalc();updateEngineRank(displayState)
            end)
        end
        if not LIVE_READY then return end
        -- Preparation uses the existing game-thread tick. Discover a unique live
        -- page even while hidden. Never construct in a UObject creation callback.
        -- After mounting, only cheap identity checks and changed text remain.
        local ok,err=pcall(function() measured('ui',function()
            local open,view=pdaOpen()
            local opened=open and not uiWasOpen
            local changed=open and (not valid(uiView) or not sameWidget(uiView,view))
            if opened or changed then
                uiAttempts,uiRetry,uiLayoutBudget=0,0,12
                resetOriginalPanels()
                if changed then uiSource,uiPanel=nil,nil end
            end
            uiWasOpen=open
            if open then uiView=view end
            local state=STATE or displayState
            if not state then return end
            local mounted=valid(uiSource) and valid(uiPanel) and mountedRows() and sameWidget(rows.panel,uiPanel)
            if not mounted then
                if step<uiRetry then return end
                if uiAttempts>=16 then uiAttempts=0;uiRetry=step+40;return end
                uiAttempts=uiAttempts+1
                -- Fast first attempts when the view is opened; bounded slower
                -- warmup for games that instantiate the page during loading.
                uiRetry=step+(open and (uiAttempts<=4 and 1 or 4) or 8)
                local got,slots=readStatistics()
                if not got then return end
                local source,panel=nativePageRow(slots,false)
                if not valid(source) then source,panel=nativePageRow(slots,true) end
                if not valid(source) or not valid(panel) then return end
                uiSource,uiPanel=source,panel
                detectDisplayLanguage(slots,source)
                displayState=recalc();state=STATE or displayState
                if not state then return end
                if updateStatsUI(nil,state,uiSource,uiPanel) then
                    uiAttempts=0;uiRetry=0;uiLayoutBudget=12;resetOriginalPanels()
                    log('UI prepared '..(open and 'open' or 'hidden')..' step='..step)
                else return end
            elseif step%4==0 or opened then
                updateStatsUI(nil,state,uiSource,uiPanel)
            end
            if uiLayoutBudget>0 then
                uiLayoutBudget=uiLayoutBudget-1
                adjustOriginalPanels(uiSource,uiPanel)
            end
        end) end)
        if not ok then
            uiRetry=step+4
            if uiAttempts<=1 then log('UI retry: '..tostring(err)) end
        end
    end
    local function saveReport()
        if not bindings or not bindings.report(true) then log('Native report unavailable');return end
        local dir=assert(os.getenv('LOCALAPPDATA'))..'\\Stalker2\\Saved\\'
        local base=dir..'ExpSystemRanks_2.0_Beta_live.log'
        local f=assert(io.open(base,'rb'));local data=f:read('*a');f:close()
        local stamp=os.date('%Y%m%d_%H%M%S')
        local path
        repeat
            reportSeq=reportSeq+1
            path=dir..string.format('ExpSystemRanks_2.0_%s_%04d.log',stamp,reportSeq)
            local old=io.open(path,'rb');if old then old:close() else break end
        until false
        local out=assert(io.open(path,'wb'));assert(out:write(data));assert(out:write('\nLUA_REPORT ready='..tostring(LIVE_READY)..' xp='..tostring(STATE and STATE.xp)..' title='..tostring(STATE and STATE.title)..' mounted='..tostring(not not mountedRows())..' page='..tostring(rows.page)..'\nLAYOUT '..layoutStatus()..'\n'));assert(out:close());log('Report saved: '..path)
    end
    local function launchLoop()
        loopGeneration=loopGeneration+1
        local generation=loopGeneration
        LoopAsync(250,function()
            if generation~=loopGeneration then return true end
            if running then
                if os.time()-queuedAt<10 then return false end
                log('LIVE watchdog: expired callback; retry')
                running=false
            end
            ticket=ticket+1
            local mine=ticket
            running=true;queuedAt=os.time()
            local queued,e=pcall(ExecuteInGameThread,function()
                if mine~=ticket or generation~=loopGeneration then return end
                local ok,err=pcall(function()
                    local measure=bindings and initialized
                    if measure then bindings.timeBegin() end
                    pcall(mcmMigration.tick)
                    local success,why=pcall(tick)
                    if measure then bindings.timeEnd() end
                    if not success then error(why) end
                end)
                running=false
                if not ok then
                    initialized=false;retryAt=os.time()+5
                    local reason=tostring(err)
                    pcall(pending,'native error')
                    if lastError~=reason then lastError=reason;log('live error '..reason) end
                end
            end)
            if not queued then running=false;log('game thread scheduling error '..tostring(e)) end
            return false
        end)
    end
    if type(RegisterConsoleCommandHandler)=='function' then
        esrRegisterConsole('ESRLiveStatus',function() ExecuteInGameThread(function() log('live ready='..tostring(LIVE_READY)..' XP='..tostring(STATE and STATE.xp)..' running='..tostring(running)..' step='..step);local ok,err=pcall(saveReport);if not ok then log('Report error: '..tostring(err)) end end);return true end)
        esrRegisterConsole('ESRLiveRebind',function() ExecuteInGameThread(function()
            ticket=ticket+1;running=false;initialized=false;retryAt=0;unavailable=false;LIVE_FRAME=nil
            pending('manual rebind');launchLoop();log('LIVE loop restarted')
        end);return true end)
    end
    if type(LoopAsync)=='function' and type(ExecuteInGameThread)=='function' then
        pending('initialization')
        launchLoop()
        log('v'..VERSION..' enabled; live XP / original PDA layout / ASI icon set')
    end
end
