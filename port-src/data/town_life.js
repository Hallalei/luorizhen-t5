export const BUNDLES = [
  {
    id: 'net',
    name: '东门驿道修缮包',
    gives: '镇内短途马车开通',
    done: '东门外传来响亮的马铃声。短途驿车修通了，站前广场能乘车往返。',
    needs: [
      ['结交 2 种巨颈龙族伙伴', 'caughtLine:longneck', 2],
      ['赢得惊雷星章', 'badge:net', 1],
    ],
  },
  {
    id: 'pal',
    name: '酒馆大灶台修缮包',
    gives: '麦穗「西部大锅炖」开锅',
    done: '麦穗托人捎话：大铜锅修妥当了，往后来老矿井灶台正经吃一顿多回 2 格体力！',
    needs: [
      ['与 5 位镇民熟到「熟人」', 'friends:2', 5],
      ['送礼合过 5 回心意', 'log:gr', 5],
    ],
  },
  {
    id: 'fish',
    name: '绿洲老柳垂钓台包',
    gives: '池塘边多一张实木躺椅',
    done: '绿洲老柳树下支起一张结实的实木躺椅。每天都能躺着歇口气白回体力。',
    needs: [
      ['四季各在绿洲钓上 2 种河鲜', 'four:fs:fish', 8],
    ],
  },
  {
    id: 'farm',
    name: '黑土灌溉渠扩垦包',
    gives: '牧场菜地扩到 12 格',
    done: '棉婶带着石头把西渠边的红砂硬土翻松了。你的牧场菜地扩成整整 12 格！',
    needs: [
      ['四季各亲手种收 2 种作物', 'four:cs', 8],
    ],
    give: { plots: 12 },
  },
  {
    id: 'night',
    name: '马厩守夜油灯包',
    gives: '获赠一张行军折叠床',
    done: '老姜让人把一张行军折叠床架进你屋角。往后荒原透支了，次日缓得快一半！',
    needs: [
      ['夜巡安抚 3 次裂隙惊群', 'alarm', 3],
      ['深夜喝过 1 碗守夜热汤', 'log:nn', 1],
    ],
    give: { gear: 'bed' },
  },
  {
    id: 'show',
    name: '驯龙共鸣石碑包',
    gives: '2000 银元赏金与「百龙护镇」铜匾',
    done: '你的三只亚成体恐龙在镇公所中庭亮了相。墙上挂起「百龙护镇」铜匾，老姜还批了 2000 银元拓荒赏金！',
    needs: [
      ['将 3 只恐龙养到亚成体', 'form:1', 3],
    ],
    give: { money: 2000, keep: 'show' },
    after: '镇公所批下来的 2000 银元已经拨进你的钱袋。',
  },
];

export const FESTS = [
  { id: 'hunt', name: '破壳寻蛋日', at: [3, 14], note: '牧场草丛与镇道石头缝里藏着彩壳化石，限时找齐。' },
  { id: 'outing', name: '百草春牧会', at: [5, 16], note: '带上自种的鲜菜和草籽，邀一位熟人去绿洲草坪野餐。' },
  { id: 'pot', name: '大锅炖汤节', at: [7, 17], note: '夏夜篝火旁每人往麦穗的大铜锅投一样食材，共尝一锅鲜汤。' },
  { id: 'lights', name: '星夜翼龙灯节', at: [8, 28], note: '傍晚河湾点起浮水纸灯，送古神翼龙与夜间翼龙乘晚风归巢。' },
  { id: 'expo', name: '边疆驯龙丰收祭', at: [9, 25], note: '把最得意的 3 只进化恐龙牵上镇公所中庭展示台。' },
  { id: 'debug', name: '旧骨灰节', at: [10, 30], note: '老灯点亮一排白骨灯笼，在雾气里讲述三纪元远古传说。' },
  { id: 'fishing', name: '冰鳞冬钓赛', at: [12, 5], live: true, note: '三天里在绿洲冰水旁比拼钓上的河鲜条数，到河岸找老姜记名。' },
  { id: 'market', name: '雪夜篝火市集', at: [12, 12], live: true, note: '傍晚以后南街摆开红白篷布摊，卖反季菜籽与纪念小灯笼。' },
  { id: 'gala', name: '守岁交换礼', at: [1, 15], live: true, note: '去镇公所找小满抽签，悄悄给抽到的老熟人备一份礼物。' },
];

export const FEST = {
  days: 3,
  echo: 10,
  fishing: {
    tiers: [
      { n: 3, money: 300 },
      { n: 8, money: 600, keep: 'fishing' },
      { n: 15, item: ['s_coffee', 1] },
    ],
  },
  market: {
    slots: ['dusk', 'night'],
    stall: [
      ['w_plum', 120],
      ['berry', 480],
      ['s_coffee', 420],
      ['espresso', 500],
      ['reboot', 220],
    ],
    lamp: { price: 300, keep: 'market' },
  },
  gala: {
    desk: 'xiaoman',
    keep: 'gala',
    good: 1,
    gift: ['espresso', 2],
    plain: ['coffee', 2],
  },
};

export const HELP_BOARD = [
  { from: 'maisui', want: 'onion', n: 2, pay: 260, text: '灶台锅里正缺两把新鲜小葱，谁地里拨得出匀我两根？', thanks: '正赶上开锅下汤！没有葱花提香，这碗炖肉算白熬了。' },
  { from: 'maisui', want: 'chili', n: 2, pay: 520, text: '这阵夜里湿冷，想熬一锅红辣炖肉驱寒，谁有红辣椒？', thanks: '红亮辣足！今晚给你多盛两块大骨头。' },
  { from: 'jiutong', want: 'bean_roast', n: 1, pay: 140, text: '牌桌上摸牌手痒嘴干，谁顺道去灶台捎一包焦香烤豆子？', thanks: '谢啦！边咬豆子边算牌才带劲，欠麦穗的那笔回头我一起结。' },
  { from: 'atuo', want: 'hard_biscuit', n: 1, pay: 130, text: '天没亮就得骑马跑红砂牧道，帮我带一块耐嚼全麦饼垫肚子！', thanks: '够硬实，揣兜里跑三百里都不会碎！' },
  { from: 'mianshen', want: 'pumpkin', n: 1, pay: 460, text: '幼龙棚里几只小家伙添了副食，求一只大南瓜蒸软了喂它们。', thanks: '金黄香甜，小副栉龙刚才闻着味就凑过来了！' },
  { from: 'mianshen', want: 'f_shrimp', n: 2, pay: 260, text: '刚破壳的小棘龙挑嘴得很，谁去绿洲河湾捞两只鲜河虾？', thanks: '活蹦乱跳的！这下它肯乖乖张嘴吃食了。' },
  { from: 'shitou', want: 'stew_meat', n: 1, pay: 220, text: '红岩套龙坪练了一上午套索饿得发慌，谁帮捎一份红辣炖肉？', thanks: '够辣够实在！别跟俺娘说我今天没赶上饭点。' },
  { from: 'laojiang', want: 'black_coffee', n: 1, pay: 200, text: '东门值夜走不开身，哪位顺手在站前车上带杯手磨黑咖啡？', thanks: '苦得正好提神。今晚巡夜我多替你瞅一眼镇西的菜地。' },
  { from: 'xiaoman', want: 'sunflower', n: 1, pay: 280, text: '画《边疆龙谱》颜料泛黄，想要一朵新鲜向日葵对对阳光的色儿。', thanks: '亮堂堂的！这下龙谱封面的花边终于能调准色了！' },
  { from: 'laodeng', want: 'w_ginkgo', n: 1, pay: 160, text: '三叠纪岩层笔记缺一枚压平的蕨叶标本，谁在荒原捡着了？', thanks: '叶脉完整。这种羊齿印记，两亿年前就在这片山谷长着。' },
  { from: 'chengtuo', want: 'salt_fish', n: 1, pay: 210, text: '守在断轨山口懒得进镇，谁帮带一条白盐烤咸鱼解解馋？', thanks: '咸香耐嚼！还是白盐湾吹海风晒出来的鱼有魂。' },
  { from: 'tiegui', want: 'ice_coffee', n: 1, pay: 240, text: '三叠熔岩窑热得跟炉子似的，急需一杯双份冰黑咖压压火气！', thanks: '痛快！图纸上的高架桥墩标号总算没看花眼。' },
  { from: 'cangwei', want: 'cycad_fruit', n: 1, pay: 220, text: '陨石坑崖壁上风大，帮这边的老阿玛加龙捎一颗干苏铁果。', thanks: '山里的果子合它胃口。看在龙群的份上，谢你这一趟。' },
  { from: 'baiyan', relay: 'xiaoman', pay: 240, text: '有批改好批注的《边疆龙谱》手稿，谁回落日镇顺道捎给站台的小满？', thanks: '送到她手里了？告诉她笔触稳得很，别总艳羡东边城里的画报。', got: '白砚老师亲手批过的草稿！连边角海潮图都画得这么细！' },
  { from: 'laojiang', relay: 'mianshen', pay: 200, text: '镇公所有份修缮栅栏的木料单据要给牧场棉婶过目，谁帮忙跑一趟？', thanks: '签回来了？稳妥。东厢棚顶昨晚我也叫人顺便钉牢了。', got: '老姜那倔脾气，修棚顶还非得走文书单子……替我谢谢他。' },
];

export const HELP = HELP_BOARD;

export const KEEPS = {
  fishing: { name: '冰鳞冬钓银鱼章', color: '#48a8f0' },
  market: { name: '雪夜篝火小灯笼', color: '#f0803a' },
  gala: { name: '守岁交换木筹', color: '#e84838' },
  show: { name: '「百龙护镇」铜匾', color: '#f0c030' },
  line: { name: '拓荒开拓者纪念碑铭牌', color: '#58e088' },
  openday: { name: '秋收驯龙祭印章卡', color: '#e0703a' },
  hk_badge: { name: '白盐边疆六信物铜牌', color: '#2a9ab0' },
  sz_badge: { name: '千层峡五纪元拓片章', color: '#f0803a' },
};
