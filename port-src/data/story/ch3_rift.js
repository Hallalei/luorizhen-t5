// 第三章：千层峡口、巨蕨迷谷、三叠熔岩窑（铁桂）、白垩陨石坑（苍苇）与时空回音谷终局

export const CH3_STORY = {
  'sz.stop': [
    { ask: '要乘装甲矿车返回落日镇站台吗？', yes: [{ warp: ['route1', 35, 20, 'left'] }] },
  ],

  'sz.spot': [
    {
      if: { not: { flag: 'sz_spot' } },
      then: [
        { say: '千层峡里风干牛肉干和牛皮硬套索都是翻几座崖背扛进来的硬货，价钱贵但关键时刻真能保命。', who: '秤砣', expr: 0 },
        { set: 'sz_spot' },
      ],
    },
    { act: 'openShop', shop: 'sz_spot' },
  ],

  'sz.crest_nest': [
    {
      if: { flag: 'sz_crest_nest' },
      then: [{ note: '千层峡崖巢风声呜咽，那头传奇山东龙已经认你为伴随行了。' }, { end: true }],
    },
    {
      if: { not: { badges: 5 } },
      then: [{ note: '岩崖巢台上卧着一头山岭般的巨型山东龙——集齐五枚星章再来挑战吧。' }, { end: true }],
    },
    { shake: 6 },
    { ask: '崖巅的传奇古兽「山东龙」正俯视着你！要上前试炼收服吗？', yes: [
      { wild: 'shantungosaurus', level: 20, noLose: false },
      { set: 'sz_crest_nest' },
      { dino: 'shantungosaurus', level: 20 },
      { note: '传奇山东龙认可了你的气度，正式加入队伍！' },
    ] },
  ],

  'sz.labdoor': [
    { say: '白垩陨石坑是骨笛派重地，先赢下铁桂工长的「熔岩星章」证明你能扛住地火考验再进吧。', who: '护山守卫', expr: 0 },
  ],

  'sz.halldoor': [
    { say: '时空回音谷纪元共鸣坛尚未开启——请集齐「熔岩星章」与「陨坑星章」再来拍板终局！', who: '回音坛司祭', expr: 0 },
  ],

  'szm.tutor': [
    {
      if: { badge: 'mold' },
      then: [{ say: '铁桂工长画的新高架桥图比先前结实三倍呢！连她自己都夸你把热工帐算明白了。', who: '熔岩工匠', expr: 1 }, { end: true }],
    },
    {
      if: { not: { flag: 'met_szmtutor' } },
      then: [
        { say: '南洋杉胃石滩下回血招式要隔两回合才化开！急功近利硬撞只会吃大亏，带上耐热调息与多宠轮换最管用。', who: '熔岩工匠', expr: 0 },
        { set: 'met_szmtutor' },
      ],
    },
    { teach: 'gastrolith_rest', ok: [{ say: '胃石调息能顺带抖落骨刺伤势，进熔岩窑最实用！', who: '熔岩工匠', expr: 1 }] },
  ],

  'szm.boss': [
    { if: { flag: 'tr_szmboss' }, then: [{ say: '高架避让桥柱位定妥了，等苍苇那倔老头点头就开工！对了……阿拓那混账东西回镇里没？', who: '铁桂', expr: 1 }, { end: true }] },
    { if: { not: { test: 'can:gym' } }, then: [{ say: '喘成这样还敢进熔岩窑？先回前哨站喝碗热茶缓口气再来！', who: '铁桂', expr: 2 }, { end: true }] },
    { fight: 'szmboss', gym: true, lose: [{ end: true }] },
    { emote: 'tiegui', icon: '!' },
    { say: '……卡尺算得出桥墩承重，却算不出同伴替你挡住断梁的分量。老娘服了——直穿爆破图这就扔进炉膛烧成灰！', who: '铁桂', expr: 1 },
    { badge: 'mold' },
    { act: 'evolveCheck' },
  ],

  'szr.tutor': [
    {
      if: { badge: 'rel' },
      then: [{ say: '苍苇长老总算放下三十年封山执念了，祝你在时空回音谷调停圆满。', who: '守山弟子', expr: 1 }, { end: true }],
    },
    {
      if: { not: { flag: 'met_szrtutor' } },
      then: [
        { say: '暗色岩火山裂谷每回合都灼掉十六分之一体力！切忌贪慢磨耗，抢节奏速攻或善用换龙回气才是上策。', who: '守山弟子', expr: 0 },
        { set: 'met_szrtutor' },
      ],
    },
    { teach: 'ember_spit', ok: [{ say: '飞溅火星能烧净身上的刺伤，别贪长局拖延！', who: '守山弟子', expr: 1 }] },
  ],

  'szr.boss': [
    { if: { flag: 'tr_szrboss' }, then: [{ say: '去时空回音谷吧，三派的人都在等你拍下最后那块盟约石板。', who: '苍苇', expr: 1 }, { end: true }] },
    { if: { not: { test: 'can:gym' } }, then: [{ say: '气息散了莫硬闯，回前哨站歇好再上来。', who: '苍苇', expr: 0 }, { end: true }] },
    { fight: 'szrboss', gym: true, lose: [{ end: true }] },
    { emote: 'cangwei', icon: '!' },
    { say: '三十年前那帮人带进山谷的是铁钳与火药，而你带进来的……是肯倾听风声与脉搏的尊重。这枚陨坑星章交予你！', who: '苍苇', expr: 1 },
    { badge: 'rel' },
    { act: 'evolveCheck' },
  ],

  'sz.host': [
    { say: '欢迎来到时空回音谷！东西两侧石坛分别是铁轨派与骨笛派的巅峰试炼，中碑则见证高架避让盟约。', who: '谷口记事官', expr: 0 },
  ],

  'sz.titan_left': [
    { say: '西侧石坛考验的是对古荒狂烈兽王的顺应与硬抗——准备妥当就去触摸西侧石碑吧。', who: '铁桂', expr: 0 },
  ],

  'sz.titan_right': [
    { say: '东侧石坛唤来大地泰坦无畏巨龙——若能与其共鸣，古道与高架将同守此谷。', who: '苍苇', expr: 0 },
  ],

  'sz.altar_left': [
    {
      if: { flag: 'sz_titan_left' },
      then: [{ note: '西侧石坛清朗明亮，羽暴龙古王已经与你结下同行之约。' }, { end: true }],
    },
    { ask: '触摸西侧古荒石碑，迎接「铁轨派终局试炼 · 羽暴龙」吗？', yes: [
      { fight: 'sz_l1', gym: true, lose: [{ end: true }] },
      { set: 'sz_titan_left' },
      { dino: 'yutyrannus', level: 20 },
      { note: '传奇古兽「羽暴龙」伴你同行！（受星章数量锁制约：当前上限徽章数 × 4 级）' },
    ] },
  ],

  'sz.altar_right': [
    {
      if: { flag: 'sz_titan_right' },
      then: [{ note: '东侧石坛风声和鸣，无畏巨龙已经伴你同行。' }, { end: true }],
    },
    { ask: '触摸东侧共鸣石碑，迎接「骨笛派终局试炼 · 无畏巨龙」吗？', yes: [
      { fight: 'sz_l2', gym: true, lose: [{ end: true }] },
      { set: 'sz_titan_right' },
      { dino: 'dreadnoughtus', level: 20 },
      { note: '传奇古兽「无畏巨龙」伴你同行！' },
    ] },
  ],

  'sz.mine': [
    { say: '五纪元拓片石碑：三叠红砂、巨蕨古林、白垩盐海，如今在同一条高架铁路下各自安好。', who: '谷口记事官', expr: 1 },
  ],

  'sz.summit': [
    {
      if: { flag: 'ch3_done' },
      then: [{ say: '高架铁路已经稳稳架过龙群迁徙水道！远方黄金谷大荒原的驿路正等着日后再去踏探。', who: '老姜', expr: 1 }, { end: true }],
    },
    {
      if: { not: { all: [{ flag: 'sz_titan_left' }, { flag: 'sz_titan_right' }] } },
      then: [
        { say: '先把东西两座巅峰共鸣试炼石坛一并走完，大伙就当场敲定高架铁路避让盟约！', who: '老姜', expr: 0 },
        { end: true },
      ],
    },
    { call: 'ch3.end' },
  ],

  'ch3.end': [
    { if: { flag: 'ch3_done' }, then: [{ end: true }] },
    { set: 'ch3_done' },
    { set: 'trip_golden' },
    { emote: 'me', icon: '\u2665' },
    { note: '铁桂摊开高架桥图纸，苍苇放下骨笛，棉婶、石头、老姜、老灯、小满、阿拓、麦穗、九筒、秤砣与白砚全齐聚在时空回音谷前。' },
    {
      prompt: '两派终于坐到同一块大青石上拍板盟约，全镇的目光都望向你——',
      choices: [
        {
          label: '（暖心）「钢轨从高架飞过头顶，溪谷与龙群安稳走在桥下，今天咱们全员大团圆！」',
          heart: ['mianshen', 20],
          steps: [{ say: '说得好！今晚全镇下老矿井酒窖吃麦穗的头号庆功辣炖锅！', who: '老姜', expr: 1 }],
        },
        {
          label: '（吐槽）「既然桥都修妥了，九筒哥先把这半年欠麦穗的三坛烤豆子账结一下吧！」',
          heart: ['jiutong', 20],
          steps: [{ say: '咳咳咳……这种大喜日子怎么还翻旧账啊！麦穗姑奶奶别抄锅铲！', who: '九筒', expr: 2 }],
        },
        {
          label: '（考据）「高架跨距完美留出了三纪元叠层生态走廊——这是全边疆独一无二的共生样本！」',
          heart: ['baiyan', 20],
          steps: [{ say: '我与小满会把这天记进《边疆龙谱》终章！', who: '白砚', expr: 1 }],
        },
      ],
    },
    { say: '铁轨从高架桥墩上稳稳跨过溪谷，底下宽敞水道留给三纪元龙群自由迁徙——落日镇从今儿起真正连通四方！', who: '老姜', expr: 1 },
    { fade: 'out', t: 300 },
    { act: 'chapterCard', title: '第三章 · 高架与骨笛 完', lines: [
      '不必用铁链征服荒野，也不必用栅栏锁死远方。',
      '风沙叠层还在，火车汽笛准点响起，',
      '而落日镇的灯火、热汤和龙群的脚步声，会一直陪着你过好四季。',
    ] },
    { fade: 'in', t: 250 },
    { act: 'saveNow' },
  ],
};
