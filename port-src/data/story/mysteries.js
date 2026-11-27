// 落日镇三大趣味支线奇案：
// 1. 《午夜防风草惨案》（mystery.turnip / westwood.clue）
// 2. 《老银矿酒馆的魔鬼椒赌局》（mystery.chili）
// 3. 《雾气汤泉的百年回音》（mystery.hotspring / backhill.shrine / mine1.tablet）

export const MYSTERY_STORY = {
  'mystery.turnip': [
    {
      if: { flag: 'mys_turnip_done' },
      then: [
        { say: '多亏你顺着西河湾捉住那只啃菜小家伙，如今菜地防风草个个长得齐整，老姜的靴子也没再被咬过！', who: '老姜', expr: 1 },
        { end: true },
      ],
    },
    {
      if: { not: { flag: 'mys_turnip_start' } },
      then: [
        { emote: 'laojiang', icon: '!' },
        { say: '正想找你搭把手查案！昨晚菜地边刚拔好的一筐防风草，今早全被啃成了齐刘海！', who: '老姜', expr: 2 },
        { say: '现场只剩两排细碎的三趾小爪印，还有几片亮晶晶的豌豆碎壳，一路往镇西边的西河湾林子里延伸。', who: '老姜', expr: 0 },
        { set: 'mys_turnip_start' },
        { note: '【奇案一 · 午夜防风草惨案】已记下线索：出镇西门前往「西河湾」林间空地追查贪吃小龙！' },
        { end: true },
      ],
    },
    { say: '那串三趾小爪印和脆壳残渣一路往西出镇进了西河湾。你去河边苏铁林里蹲点瞧瞧，别让它连夜偷光菜窖！', who: '老姜', expr: 0 },
  ],

  'westwood.clue': [
    {
      if: { flag: 'mys_turnip_done' },
      then: [
        { note: '西河湾苏铁树下的土窝干干净净，只留着半截啃剩的烤豌豆壳，看来那只小鹦鹉嘴龙彻底改吃正经干果啦。' },
        { end: true },
      ],
    },
    { set: 'mys_turnip_start' },
    { emote: 'me', icon: '!' },
    { note: '拨开西河湾溪畔一丛矮苏铁，只见几片亮晶晶的豆壳渣后面，蹲着一只屁股翘着毛刷鬃的小龙——' },
    { shake: 5 },
    { note: '它嘴里正横叼着半根沾泥巴的防风草，拿圆溜溜的硬喙「咔吧咔吧」当磨牙棒啃得起劲！' },
    { say: '抓住现行啦！难怪镇里菜地防风草一夜全剃了齐刘海——原来是只贪吃的小鹦鹉嘴龙！', who: '小满', expr: 2 },
    {
      prompt: '人赃并获！面对嘴角还挂着萝卜须的小家伙，你打算怎么处置？',
      choices: [
        {
          label: '（暖心）掏出烤豌豆哄顺它：「防风草留给镇上熬汤，这包脆豆归你，跟我走！」',
          heart: ['xiaoman', 20],
          steps: [
            { emote: 'me', icon: '\u2665' },
            { note: '小鹦鹉嘴龙嗅到香喷喷的烤豌豆味，立刻吐掉沾泥的防风草根，乖乖扑进你怀里蹭靴子！' },
            { dino: 'psittacosaurus', level: 6 },
            { give: 's_parsnip', n: 4 },
            { say: '哇，刚还凶巴巴护食呢，一颗烤豌豆就收服啦！这几包防风草籽拿回去补种吧！', who: '小满', expr: 1 },
          ],
        },
        {
          label: '（吐槽）叉腰押回镇公所：「啃人家菜根挺顺嘴啊？罚你去给老姜警长看门抵债！」',
          heart: ['laojiang', 20],
          steps: [
            { emote: 'laojiang', icon: '!' },
            { note: '你拎着小家伙后颈把它送去向老姜报到，结果它一进警长署就帮老姜把散落的旧铁牌衔得整整齐齐！' },
            { give: 'black_coffee', n: 2 },
            { give: 'retro', n: 3 },
            { say: '小家伙看门倒挺机灵……算啦，这两罐黑咖跟三根好套索归你，算破案酬劳！', who: '老姜', expr: 1 },
          ],
        },
        {
          label: '（考据）先切磋一局收服：「角质鹦鹉喙配尾鬃刚毛，天生的啃硬果行家！」',
          heart: ['mianshen', 15],
          steps: [
            { emote: 'me', icon: '?' },
            { wild: 'psittacosaurus', level: 6, noLose: true },
            { dino: 'psittacosaurus', level: 6 },
            { give: 'w_amber', n: 1 },
            { note: '你在小家伙藏零食的树洞里还顺手摸出一块亮闪闪的琥珀块！' },
          ],
        },
      ],
    },
    { set: 'mys_turnip_done' },
  ],

  'mystery.chili': [
    {
      if: { flag: 'mys_chili_done' },
      then: [
        { emote: 'maisui', icon: '!' },
        { say: '上回那锅红砂惊雷椒大锅炖把两个吹牛汉子辣得抱着水桶喘气，打那以后谁也不敢再小瞧我的大铜锅！', who: '麦穗', expr: 1 },
        { say: '顺带一提，九筒桌底下那张欠条总算让阿拓帮忙擦干净了。', who: '九筒', expr: 3 },
        { end: true },
      ],
    },
    { emote: 'maisui', icon: '!' },
    { shake: 6 },
    { note: '老银矿酒馆深处忽然一阵拍桌叫好！铁轨测量员与牧道猎手涨红了脸，正拍着铜桌比谁敢吞下麦穗新熬的镇店狠菜。' },
    { say: '少废话！这锅「红砂惊雷椒大锅炖」里下了七种秋辣子，谁先伸手抓冷水杯，这周全酒馆的蒜归他剥！', who: '麦穗', expr: 2 },
    { emote: 'jiutong', icon: '?' },
    { say: '咳咳，闲着也是闲着——一比三开盘咯！桌下伶盗龙帮我盯着筹码呢，新来的要不要也押两手、或者亲自尝一勺？', who: '九筒', expr: 1 },
    {
      prompt: '铜锅冒着紫红辣气滚滚翻腾，你要怎么掺和这场荒原赌局？',
      choices: [
        {
          label: '（暖心）端起汤碗替快辣翻的测量员分走一半：「图个热乎劲，别真把肠胃烧穿了！」',
          heart: ['maisui', 20],
          steps: [
            { shake: 4 },
            { note: '你面不改色吞下一块滚烫辣肉，顺手把糖水茶推给满头大汗的测量员，满屋顿时轰然拍手！' },
            { say: '……行啊小家伙，嗓子眼比老铁锅还抗造！这两份不呛喉的红辣炖肉留给你路上带！', who: '麦穗', expr: 1 },
            { give: 'stew_meat', n: 2 },
          ],
        },
        {
          label: '（吐槽）坐上牌桌跟九筒一拍即合：「我押麦穗姑奶奶的铜锅稳赢，赢了全桌分烤豆！」',
          heart: ['jiutong', 20],
          steps: [
            { emote: 'jiutong', icon: '\u266a' },
            { note: '才第二口，测量员和猎手双双捂着嘴巴冲去水缸灌水！九筒笑着一拢筹码，把赢来的零嘴与种子分你一半！' },
            { give: 'bean_roast', n: 3 },
            { give: 's_chili', n: 2 },
            { say: '瞧见没？跟着老哥买大锅赢准没错！这几包烤豆子跟红辣椒籽拿回去换银元花！', who: '九筒', expr: 1 },
          ],
        },
        {
          label: '（考据）凑近闻香记下配比：「辣素配热汤促循环，这不正好教恐龙练喷火抗热！」',
          heart: ['xiaoman', 15],
          steps: [
            { say: '哟，头一回见人对着我的辣肉锅掏笔记本！来来，顺便叫你的恐龙也闻闻火气！', who: '麦穗', expr: 1 },
            { give: 'chili', n: 2 },
            { give: 'coffee', n: 2 },
            { teach: 'ember_spit', ok: [{ say: '好身手！连火星吐息都跟这锅底一样旺！', who: '麦穗', expr: 1 }] },
          ],
        },
      ],
    },
    { set: 'mys_chili_done' },
  ],

  'backhill.shrine': [
    {
      if: { flag: 'mys_hotspring_done' },
      then: [
        { act: 'healParty' },
        { note: '乳蓝汤泉暖雾缭绕，你与恐龙伙伴舒舒服服泡了个脚，精力和体力全回满了！石龛里的铜壳日志静静映着天光。' },
        { end: true },
      ],
    },
    { act: 'healParty' },
    { emote: 'me', icon: '?' },
    { note: '乳白色的暖泉蒸汽在松林间缓缓升起，全队伙伴舒爽地吐出一口热气，奔波的疲惫瞬间消散！' },
    { note: '正要起身时，你发现泉边圆润的鹅卵石龛缝里嵌着半截生锈却闪着微光的铜铆钉——上面刻着一行百年前的勘探记号！' },
    { say: '「地磁风暴夜，泉水沸如煮汤……余下半卷铜壳日志封于北麓古矿坑石碑之后。」', who: '古旧刻痕', expr: 0 },
    { set: 'mys_hs_shrine' },
    { give: 'snow_bamboo', n: 1 },
    {
      if: { flag: 'mys_hs_mine' },
      then: [{ call: 'mystery.hotspring' }],
      else: [{ note: '【奇案三 · 雾气汤泉的百年回音】顺着后山北侧洞口进入「叠层古矿坑」，寻找另一半铜壳日志吧！' }],
    },
  ],

  'mine1.tablet': [
    {
      if: { flag: 'mys_hotspring_done' },
      then: [
        { note: '古矿坑石碑上的琥珀光晕温柔闪烁，上面百年前勘探队与板龙同眠避难的铜壳日志已被你妥善记录进《边疆龙谱》。' },
        { end: true },
      ],
    },
    { set: 'mys_hs_mine' },
    { emote: 'me', icon: '!' },
    { shake: 4 },
    { note: '你拂去岩壁上金黄的琥珀矿粉，石碑底座凹槽里赫然卡着一只密封完好的百年黄铜日志匣！' },
    { call: 'mystery.hotspring' },
  ],

  'mystery.hotspring': [
    {
      if: { flag: 'mys_hotspring_done' },
      then: [
        { note: '百年前那段写满风雪与共生的铜壳日志已由你整理归档，后山汤泉的水雾仿佛一直传唱着那夜的回音。' },
        { end: true },
      ],
    },
    { emote: 'me', icon: '\u2665' },
    { note: '铜壳弹开一角，里头压着张没有受潮的厚牛皮纸，墨迹在琥珀矿壁映照下清晰如新：' },
    { note: '「百年前秋末地磁风暴夜，测绘队困于古矿坑，火药受潮尽毁。正绝望时，一头年迈板龙引我们来此汤泉避寒。」' },
    { note: '「原来落日镇底下并不是死矿脉，而是三纪元时光叠在一起喘气的暖窝。愿后来者记住：山谷先属于风、泉水与奔跑的龙群，而后才属于停靠的列车。」' },
    {
      prompt: '合上百年前先驱留下的铜壳日志，你心里涌起一股说不出的感动——',
      choices: [
        {
          label: '（暖心）小心拭净铜匣收好：「先辈没用炸药毁掉山谷，我们这代人更会守好！」',
          heart: ['mianshen', 20],
          steps: [
            { say: '……能读懂这句老话的人，才配把高架与牧场一起守到百年之后。', who: '老灯', expr: 1 },
            { give: 'w_amber', n: 2 },
            { give: 'reboot', n: 2 },
          ],
        },
        {
          label: '（吐槽）对着温泉雾气晃晃铜壳：「好家伙，连一百年前的先辈都知道泡汤避风暴摸鱼！」',
          heart: ['atuo', 20],
          steps: [
            { say: '哈哈哈，这理儿我阿拓服！风暴来了先泡个热泉再赶路，才叫懂活法！', who: '阿拓', expr: 1 },
            { give: 'w_amber', n: 2 },
            { give: 'black_coffee', n: 2 },
          ],
        },
        {
          label: '（考据）临摹下地磁与琥珀叠层记录：「三纪元水脉与地热交汇，难怪绿洲会出现活菊石！」',
          heart: ['baiyan', 20],
          steps: [
            { say: '真实、完整的地层实录……这半本铜壳日志比学院金库里的假论文贵重一万倍。', who: '白砚', expr: 1 },
            { give: 'w_amber', n: 2 },
            { give: 'w_ginkgo', n: 2 },
          ],
        },
      ],
    },
    { set: 'mys_hotspring_done' },
  ],

  // 新地图偶遇镇民时的特殊寒暄支线
  'backhill.mianshen': [
    { emote: 'mianshen', icon: '\u266a' },
    { say: '后山这口汤泉水汽真养人哪！每天忙完牧场过来浸浸膝盖，连板龙都跟着打哈欠犯困咯。', who: '棉婶', expr: 1 },
  ],
  'backhill.laodeng': [
    { emote: 'laodeng', icon: '...' },
    { say: '温泉石龛下头连着三叠纪地热缝，往北洞口进去就是古矿坑——脚步放轻，别惊动岩壁里打盹的小龙。', who: '老灯', expr: 0 },
  ],
  'westwood.xiaoman': [
    { emote: 'xiaoman', icon: '\u2665' },
    { say: '西河湾的古苏铁叶子长得太神气啦！我正在《边疆龙谱》边上偷偷添两笔水彩呢。', who: '小满', expr: 1 },
  ],
  'westwood.atuo': [
    { emote: 'atuo', icon: '!' },
    { say: '这片苏铁林以前连马都钻不过，修出木桥以后倒是摸鱼吹风的好去处！', who: '阿拓', expr: 1 },
  ],
  'reedlake.jiutong': [
    { emote: 'jiutong', icon: '\u266a' },
    { say: '芦苇荡晚风一吹比酒馆凉快多啦！篝火边烤两串小河虾，神仙都不换。', who: '九筒', expr: 1 },
  ],
  'reedlake.laojiang': [
    { say: '南芦苇滩水浅岸平，傍晚常有涉水龙来饮水。巡完这一圈，老夫也该回镇上泡杯热黑咖了。', who: '老姜', expr: 0 },
  ],
};
