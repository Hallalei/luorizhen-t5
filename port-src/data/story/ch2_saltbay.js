// 第二章：白盐湾断轨老街、白垩浅海滩、巨骨帆布大帐与呼啸风洞湾（白砚）

export const CH2_STORY = {
  'hk.stop': [
    { ask: '要搭落日镇支线列车返回落日镇站台吗？', yes: [{ warp: ['route1', 35, 20, 'left'] }] },
  ],

  'hk.shell': [
    {
      if: { flag: 'hk_shell' },
      then: [{ note: '潮水退尽的白盐沙滩上留着一串南翼龙浅浅爪印，海水泛着清凉咸味。' }, { end: true }],
    },
    { set: 'hk_shell' },
    { give: 'hk_shell', n: 1 },
    { emote: 'me', icon: '!' },
    { note: '在白垩浅海滩拾起了一枚完好旋纹的白盐古螺壳！白砚那家伙嘴上嫌吵，见着真标本保准眼睛发亮。' },
  ],

  'hk.spino_sight': [
    {
      if: { flag: 'sz_spino_seen' },
      then: [
        {
          if: { badges: 5 },
          then: [
            { shake: 6 },
            { emote: 'me', icon: '!' },
            { say: '五枚星章全齐啦！看礁盘外头——那头涉水巨型棘龙正冲着咱们仰颈长啸呢，比站台煤水塔还壮观！', who: '惊涛渔人', expr: 1 },
            { wild: 'spino', level: 22, noLose: true },
          ],
          else: [{ say: '等攒齐五枚星章再来白垩浅海吧，那头古老水岸巨兽只认够格的驯龙客！', who: '惊涛渔人', expr: 0 }],
        },
        { end: true },
      ],
    },
    { set: 'sz_spino_seen' },
    { shake: 5 },
    { emote: 'me', icon: '!' },
    { note: '海雾散开一瞬，一道高达两丈的暗金背帆划破白垩浅海浪花，旋即潜入深水礁盘，激起半天白沫！' },
    { say: '瞧见没！连铁轨施工队当年架桥都吓退三分的传奇涉水巨棘龙，只认集齐五枚星章的好手，等够格了记得折返白盐浅海！', who: '惊涛渔人', expr: 1 },
  ],

  'hk.host': [
    {
      if: { flag: 'hk_full' },
      then: [{ say: '白盐边疆六信物集齐了！北门呼啸风洞湾已经为你敞开，去会会那位外冷内热的白砚老师吧。', who: '集会司仪', expr: 1 }, { end: true }],
    },
    { say: '欢迎来到巨骨帆布大帐！外头铁轨商人和骨笛渔夫吵得屋顶都要掀翻啦——先去帮护卫安抚惊动的龙群，再牵你的伙伴上中心展示台亮个相吧！', who: '集会司仪', expr: 0 },
  ],

  'hk.demo': [
    {
      if: { flag: 'tr_hk_demo' },
      then: [{ say: '惊群已经彻底安抚下来了，大伙正商量着怎么让车队绕开翼龙巢崖！', who: '商队护卫', expr: 1 }, { end: true }],
    },
    { fight: 'hk_demo', lose: [{ end: true }] },
    { set: 'hk_72' },
    { say: '漂亮！大伙儿心服口服啦，快去中心展示台签完名就能进北门呼啸风洞湾！', who: '商队护卫', expr: 1 },
  ],

  'hk.mine': [
    {
      if: { flag: 'hk_full' },
      then: [{ note: '展示台木牌上刻着你与伙伴的名字——白盐湾各路驯龙客都记住这支温和守序的小队了。' }, { end: true }],
    },
    { set: 'hk_full' },
    { emote: 'me', icon: '\u2665' },
    { note: '你的恐龙稳稳站在中心展示台上昂首长鸣，连一旁吵个不停的铁轨商人与守滩渔夫都停嘴鼓掌！' },
    {
      prompt: '大帐里掌声和哨声响成一片，白盐湾的伙伴们正瞧着你呢：',
      choices: [
        {
          label: '（暖心）「让渔船走浅滩、货车绕崖背，大海和铁道本就不需要谁赶走谁！」',
          heart: ['baiyan', 20],
          steps: [{ say: '好句子！呼啸风洞湾的守卫已经放行了，白砚老师在里头等你多时啦！', who: '集会司仪', expr: 1 }],
        },
        {
          label: '（吐槽）「感谢各位捧场，顺带给落日镇麦穗的红辣炖肉做个口头广告！」',
          heart: ['maisui', 15],
          steps: [{ say: '哈哈哈，连白盐摊的海贝汤老板都想跟你打听配方了！快进北门吧！', who: '集会司仪', expr: 1 }],
        },
        {
          label: '（考据）「潮汐风向决定了翼龙筑巢高度，避开热风上升带即可双赢！」',
          heart: ['xiaoman', 20],
          steps: [{ say: '真行家！白砚老师最欣赏这种拿实据说话的人，快请进风洞湾！', who: '集会司仪', expr: 1 }],
        },
      ],
    },
  ],

  'hk.door': [
    { say: '北面是白砚老师守着的呼啸风洞湾。先去大帐中心展示台亮个相集齐信物，再来向他讨教吧！', who: '风洞守卫', expr: 0 },
  ],

  'hk.mc': [
    { say: '南翼龙用细齿长喙筛盐虾，翼膜又最忌狂风乱沙——看清习性再下风洞湾，免得在白砚面前吃瘪！', who: '风筝老匠', expr: 1 },
  ],

  'hkg.tutor': [
    {
      if: { badge: 'signal' },
      then: [{ say: '风声听顺了？千层峡那边风更急、路更险，多备点苏铁醒神果保重。', who: '观风向导', expr: 1 }, { end: true }],
    },
    {
      if: { not: { flag: 'met_hktutor' } },
      then: [
        { say: '风洞湾回音极重，挨打时有三成概率耳石震荡陷入「惊厥」！多带苏铁醒神果，顺便学一手收翼稳身卸力。', who: '观风向导', expr: 0 },
        { set: 'met_hktutor' },
      ],
    },
    { teach: 'wing_duck', ok: [{ say: '记住收翼避风能一边硬挡一边省回元气！', who: '观风向导', expr: 1 }] },
  ],

  'hkg.boss': [
    { if: { flag: 'tr_hkgboss' }, then: [{ say: '千层峡口矿车通行令拿稳了，替我向落日镇的小满带个好，我很快也收拾画夹回去。', who: '白砚', expr: 1 }, { end: true }] },
    { if: { not: { test: 'can:gym' } }, then: [{ say: '精力槽都见底了还硬撑？先回断轨老街喝碗白盐海贝汤回满精力再战吧。', who: '白砚', expr: 0 }, { end: true }] },
    { fight: 'hkgboss', gym: true, lose: [{ end: true }] },
    { emote: 'baiyan', icon: '!' },
    { say: '……在狂风回音里竟还能精准算准翼膜换气空档。小满那丫头在信里果然没有半句虚夸。', who: '白砚', expr: 1 },
    { badge: 'signal' },
    { act: 'evolveCheck' },
    { set: 'trip_rift' },
    { set: 'ch2_done' },
    { fade: 'out', t: 250 },
    { note: '—— 第二章 · 白盐断轨湾 完 ——' },
    { note: '拿到了深入千层峡口的装甲矿车通行令！回落日镇站台东端即可直发第四圈千层峡。' },
    { fade: 'in', t: 250 },
    { act: 'saveNow' },
  ],
};
