// 序章：落日镇站前月台 (6,9) 下车 → 落日镇东南角牧场围栏 (25..29,19) 三选一幼龙 → 闯祸喜剧初见 → 酒窖/农耕/支线奇案开启

const MIANSHEN_GUIDE = [
  {
    if: { not: { flag: 'got_starter' } },
    then: [
      { emote: 'mianshen', icon: '!' },
      { say: '东边来的新面孔？可算盼着你过来压场啦！', who: '棉婶', expr: 1 },
      { say: '围栏里挤着三只刚破壳的小祖宗：吹铁桶的小副栉龙、顶小鱼干的小棘龙、还有专爱叼人车票的小古神翼龙！', who: '棉婶', expr: 0 },
      { say: '凑近东南角木栏边（25..29 格那排围栏）摸摸它们的脾气，挑一只带在身边吧！', who: '棉婶', expr: 1 },
      { end: true },
    ],
  },
  {
    if: { not: { flag: 'first_bug' } },
    then: [
      { emote: 'mianshen', icon: '!' },
      { say: '刚领了幼龙先别急着出东门！让它跟棚前扑棱翅膀的野小蛙嘴龙轻轻过两招练练胆子！', who: '棉婶', expr: 0 },
      { wild: 'anurognathus', level: 3, noLose: true },
      { set: 'first_bug' },
      { say: '瞧，顺着习性出招是不是顺手多了？这五根麻绳套索和三包小葱籽先揣好。', who: '棉婶', expr: 1 },
      { give: 'retro', n: 5 },
      { set: 'got_retro' },
      { give: 's_onion', n: 3 },
      { set: 'd_home' },
      { note: '小镇日常正式开启：镇西黑土可种菜垂钓，北面门廊下有麦穗九筒守着的地下酒窖，东门外则是红砂牧道！' },
      { end: true },
    ],
  },
  {
    prompt: '棉婶擦擦手上的干草末，笑眯眯看着你的小龙伙伴：',
    choices: [
      {
        label: '（暖心）「小家伙跟着我吃香喝辣，胖了一圈呢！」',
        heart: ['mianshen', 15],
        steps: [{ say: '哎哟，瞧它皮毛亮得像涂了油！外头风沙大，累了随时回来歇脚喝麦糊！', who: '棉婶', expr: 1 }],
      },
      {
        label: '（吐槽）「它半夜老把我的铁锄头当磨牙棒啃……」',
        heart: ['mianshen', 15],
        steps: [{ say: '哈哈哈，那算好的！石头的肿头龙小时候把我家洗衣搓板顶劈成两半呢！', who: '棉婶', expr: 1 }],
      },
      {
        label: '（考据）「幼龙成长期每天跑动加饱食能加快换羽换鳞！」',
        heart: ['xiaoman', 15],
        steps: [{ say: '听听，讲得头头是道！棚里的干草和清水永远给你和伙伴留着一槽。', who: '棉婶', expr: 1 }],
      },
    ],
  },
];

const LAOJIANG_TALK = [
  { act: 'lostCheck' },
  {
    if: { all: [{ flag: 'got_starter' }, { not: { flag: 'mys_turnip_done' } }] },
    then: [
      {
        prompt: '老姜把黑色警长帽檐往上一推，皱眉盯着镇西菜地的方向：',
        choices: [
          {
            label: '打听「午夜防风草惨案」的线索',
            steps: [{ call: 'mystery.turnip' }],
          },
          {
            label: '随便聊聊镇上治安和红砂牧道',
            steps: [
              { say: '镇东红砂牧道外头有野龙出没。出门带着手磨黑咖和套索，天黑别硬撑。', who: '老姜', expr: 0 },
              { say: '在荒原捡着别人掉的旧铁牌或裂罗盘，记得交回镇公所，老夫按八十银元一件给你结赏金！', who: '老姜', expr: 0 },
            ],
          },
        ],
      },
      { end: true },
    ],
  },
  { say: '镇东红砂牧道外头有野龙出没。出门带着热黑咖和套索，天黑别硬撑；后山、西河湾和南芦苇滩也刚修通了小道。', who: '老姜', expr: 0 },
];

export const CH0_STORY = {
  prologue: [
    { fade: 'out', t: 10 },
    { note: '蒸汽火车发出一声悠长汽笛，喷着白汽缓缓停靠在落日镇站前月台。' },
    { note: '你摸了摸衣兜里那半张退不了的旧车票——红砂与绿洲草香混在一起的热风扑面吹来，远处隐约传来奇怪的低音号角声。' },
    { fade: 'in', t: 350 },
    { emote: 'xiaoman', icon: '!' },
    { say: '东边大城来的新旅人？别傻站月台吹沙子啦！先把随身领巾系好——', who: '小满', expr: 1 },
    { say: '顺着站前石板街往东溜达，再往南拐到落日镇东南角的牧场围栏，棉婶正守着三只刚破壳的小闯祸精等你认主呢！', who: '小满', expr: 1 },
    {
      prompt: '刚下火车就被晒成小麦色的向导丫头堵个正着，你要怎么回话？',
      choices: [
        {
          label: '（暖心）「刚下火车就有人接应，这小镇比想象中热乎多啦！」',
          heart: ['xiaoman', 20],
          steps: [
            { emote: 'xiaoman', icon: '\u2665' },
            { say: '嘿嘿，那是！东南角牧场就在前面不远，快去挑一只合眼缘的幼龙吧！', who: '小满', expr: 1 },
          ],
        },
        {
          label: '（吐槽）「拿着半张退不了的破车票下车，接站居然连杯凉白开都不请？」',
          heart: ['maisui', 15],
          steps: [
            { emote: 'xiaoman', icon: '?' },
            { say: '哇，好嘴硬的新客！想喝热汤往东走到红瓦大酒馆门前下去找我表姐麦穗——不过挑完龙再蹭饭她才给你打折！', who: '小满', expr: 2 },
          ],
        },
        {
          label: '（考据）「红砂岩屑味里混着古苏铁花粉……这山谷莫非真藏着活着的三纪元龙群？」',
          heart: ['xiaoman', 20],
          steps: [
            { emote: 'xiaoman', icon: '!' },
            { say: '哇！鼻子比老灯伯伯还灵！三纪元的家伙全在东南牧场和镇外跑着呢，快去认领第一位搭档吧！', who: '小满', expr: 1 },
          ],
        },
      ],
    },
    { note: '沿着站前石板路往东再向南拐，就能看见落日镇东南角牧场围栏（25..29, 19）里的棉婶与三只幼龙。' },
    { set: 'intro_done' },
  ],

  'route1.atuo': [
    {
      if: { flag: 'egg_given' },
      then: [
        {
          if: { test: 'hasEgg' },
          then: [{ say: '那颗滚进我马鞍袋的怪蛋还没破壳？多在草地牧道走几步路就动静了，比我兜里的烤红薯还热乎！', who: '阿拓', expr: 1 }],
          else: [{ say: '微肿头龙是不是认家得很？跑三百里都认得回来找你靴子味儿！', who: '阿拓', expr: 1 }],
        },
        { end: true },
      ],
    },
    {
      if: { not: { flag: 'got_starter' } },
      then: [
        { emote: 'atuo', icon: '!' },
        { say: '嘿，新来的！棉婶在落日镇东南角牧场围栏那边抓着三只乱闹的小幼龙呢！先顺石板街往东再往南拐去挑一只再来找我！', who: '阿拓', expr: 1 },
        { end: true },
      ],
    },
    { emote: 'atuo', icon: '!' },
    { say: '来得正好！今早骑马跑红砂坡，半路觉着马鞍袋顶得慌——我还当昨晚揣的烤红薯没啃完呢，伸手一摸它居然朝我踢了一脚！', who: '阿拓', expr: 2 },
    { say: '原来是滚进这么一颗温热的未知恐龙蛋！我满荒原野跑哪顾得上蹲窝孵蛋，干脆塞给你捂着，多走走自然就破壳啦！', who: '阿拓', expr: 1 },
    { act: 'giveEgg', sp: 'micropachy', steps: 120 },
    { set: 'egg_given' },
    {
      prompt: '怀里多了一颗暖烘烘还时不时晃两下的花纹恐龙蛋，你怎么回阿拓？',
      choices: [
        {
          label: '（暖心）「放心交给我，一定把它平平安安捂破壳！」',
          heart: ['atuo', 20],
          steps: [{ say: '哈哈痛快！记得多迈步子带着转悠，它肯定是个急性子！', who: '阿拓', expr: 1 }],
        },
        {
          label: '（吐槽）「连蛋跟烤红薯都分不清，难怪你老被九筒在牌桌上坑！」',
          heart: ['atuo', 15],
          steps: [{ say: '喂喂！昨晚没点灯摸黑揣的嘛……走走走，等孵出来看它跑得有多疯！', who: '阿拓', expr: 2 }],
        },
        {
          label: '（考据）「蛋壳呈椭圆流线带微斑，莫非是敏捷的厚颅类小型奔龙？」',
          heart: ['xiaoman', 15],
          steps: [{ say: '哇，连这都摸得出来？你俩以后肯定合得来！', who: '阿拓', expr: 1 }],
        },
      ],
    },
    { note: '收下了阿拓捡来的温热恐龙蛋！多在镇里或牧道走动攒够步数就会破壳。' },
  ],

  'route1.xiaoman': [
    {
      if: { not: { flag: 'got_starter' } },
      then: [
        { emote: 'xiaoman', icon: '!' },
        { say: '棉婶和三只刚破壳的小幼龙就在落日镇东南角牧场围栏那边（25..29, 19）！沿大路往东拐南就看见啦，快去挑一只！', who: '小满', expr: 1 },
        { end: true },
      ],
    },
    {
      if: { all: [{ not: { flag: 'mys_turnip_done' } }, { not: { flag: 'mys_turnip_start' } }] },
      then: [
        {
          prompt: '小满正抱着《边疆龙谱》蹲在路边端详脚印，见你走近连忙招手：',
          choices: [
            {
              label: '凑过去问她在看什么奇怪脚印',
              steps: [{ call: 'mystery.turnip' }],
            },
            {
              label: '聊几句今天龙群和博物手札的事',
              steps: [
                { say: '记住咯：不同恐龙最怕的招式都在《边疆龙谱》和博物手札里写着呢，去西河湾、后山汤泉和南芦苇滩都能遇到新家伙！', who: '小满', expr: 1 },
              ],
            },
          ],
        },
        { end: true },
      ],
    },
    { say: '记住咯：不同恐龙最怕的招式都在《边疆龙谱》和博物手札里写着呢，边走边摸索准没错！', who: '小满', expr: 1 },
  ],

  'route1.chengtuo': [
    {
      if: { flag: 'trip_saltbay' },
      then: [
        { say: '白盐湾车票都揣兜里了，想走随时去站台东头乘支线列车就行！海风大，少带娇气东西。', who: '秤砣', expr: 1 },
        { end: true },
      ],
    },
    { emote: 'chengtuo', icon: '...' },
    { say: '没攒够前两枚星章、没见识过红砂牧道的风沙，老子可不准你坐车往白盐湾乱闯。', who: '秤砣', expr: 0 },
  ],

  'route1.laojiang': LAOJIANG_TALK,
  'tower.laojiang': LAOJIANG_TALK,

  'route1.mianshen': MIANSHEN_GUIDE,
  'tower.mianshen': MIANSHEN_GUIDE,

  'route1.chair': [
    {
      if: { test: 'bundle:fish' },
      then: [{ act: 'restChair' }],
      else: [{ note: '绿洲池塘边的旧木墩：修好「绿洲老柳垂钓台包」后就能摆上躺椅每日歇脚。' }],
    },
  ],

  'route1.shuttle': [
    {
      if: { test: 'bundle:net' },
      then: [{ act: 'shuttle' }],
      else: [{ note: '东门短途马车站牌：修好「东门驿道修缮包」后即可开通镇内一键驿车。' }],
    },
  ],

  'route1.bundles': [{ act: 'bundles' }],
  'route1.train': [{ act: 'trainMenu' }],

  'ranch.starter.parasaur': [
    {
      if: { flag: 'got_starter' },
      then: [{ note: '空暖棚木栏里垫着干净干草，留给其他还没认主的小雏龙。' }, { end: true }],
    },
    { emote: 'me', icon: '!' },
    { note: '你刚俯下身凑近最左边的木栏，小副栉龙就鼓起腮帮子——把脑袋后头才冒尖的小骨冠当成低音号，凑进铁皮水桶口「呜——噗——」吹出一串跑调蒸汽汽笛声！' },
    { shake: 6 },
    { emote: 'atuo', icon: '!' },
    { note: '路过的阿拓吓得一激灵，差点把高筒牛仔帽扣进旁边的草料槽里！' },
    { say: '这憨丫头把站台火车当爹学啦，天天拿空水桶当大喇叭练嗓门，害得老姜昨天多巡了两趟夜！', who: '棉婶', expr: 2 },
    {
      prompt: '顶着水桶印子朝你晃尾巴的小副栉龙一脸骄傲，你怎么回它？',
      choices: [
        {
          label: '（暖心）拍拍它圆脑门：「跑调也挺带劲，以后咱们专门当牧场起床号！」',
          heart: ['mianshen', 20],
          steps: [{ say: '噗嗤——小副栉龙耳朵都乐得抖了两抖！', who: '棉婶', expr: 1 }],
        },
        {
          label: '（吐槽）捂住耳朵：「好家伙，火车站大钟都没你这低音炮扰民！」',
          heart: ['atuo', 15],
          steps: [{ say: '可不是嘛！刚才差点把我牛仔帽震进水槽里！', who: '阿拓', expr: 2 }],
        },
        {
          label: '（考据）掏笔记：「鼻骨共鸣腔初具雏形！借铁桶放大次声波，天生牧群哨兵！」',
          heart: ['xiaoman', 20],
          steps: [{ say: '听听人家讲的多文雅！以后它吹号角正好替你巡栏看门！', who: '棉婶', expr: 1 }],
        },
      ],
    },
    { call: 'ranch.pick_starter', with: { sp: 'parasaur' } },
  ],

  'ranch.starter.spino': [
    {
      if: { flag: 'got_starter' },
      then: [{ note: '空暖棚木栏里垫着干净干草，留给其他还没认主的小雏龙。' }, { end: true }],
    },
    { emote: 'mianshen', icon: '?' },
    { note: '中间围栏那块晒暖的大石头上，小棘龙正一本正经地拿才巴掌大的小背帆顶着棉婶晾在竹竿上的半条小鱼干——假装自己在专心晒太阳，眼珠子还滴溜溜朝旁装无辜！' },
    { emote: 'me', icon: '...' },
    { say: '小祖宗哟！我早起翻了三遍水缸找不到的小鱼干，原来顶在你背帆尖上当风向标呢！', who: '棉婶', expr: 2 },
    { note: '小棘龙慌忙拿前爪捂住嘴，尾巴却诚实地「啪嗒啪嗒」拍着泥地，鼻尖还偷偷往小鱼干方向嗅。' },
    {
      prompt: '面对头顶咸鱼干还拼命装乖的小棘龙，你要怎么接招？',
      choices: [
        {
          label: '（暖心）拿小鱼干边角逗它：「光晒背帆不顶饿，跟我混管够新鲜河虾！」',
          heart: ['mianshen', 20],
          steps: [{ say: '瞧它眼睛瞬间亮成两盏小油灯，馋得直往你裤脚蹭呢！', who: '棉婶', expr: 1 }],
        },
        {
          label: '（吐槽）戳戳它背帆：「还装无辜？鱼尾巴都快让你晒成标本风干啦！」',
          heart: ['maisui', 15],
          steps: [{ say: '哈哈哈，这机灵鬼跟麦穗酒馆里偷腊肉的小伶盗龙一个德性！', who: '棉婶', expr: 1 }],
        },
        {
          label: '（考据）蹲下细看：「背帆血管密集确能快速吸热开机，但这借热顺手烘零食的脑筋倒真灵光！」',
          heart: ['xiaoman', 20],
          steps: [{ say: '说得真准！它每天早晨晒饱太阳跑得比谁都欢实！', who: '棉婶', expr: 1 }],
        },
      ],
    },
    { call: 'ranch.pick_starter', with: { sp: 'spino' } },
  ],

  'ranch.starter.tapejara': [
    {
      if: { flag: 'got_starter' },
      then: [{ note: '空暖棚木栏里垫着干净干草，留给其他还没认主的小雏龙。' }, { end: true }],
    },
    { shake: 5 },
    { emote: 'me', icon: '!' },
    { note: '「嗖！」一道青绿影子从木栏顶擦风扑下来，小古神翼龙精准叼走你衣兜里露出一角的那半张退不了的旧车票，扑棱着绒翅落回木桩上，歪着脑袋要你挠下巴才肯松嘴！' },
    { say: '这小鬼精得很！专挑外乡旅人兜里最宝贝的小纸片叼，其实就图人家夸它头冠漂亮、顺手挠两下下巴！', who: '棉婶', expr: 1 },
    {
      prompt: '面对叼着车票耍赖的小家伙，你要怎么接招？',
      choices: [
        {
          label: '（暖心）挠挠它下巴：「车票归你当玩具，跟我混管饱！」',
          heart: ['mianshen', 20],
          steps: [
            { emote: 'me', icon: '\u2665' },
            { note: '小古神翼龙舒服得眯起眼睛，乖乖把半张旧车票吐回你掌心！' },
          ],
        },
        {
          label: '（吐槽）叉腰威胁：「再不松口今晚大锅炖加道翼龙翅根汤！」',
          heart: ['maisui', 15],
          steps: [
            { shake: 4 },
            { note: '小家伙吓得毛都炸成一团，赶紧「啪」地吐回车票缩回木桩后头偷瞄你！' },
          ],
        },
        {
          label: '（考据）掏笔记：「喙部角质鞘夹持力惊人，白垩纪滑翔高手！」',
          heart: ['xiaoman', 20],
          steps: [{ say: '哈哈哈，这小家伙还挺受用你的夸奖，头冠都翘高了半寸！', who: '棉婶', expr: 1 }],
        },
      ],
    },
    { call: 'ranch.pick_starter', with: { sp: 'tapejara' } },
  ],

  'ranch.pick_starter': [
    {
      if: { flag: 'got_starter' },
      then: [{ note: '空暖棚木栏里垫着干净干草，留给其他还没认主的小雏龙。' }, { end: true }],
    },
    {
      ask: '要选这只「$sp」做你的第一位边疆伙伴吗？',
      yes: [
        { dino: '$sp', level: 5 },
        { set: 'starter', to: '$sp' },
        { set: 'got_starter' },
        { emote: 'mianshen', icon: '\u2665' },
        { say: '这小家伙一眼就认准你啦！来，趁热乎劲儿跟栏前扑棱的野小蛙嘴龙过两招，熟悉一下「喘口气」和「扎稳硬顶」！', who: '棉婶', expr: 1 },
        { wild: 'anurognathus', level: 3, noLose: true },
        { set: 'first_bug' },
        { give: 'retro', n: 5 },
        { set: 'got_retro' },
        { give: 's_onion', n: 3 },
        { set: 'd_home' },
        { say: '好了！镇西是黑土菜地与绿洲鱼塘，北面红瓦大酒馆下去能找麦穗九筒，西北出西河湾、北上后山汤泉、东出正门就是红砂牧道！', who: '棉婶', expr: 1 },
      ],
      no: [{ note: '再去旁边两格栏边瞧瞧别只小家伙吧。' }],
    },
  ],

  'ranch.exit_check': [
    {
      if: { not: { flag: 'got_starter' } },
      then: [
        { emote: 'mianshen', icon: '!' },
        { say: '外头红砂风大，空手可不准乱跑！先在东厢暖棚或镇东南角牧场围栏挑定一只幼龙伙伴再走！', who: '棉婶', expr: 2 },
        { walk: 'me', path: ['up'] },
      ],
    },
  ],

  'tower.rest': [
    { act: 'healParty' },
    { note: '舒舒服服睡了一觉，全队伙伴精力与体力回满了，出货箱的银元也一并清点落袋！' },
  ],

  'lobby.board': [{ act: 'helpBoard' }],
  'lobby.calendar': [{ act: 'calendar' }],

  'b1.maisui': [
    {
      if: { all: [{ flag: 'got_starter' }, { not: { flag: 'mys_chili_done' } }] },
      then: [
        {
          prompt: '麦穗手里晃着大铁勺，身后酒桌旁围着几个脸红脖子粗的汉子正嚷嚷着开赌局：',
          choices: [
            {
              label: '【奇案】凑过去围观「老银矿酒馆魔鬼椒赌局」',
              steps: [{ call: 'mystery.chili' }],
            },
            {
              label: '点热汤或聊聊灶台闲话',
              steps: [
                { say: '想喝热辣大锅炖或者卖地里收的鲜菜，对着灶台窗口喊一声就行。自己种的菜比铺子进货鲜三倍！', who: '麦穗', expr: 1 },
              ],
            },
          ],
        },
        { end: true },
      ],
    },
    { say: '想吃热辣大锅炖还是卖自己地里种的菜，对着灶台窗口喊一声就行。', who: '麦穗', expr: 1 },
  ],
  'b1.xiaoman': [
    { say: '我帮表姐看着草本茶摊呢！你要不要喝碗热薄荷茶，顺带帮我翻翻新抄的《边疆龙谱》？', who: '小满', expr: 1 },
  ],
  'b1.jiutong': [
    {
      if: { all: [{ flag: 'got_starter' }, { not: { flag: 'mys_chili_done' } }] },
      then: [
        {
          prompt: '九筒正把一枚亮闪闪的琥珀压在桌角，冲你挤眉弄眼：',
          choices: [
            {
              label: '【奇案】打听桌上那场「魔鬼椒赌局」',
              steps: [{ call: 'mystery.chili' }],
            },
            {
              label: '看看杂货摊或聊聊牌桌近况',
              steps: [
                { say: '杂货窗口就在边上，菜籽跟套索货足得很！逢周六我还会悄悄给你留点好折扣。', who: '九筒', expr: 1 },
              ],
            },
          ],
        },
        { end: true },
      ],
    },
    { say: '杂货窗口就在边上，种菜种子跟套索货足得很，做买卖我九筒讲究手腕干净！', who: '九筒', expr: 1 },
  ],
  'b1.mart': [{ act: 'openShop', shop: 'mart' }],
};
