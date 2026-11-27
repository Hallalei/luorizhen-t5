// 第三圈：边外狂野白盐湾（4 张地图：断轨老街 hk_street、白垩浅海滩 hk_beach、巨骨帆布大帐 hk_hall、呼啸风洞湾 hk_gym）
import { ENCOUNTERS } from '../dinos/species_wild.js';
import { defineMap } from './schema.js';

export const hk_street = defineMap({
  id: 'hk_street',
  name: '白盐湾 · 断轨老街',
  biome: 'harbor',
  borderBiome: 'ocean',
  bg: 'beach',
  music: 'town',
  void: '#3a2e24',
  // 30 列 × 10 行
  rows: [
    'CCCCCCCC####CCCCCCCCCCCCCCCCCC', // 0
    'IIIIIIII####IIIIIIIIIIIIEIIIII', // 1  (24,1) 进巨骨帆布大帐 hk_hall
    'OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO', // 2
    'OlOOOOOOOOOOOOOlOOOOOOOOOOOlOO', // 3
    'OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO', // 4
    'OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO', // 5  东出口 x=29 往白垩浅海滩 hk_beach
    'OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO', // 6
    'OlOOOOOOOOOOOOOlOOOOOOOOOOOlOO', // 7
    'IIIIIIIIIIIIIIIIIIIIIIIIIIIIII', // 8
    'CCCCCCCCCCCCCCCCCCCCCCCCCCCCCC', // 9
  ],
  edges: {
    right: { to: 'hk_beach', x: 1, y: 6 },
  },
  warps: [
    { x: 24, y: 1, to: 'hk_hall', tx: 10, ty: 11, dir: 'up' },
  ],
  doors: [
    { x: 29, y: 5, to: 'hk_beach', tx: 1, ty: 6, dir: 'right' },
    { x: 29, y: 6, to: 'hk_beach', tx: 1, ty: 6, dir: 'right' },
  ],
  houses: [
    { look: 'qbl', x: 8, y: 0, shop: 'hk_qbl' },
  ],
  trees: [
    { x: 2, y: 4, kind: 'cycad' },
    { x: 26, y: 4, kind: 'cycad' },
  ],
  lights: [
    { x: 9, y: 2, kind: 'lamp', r: 42 },
    { x: 24, y: 2, kind: 'lamp', r: 42 },
  ],
  furnishings: [
    { x: 14, y: 2, kind: 'barrels' },
  ],
  npcs: [
    { id: 'hk_shopkeep', name: '熬汤老伯', look: 'sailor_a', x: 9, y: 2, dir: 'down', text: '白盐海风吹着湿冷，先喝一碗热滚滚的海贝汤再去浅海逛吧！' },
  ],
  objects: [
    { x: 10, y: 1, run: 'shop.window', args: { shop: 'hk_qbl' } },
    { x: 3, y: 2, run: 'hk.stop', block: true, text: '落日镇支线列车站牌：按确认乘车返回落日镇站台。' },
    { x: 25, y: 1, text: '巨骨帆布大帐入口：白盐湾各路驯龙客正聚在里头议事。' },
    { x: 18, y: 1, text: '生锈的断轨铁桩：铁轨修进这片盐沼便因岩层叠压停工了。' },
  ],
  triggers: [],
});

export const hk_beach = defineMap({
  id: 'hk_beach',
  name: '白垩浅海滩 · 翼龙风崖',
  biome: 'beach',
  borderBiome: 'ocean',
  bg: 'beach',
  music: 'town',
  void: '#2a6a98',
  // 32 列 × 14 行（月牙弧形白盐海滩 + 伸入蔚蓝海浪的木栈桥码头）
  rows: [
    ';;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;', // 0
    ';aaaaaaauuuuuuaaaaaaaaauuuuuuaa;', // 1
    ';aaaaaaauuuuuuaaaa;aaaauuuuuuaa;', // 2
    ';aaa;aaauuuuuuaaaaaaaaauuuuuuaa;', // 3
    ';aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa;', // 4
    'aaaaaaaaaaaaaaaauuuuuuaaaaaaaaa;', // 5
    'aaaaaaaaaaaaaaaauuuuuuaaaa;aaaa;', // 6  西出口 x=0 回 hk_street (28,5)
    'aaaaaaaaaaaaaaaauuuuuuaaaaaaaaa;', // 7
    ';aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa;', // 8
    ';aaaaaaaaaaaaaaaaaaaaaaaaaa~~aa;', // 9
    ';~aaaaaaaaaaaaaaaaaaaaaaa~~~~~~;', // 10 (24,10) 白盐古螺壳
    '~~~~aaaaaaaaaa==aaaaaaaaa~~~~~~~', // 11 月牙弧形海湾 + 海桩木栈桥 (14..15,11..13)
    '~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~', // 12
    '~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~', // 13
  ],
  edges: {
    left: { to: 'hk_street', x: 28, y: 5 },
  },
  doors: [
    { x: 0, y: 6, to: 'hk_street', tx: 28, ty: 5, dir: 'left' },
  ],
  bridges: [
    { x: 14, y: 11, w: 2, h: 3, dir: 'v' },
  ],
  trees: [
    { x: 4, y: 4, kind: 'cycad' },
    { x: 28, y: 4, kind: 'cycad' },
  ],
  lights: [
    { x: 13, y: 10, kind: 'lamp', r: 38 },
    { x: 16, y: 10, kind: 'lamp', r: 38 },
  ],
  encounters: ENCOUNTERS.hk_beach,
  npcs: [
    { id: 'hk_b1', look: 'sailor_a', x: 9, y: 6, dir: 'left', trainer: 'hk_b1', sight: 3 },
    { id: 'hk_b2', look: 'sailor_b', x: 19, y: 8, dir: 'down', trainer: 'hk_b2', sight: 3 },
    { id: 'hk_b3', look: 'sailor_c', x: 26, y: 5, dir: 'left', trainer: 'hk_b3', sight: 3 },
    { id: 'hk_spino_watch', name: '惊涛渔人', look: 'sailor_a', x: 14, y: 10, dir: 'down', talk: 'hk.spino_sight' },
  ],
  objects: [
    { x: 24, y: 10, run: 'hk.shell', text: '一枚躺在盐沙上的白盐古螺壳！' },
    { x: 5, y: 10, text: '浅海礁盘外隐约露出庞大脊背——棘龙常在潮落时涉水捕鱼。' },
  ],
  triggers: [],
});

export const hk_hall = defineMap({
  id: 'hk_hall',
  name: '巨骨帆布大帐 · 白盐边疆会场',
  biome: 'hall',
  borderBiome: 'interior',
  bg: 'stage',
  music: 'town',
  void: '#1c1824',
  // 22 列 × 13 行
  floorStyle: 'stone',
  northWall: 'stone',
  rows: [
    'WWWWWWWWWWWWWWWWWWWWWW', // 0
    'wwwwiiiiwwEwwiiiiwwwww', // 1  (10,1) 进第 3 擂台呼啸风洞湾 hk_gym
    'P....................P', // 2
    '......................', // 3
    '.....Dd........Dd.....', // 4
    '.....h..........h.....', // 5
    '......................', // 6
    '......................', // 7
    '......................', // 8
    '.....Dd........Dd.....', // 9
    '.....h..........h.....', // 10
    'P....................P', // 11
    'WWWWWWWWWW==WWWWWWWWWW', // 12 (10,12)(11,12) 回 hk_street
  ],
  warps: [
    { x: 10, y: 12, to: 'hk_street', tx: 24, ty: 2, dir: 'down' },
    { x: 11, y: 12, to: 'hk_street', tx: 24, ty: 2, dir: 'down' },
    { x: 10, y: 1, to: 'hk_gym', tx: 5, ty: 12, dir: 'up' },
  ],
  lights: [
    { x: 4, y: 2, kind: 'lamp', r: 44 },
    { x: 17, y: 2, kind: 'lamp', r: 44 },
    { x: 11, y: 7, kind: 'torch', r: 46 },
  ],
  furnishings: [
    { x: 4, y: 0, kind: 'window' },
    { x: 4, y: 2, kind: 'sunbeam' },
    { x: 16, y: 0, kind: 'window' },
    { x: 16, y: 2, kind: 'sunbeam' },
    { x: 1, y: 3, kind: 'specimen' },
    { x: 19, y: 3, kind: 'bookshelf' },
    { x: 2, y: 10, kind: 'plant' },
    { x: 19, y: 10, kind: 'plant' },
  ],
  npcs: [
    { id: 'hk_host', name: '集会司仪', look: 'scholar_a', x: 8, y: 10, dir: 'down', talk: 'hk.host' },
    { id: 'hk_demo', name: '商队护卫', look: 'worker_a', x: 4, y: 6, dir: 'right', talk: 'hk.demo' },
    { id: 'hk_door', name: '风洞守卫', look: 'scholar_b', x: 10, y: 2, dir: 'down', showIf: { not: { flag: 'hk_full' } }, talk: 'hk.door' },
    { id: 'hk_mc', name: '风筝老匠', look: 'scholar_c', x: 16, y: 5, dir: 'left', talk: 'hk.mc' },
  ],
  objects: [
    { x: 1, y: 4, block: true, text: '翼龙气囊标本展台：中空骨骼与薄翼膜靠热风升空。' },
    { x: 1, y: 7, block: true, text: '盐沼生态沙盘：记录着三纪元潮汐如何滋养白盐滩涂。' },
    { x: 20, y: 4, block: true, text: '铁轨与骨笛争执告示板：一边要架桥通运，一边要封滩保巢。' },
    { x: 11, y: 7, block: true, run: 'hk.mine', text: '边疆驯龙展示台：把你最信赖的伙伴牵上来亮相吧！' },
  ],
  triggers: [],
});

export const hk_gym = defineMap({
  id: 'hk_gym',
  name: '呼啸风洞湾 · 第 3 擂台',
  biome: 'gym_wind',
  borderBiome: 'ocean',
  bg: 'stage',
  music: 'gym',
  void: '#141c24',
  // 12 列 × 14 行
  rows: [
    'ppppiiiipppp', // 0
    'peeeeeeeeeep', // 1
    'peeeeeeeeeep', // 2  (5,2) 擂主白砚
    'pzzzzeezzzzp', // 3
    'peeeeeeeeeep', // 4
    'peeeeeeeeeep', // 5  (3,5) hkg_b
    'peeezzzzzzzp', // 6
    'peeeeeeeeeep', // 7
    'peeeeeeeeeep', // 8
    'pzzzzzzzeeep', // 9  (8,9) hkg_a
    'peeeeeeeeeep', // 10
    'peeeeeeeeeep', // 11
    'peeeeeeeeeep', // 12
    'ppppp==ppppp', // 13 (5,13)(6,13) 回 hk_hall
  ],
  warps: [
    { x: 5, y: 13, to: 'hk_hall', tx: 10, ty: 2, dir: 'down' },
    { x: 6, y: 13, to: 'hk_hall', tx: 10, ty: 2, dir: 'down' },
  ],
  lights: [
    { x: 2, y: 2, kind: 'lamp', r: 42 },
    { x: 9, y: 2, kind: 'lamp', r: 42 },
  ],
  furnishings: [
    { x: 4, y: 0, kind: 'fossil_wall' },
    { x: 8, y: 1, kind: 'specimen' },
  ],
  npcs: [
    { id: 'baiyan', x: 5, y: 2, dir: 'down', talk: 'hkg.boss' },
    { id: 'hkg_a', look: 'scholar_a', x: 8, y: 9, dir: 'left', trainer: 'hkg_a', sight: 4 },
    { id: 'hkg_b', look: 'scholar_b', x: 3, y: 5, dir: 'right', trainer: 'hkg_b', sight: 4 },
    { id: 'hkg_c', look: 'scholar_c', x: 8, y: 4, dir: 'left', trainer: 'hkg_c', sight: 4 },
    { id: 'hk_tutor', name: '观风向导', look: 'scholar_a', x: 3, y: 11, dir: 'right', talk: 'hkg.tutor' },
  ],
  objects: [
    { x: 4, y: 0, text: '风洞湾回音岩壁：低频声浪能震晕耳石，带几颗苏铁醒神果有备无患。' },
  ],
  triggers: [],
});
