// 第一章：红砂牧道、断塔惊雷谷（老灯）、白骨旱溪、红岩套龙坪（石头）与秋收驯龙祭

const bossFlow = (tid, badgeId, doneSteps, extra = []) => [
  { if: { flag: 'tr_' + tid }, then: [...doneSteps, { end: true }] },
  { if: { not: { test: 'can:gym' } }, then: [{ say: '眼下精力太虚了，先回镇上老矿井灶台喝顿热汤歇口气，再来挑擂台吧。' }, { end: true }] },
  { fight: tid, gym: true, lose: [{ end: true }] },
  { badge: badgeId },
  { act: 'evolveCheck' },
  ...extra,
];

export const CH1_STORY = {
  'wild1.tutor': [
    { emote: 'me', icon: '?' },
    { say: '红砂坡草丛常窜出小棘龙、小副栉龙和蛙嘴龙。可别一上来就拿麻绳套索抽满血野龙——那叫给它添跳绳玩！', who: '采药向导', expr: 1 },
    {
      prompt: '向导晃了晃手里两捆干草和一根麻绳，笑嘻嘻考你：',
      choices: [
        {
          label: '（暖心）「先交手让它们泄掉火气，再慢慢甩套索邀约同行！」',
          heart: ['mianshen', 15],
          steps: [{ say: '说进心坎里啦！心里踏实才肯跟你回家嘛！', who: '采药向导', expr: 1 }],
        },
        {
          label: '（吐槽）「要不直接拿麦穗的红辣炖肉香晕它省事？」',
          heart: ['maisui', 15],
          steps: [{ say: '哈哈哈，那只贪吃的小棘龙没准真吃这一套！', who: '采药向导', expr: 1 }],
        },
        {
          label: '（考据）「把体力压低再套索，配合静电绒毛克制重甲龙，成功率翻倍！」',
          heart: ['xiaoman', 15],
          steps: [{ say: '哎哟，行家！那正好学一招静电绒毛！', who: '采药向导', expr: 1 }],
        },
      ],
    },
    { teach: 'static_feather', ok: [{ say: '妥了！记住静电绒毛能克制硬壳甲龙和巨颈龙！', who: '采药向导', expr: 1 }] },
  ],

  'gym1.guide': [
    {
      if: { badge: 'net' },
      then: [{ say: '惊雷谷的雷声再响也吓不住你了！老灯伯伯看你的眼神难得带了笑呢，往东南去白骨旱溪吧。', who: '听风弟子', expr: 1 }, { end: true }],
    },
    {
      if: { not: { flag: 'met_guide1' } },
      then: [
        { shake: 5 },
        { say: '听见头顶咔嚓炸响没？这谷里刮着卡尼期雷暴泽的气压乱流，伙伴出招有三成可能受惊打偏！', who: '听风弟子', expr: 2 },
        { say: '骨笛派讲究顺天听风，铁轨派老拿避雷针硬顶——其实只要让伙伴学一手「闭膜定神」，雷光一落立刻闭眼稳神就行！', who: '听风弟子', expr: 0 },
        { set: 'met_guide1' },
      ],
    },
    { teach: 'membrane_seal', ok: [{ say: '妥了！对着雷暴使出闭膜定神，叫老灯师父刮目相看！', who: '听风弟子', expr: 1 }] },
  ],

  'gym1.boss': bossFlow(
    'gym1boss',
    'net',
    [{ say: '卡尼期雷声都吓不住你，去白骨旱溪见识更大的世面吧。见到老姜那死脑筋，顺嘴替我提醒他别喝隔夜冷黑咖。', who: '老灯', expr: 0 }],
    [
      { emote: 'laodeng', icon: '!' },
      { say: '……居然懂得闭眼听风、不与雷云硬顶。比起那帮只知敲铁皮的蛮汉，你稳当得多。', who: '老灯', expr: 1 },
      { set: 'd_energy' },
      { note: '拿到第一枚惊雷星章！从今儿起出门采药、钓鱼、打擂台要留意每天体力开销，累了就喝麦穗热汤或回床上歇宿。' },
    ]
  ),

  'route2.arch_helper': [
    {
      if: { test: 'archTodo' },
      then: [
        { say: '队里还有伙伴没定下「荒野散牧」还是「牧栏精饲」养法呢——一边像阿拓那样野跑放风，一边像棉婶那样精喂稳防，趁这会儿定下来吧！', who: '游方驯手', expr: 1 },
        { act: 'archTodo' },
        { end: true },
      ],
    },
    { say: '白骨旱溪草丛藏着板龙、阿玛加龙和掘奔龙；前头铁轨派测绘桩跟骨笛派警戒绳缠在一块儿了，进去红岩套龙坪小心石头那倔脾气！', who: '游方驯手', expr: 0 },
  ],

  'gym2.guide': [
    {
      if: { badge: 'short' },
      then: [{ say: '石头总算明白硬勒死扣行不通了，多亏你堂堂正正赢下他。那小子其实偷偷把你夸上天咯！', who: '套索老汉', expr: 1 }, { end: true }],
    },
    { say: '红岩坪地面全是被莫里森沥青潭浸软的黑泥巴，每回合末会黏住你一招两回合！', who: '套索老汉', expr: 2 },
    { say: '石头非学什么铁血硬扛，其实只要提前让伙伴「裹泥滑脱」，沾上滑溜泥壳印记，套索跟泥潭都缠不住脚！', who: '套索老汉', expr: 1 },
    { teach: 'mud_coat', ok: [{ say: '成了！裹着泥壳上去把石头的套索死结掀翻！', who: '套索老汉', expr: 1 }] },
  ],

  'gym2.boss': bossFlow(
    'gym2boss',
    'short',
    [{ say: '……别拿那种眼神瞅我！多谢你帮我顺通龙群脾气，白盐湾车票老姜会替你批——顺便，回去帮我瞅瞅俺娘腰疼好些没！', who: '石头', expr: 3 }],
    [
      { shake: 5 },
      { emote: 'shitou', icon: '!' },
      { say: '可恶……套索怎么一滑就松了！我、我明明按铁轨书上写的扣法拉得紧绷绷的……', who: '石头', expr: 2 },
      {
        prompt: '红帽少年蹲在地上直抓草帽，肿头龙拿大脑门悄悄蹭他后背——你怎么安慰他？',
        choices: [
          {
            label: '（暖心）「套索用来接应不是用来勒疼伙伴的，咱俩一起把外圈训练坪打理好！」',
            heart: ['shitou', 20],
            steps: [{ say: '……哼，别跟俺娘说我输惨了就行。算我服你这个朋友！', who: '石头', expr: 3 }],
          },
          {
            label: '（吐槽）「连你家肿头龙都快嫌你套索勒脖子热，赶紧解开给人家喘口气吧！」',
            heart: ['mianshen', 15],
            steps: [{ say: '喂！哪有嫌弃我……行吧，以后改用口哨吹步点总行了吧！', who: '石头', expr: 2 }],
          },
          {
            label: '（考据）「肿头龙实心顶骨耐撞但散热慢，正午暴晒还死绑着肯定掉体力！」',
            heart: ['xiaoman', 20],
            steps: [{ say: '……怪不得刚才总喘粗气。小满那丫头也在笔记里写过这个吗？回头借我瞅两眼！', who: '石头', expr: 1 }],
          },
        ],
      },
      { call: 'ch1.end' },
    ]
  ),

  'ch1.end': [
    { if: { flag: 'ch1_done' }, then: [{ end: true }] },
    { set: 'ch1_done' },
    { set: 'od_done' },
    { set: 'trip_saltbay' },
    { fade: 'out', t: 300 },
    { note: '—— 第一章 · 风沙红砂道 完 ——' },
    { say: '前两枚星章都拿稳啦！老夫已经给你签发了白盐湾支线列车通行证。随时去落日镇火车月台东端乘车去海湾见见世面吧！', who: '老姜', expr: 1 },
    { fade: 'in', t: 250 },
    { act: 'saveNow' },
  ],
};
