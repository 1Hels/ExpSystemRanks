/* Exact 2.1 translations, extracted from main.lua. */
static const struct {const char* code; const W *rank,*xp,*tier[8];} locales[]={
{"en",L"Rank:",L"Experience:",{L"Rookie",L"Trainee",L"Experienced",L"Professional",L"Veteran",L"Expert",L"Master",L"Legend"}},
{"ru",L"Звание:",L"Опыт:",{L"Новичок",L"Стажёр",L"Опытный",L"Профессионал",L"Ветеран",L"Эксперт",L"Мастер",L"Легенда"}},
{"uk",L"Звання:",L"Досвід:",{L"Новачок",L"Стажер",L"Досвідчений",L"Професіонал",L"Ветеран",L"Експерт",L"Майстер",L"Легенда"}},
{"ar",L"الرتبة:",L"الخبرة:",{L"مبتدئ",L"متدرب",L"متمرس",L"محترف",L"مخضرم",L"خبير",L"أستاذ",L"أسطورة"}},
{"cs",L"Hodnost:",L"Zkušenosti:",{L"Nováček",L"Učeň",L"Zkušený",L"Profesionál",L"Veterán",L"Expert",L"Mistr",L"Legenda"}},
{"de",L"Rang:",L"Erfahrung:",{L"Neuling",L"Anwärter",L"Erfahren",L"Profi",L"Veteran",L"Experte",L"Meister",L"Legende"}},
{"es",L"Rango:",L"Experiencia:",{L"Novato",L"Aprendiz",L"Experimentado",L"Profesional",L"Veterano",L"Experto",L"Maestro",L"Leyenda"}},
{"fr",L"Rang:",L"Expérience:",{L"Novice",L"Apprenti",L"Expérimenté",L"Professionnel",L"Vétéran",L"Expert",L"Maître",L"Légende"}},
{"it",L"Grado:",L"Esperienza:",{L"Novizio",L"Apprendista",L"Esperto",L"Professionista",L"Veterano",L"Specialista",L"Maestro",L"Leggenda"}},
{"ja",L"ランク：",L"経験値：",{L"新人",L"見習い",L"熟練者",L"プロ",L"ベテラン",L"エキスパート",L"マスター",L"レジェンド"}},
{"ko",L"계급:",L"경험치:",{L"신참",L"수습생",L"숙련자",L"전문가",L"베테랑",L"고수",L"마스터",L"전설"}},
{"pl",L"Ranga:",L"Doświadczenie:",{L"Nowicjusz",L"Stażysta",L"Doświadczony",L"Profesjonalista",L"Weteran",L"Ekspert",L"Mistrz",L"Legenda"}},
{"pt-BR",L"Patente:",L"Experiência:",{L"Novato",L"Aprendiz",L"Experiente",L"Profissional",L"Veterano",L"Especialista",L"Mestre",L"Lenda"}},
{"sr",L"Чин:",L"Искуство:",{L"Почетник",L"Приправник",L"Искусни",L"Професионалац",L"Ветеран",L"Стручњак",L"Мајстор",L"Легенда"}},
{"tr",L"Rütbe:",L"Deneyim:",{L"Acemi",L"Çırak",L"Deneyimli",L"Profesyonel",L"Veteran",L"Uzman",L"Usta",L"Efsane"}},
{"zh-Hans",L"等级：",L"经验：",{L"新手",L"见习者",L"老手",L"专业人士",L"老兵",L"专家",L"大师",L"传奇"}},
{"zh-Hant",L"等級：",L"經驗：",{L"新手",L"見習者",L"老手",L"專業人士",L"老兵",L"專家",L"大師",L"傳奇"}},
{"es-419",L"Rango:",L"Experiencia:",{L"Novato",L"Aprendiz",L"Experimentado",L"Profesional",L"Veterano",L"Experto",L"Maestro",L"Leyenda"}},
};
static D locale_index=0,locale_generation;

static const W*const locale_evidence[18][9]={
{L"Headshots",L"Stealth kills",L"Knife kills",L"Artifacts found",L"Anomalies found",L"Regions discovered",L"Blueprints found",L"Time in the Zone",L"Coupons received"},
{L"Выстрелов в голову",L"Скрытных убийств",L"Убийств ножом",L"Найдено артефактов",L"Найдено аномалий",L"Открыто регионов",L"Чертежей найдено",L"Время в Зоне",L"Купонов получено"},
{L"Пострілів у голову",L"Прихованих убивств",L"Убито ножем",L"Знайдено артефактів",L"Знайдено аномалій",L"Відкрито регіонів",L"Знайдено креслень",L"Часу в Зоні",L"Купонів отримано"},
{L"إصابات الرأس",L"القتل المتخفي",L"القتل بالسكين",L"القطع الأثرية المُكتشفة",L"حالات الشذوذ المُكتشفة",L"الأقاليم المُكتشفة",L"المخططات المُكتشفة",L"الوقت في المنطقة",L"القسائم المستلمة"},
{L"Zásahy do hlavy",L"Tiché zářezy",L"Zářezy nožem",L"Nalezené artefakty",L"Nalezené anomálie",L"Objevené oblasti",L"Nalezené nákresy",L"Čas strávený v Zóně",L"Obdržené kupony"},
{L"Kopfschüsse",L"Heimliches Töten",L"Messer-Kills",L"Gefundene Artefakte",L"Gefundene Anomalien",L"Entdeckte Regionen",L"Gefundene Blaupausen",L"Zeit in der Zone",L"Erhaltene Marken"},
{L"Tiros a la cabeza",L"Muertes con sigilo",L"Muertes a cuchillo",L"Artefactos encontrados",L"Anomalías encontradas",L"Regiones descubiertas",L"Planos encontrados",L"Tiempo en la Zona",L"Cupones recibidos"},
{L"Tirs en pleine tête",L"Éliminations furtives",L"Éliminations au couteau",L"Artefacts trouvés",L"Anomalies trouvées",L"Régions découvertes",L"Plans trouvés",L"Temps passé dans la Zone",L"Coupons reçus"},
{L"Colpi alla testa",L"Uccisioni furtive",L"Uccisioni con il coltello",L"Reperti trovati",L"Anomalie trovate",L"Regioni scoperte",L"Progetti trovati",L"Tempo trascorso nella Zona",L"Buoni ricevuti"},
{L"ヘッドショット",L"ステルスキル",L"ナイフによるキル",L"発見したアーティファクト",L"発見したアノマリー",L"発見した地域",L"発見した設計図",L"ゾーン滞在時間",L"受け取ったクーポン"},
{L"헤드샷",L"은신 처치",L"대검 처치",L"아티팩트 발견",L"이상 현상 발견",L"지역 발견",L"설계도 발견",L"존의 시간",L"쿠폰 획득"},
{L"Strzały w głowę",L"Zabójstwa po cichu",L"Zabójstwa nożem",L"Znalezione artefakty",L"Znalezione anomalie",L"Odkryte regiony",L"Znalezione schematy",L"Czas spędzony w Zonie",L"Otrzymane kupony"},
{L"Tiros na cabeça",L"Assassinatos furtivos",L"Abatimentos com faca",L"Artefatos encontrados",L"Anomalias encontradas",L"Regiões descobertas",L"Projetos encontrados",L"Tempo na Zona",L"Cupons recebidos"},
{L"Погодака у главу",L"Убистава кришом",L"Убистава ножем",L"Пронађено артефаката",L"Пронађено аномалија",L"Откривено региона",L"Пронађено нацрта",L"Времена у Зони",L"Добијено купона"},
{L"Kafadan vuruş",L"Sessiz öldürme",L"Bıçakla öldürme",L"Bulunan artefakt",L"Bulunan anomali",L"Keşfedilen bölge",L"Bulunan şema",L"Bölge'de geçirilen zaman",L"Alınan kupon"},
{L"爆头",L"潜行击杀",L"匕首击杀",L"已发现的超自然体",L"已发现的特异点",L"已发现区域",L"已发现的蓝图",L"在变异区度过的时间",L"收到配给券"},
{L"爆頭",L"潛行擊殺",L"用刀擊殺",L"已找到的神器",L"已找到的特異點",L"已發現的區域",L"已找到的藍圖",L"身處特異區的時間",L"已取得代金券"},
{L"Disparos a la cabeza",L"Asesinatos con sigilo",L"Asesinatos con cuchillo",L"Artefactos encontrados",L"Anomalías encontradas",L"Regiones descubiertas",L"Planos encontrados",L"Tiempo en la Zona",L"Cupones recibidos"},
};
static int locale_match(const char*s){for(D i=0;i<sizeof(locales)/sizeof(*locales);i++)if(eq(s,locales[i].code))return (int)i;if(prefix(s,"zh-TW")||prefix(s,"zh-HK")||prefix(s,"zh-MO")||prefix(s,"zh-Hant"))s="zh-Hant";else if(prefix(s,"zh"))s="zh-Hans";else if(prefix(s,"pt"))s="pt-BR";else if(prefix(s,"es-MX")||prefix(s,"es-419"))s="es-419";for(D i=0;i<sizeof(locales)/sizeof(*locales);i++)if(eq(s,locales[i].code)||(prefix(s,locales[i].code)&&s[2]=='-'&&locales[i].code[2]==0))return (int)i;return 0;}
static W locale_fold(W c){if(c>='A'&&c<='Z')return c+32;if(c>=0x410&&c<=0x42f)return c+32;if(c==0x401)return 0x451;if(c==0xa0||c==0x202f||c==0x2009||c=='\t')return ' ';return c;}
static int locale_label_eq(const W*a,const W*b){while(locale_fold(*a)==' ')a++;while(locale_fold(*b)==' ')b++;unsigned n=0,m=0;while(a[n])n++;while(b[m])m++;while(n&&(locale_fold(a[n-1])==' '||a[n-1]==':'||a[n-1]==0xff1a))n--;while(m&&(locale_fold(b[m-1])==' '||b[m-1]==':'||b[m-1]==0xff1a))m--;if(n!=m||!n)return 0;for(unsigned i=0;i<n;i++)if(locale_fold(a[i])!=locale_fold(b[i]))return 0;return 1;}
static __attribute__((unused)) int locale_choose(const W* const *labels){int best=-1,score=0,tie=0;for(int l=0;l<18;l++){int n=0;for(int j=0;j<9;j++)if(labels[j]&&locale_label_eq(labels[j],locale_evidence[l][j]))n++;if(n>score){best=l;score=n;tie=0;}else if(n==score&&n>0){if(best>=0&&eq(locales[best].code,"es")&&eq(locales[l].code,"es-419"))continue;tie=1;}}return score>=2&&!tie?best:-1;}
