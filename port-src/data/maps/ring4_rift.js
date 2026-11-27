// 第四圈：叠层深渊千层峡（5 张地图：千层峡口 sz_street、巨蕨迷谷 sz_market、三叠熔岩窑 sz_mold、白垩陨石坑 sz_lab、时空回音谷 sz_hall）
import { ENCOUNTERS } from '../dinos/species_wild.js';
import { defineMap } from './schema.js';

export const sz_street = defineMap({
  id: 'sz_street',
  name: '千层峡口 · 断层前哨站',
  biome: 'rift',
  borderBiome: 'rift',
  bg: 'lawn',
  music: 'town',
  void: '#2a2420',
  // 32 列 × 11 行室外前哨站
  rows: [
    'WWWWWWWW####WWWWWWWWWWWWWWWWWWWW', // 0
    'GGGGGGGw####ww<<E<<<w>>E>>w[[E[[', // 1  (16,1)sz_market; (23,1)sz_mold; (29,1)sz_lab
    '00000000000000000000000000000000', // 2  (2,2) 传奇山东龙崖巢触发点
    '00000000000000000000000000000000', // 3
    '________________________________', // 4
    '________________________________', // 5
    '00000000000000000000000000000000', // 6
    '00000000000000000000000000000000', // 7
    '000$00000$00000000000000$0000$00', // 8
    'wwwwwwwwww]]]]]]E]]]]]]wwwwwwwww', // 9  (16,9) 进时空回音谷 sz_hall
    'WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW', // 10
  ],
  warps: [
    { x: 16, y: 1, to: 'sz_market', tx: 11, ty: 12, dir: 'up' },
    { x: 23, y: 1, to: 'sz_mold', tx: 5, ty: 12, dir: 'up' },
    { x: 29, y: 1, to: 'sz_lab', tx: 5, ty: 12, dir: 'up' },
    { x: 16, y: 9, to: 'sz_hall', tx: 10, ty: 11, dir: 'up' },
  ],
  houses: [
    { look: 'czf', x: 8, y: 0, shop: 'sz_czf' },
  ],
  trees: [
    { x: 3, y: 7, kind: 'pine' },
    { x: 27, y: 7, kind: 'cycad' },
  ],
  lights: [
    { x: 10, y: 2, kind: 'torch', r: 42 },
    { x: 16, y: 2, kind: 'lamp', r: 40 },
    { x: 23, y: 2, kind: 'torch', r: 40 },
  ],
  furnishings: [
    { x: 20, y: 6, kind: 'tent' },
    { x: 12, y: 6, kind: 'barrels' },
  ],
  npcs: [
    { id: 'sz_greet', name: '前哨巡山员', look: 'worker_a', x: 4, y: 3, dir: 'down', text: '三纪元岩层在千层峡叠成了一本书，左边山崖上盘着那头传奇山东龙！' },
    { id: 'sz_labdoor', name: '护山守卫', look: 'acolyte_a', x: 29, y: 2, dir: 'down', showIf: { not: { badge: 'mold' } }, talk: 'sz.labdoor' },
    { id: 'sz_halldoor', name: '回音坛司祭', look: 'acolyte_b', x: 16, y: 8, dir: 'up', showIf: { not: { badge: 'rel' } }, talk: 'sz.halldoor' },
  ],
  objects: [
    { x: 10, y: 1, run: 'shop.window', args: { shop: 'sz_czf' } },
    { x: 6, y: 2, run: 'sz.stop', block: true, text: '装甲矿车停靠站牌：按确认乘车返回落日镇站台。' },
    { x: 2, y: 2, run: 'sz.crest_nest', block: true, text: '高崖巢石：远古山东龙曾在此俯瞰千层岩脉（集齐五枚星章后可挑战收服）。' },
    { x: 15, y: 1, text: '北面山道牌子：巨蕨迷谷 · 琥珀古林（强悍野龙与行商营帐所在）。' },
    { x: 22, y: 1, text: '东侧矿道牌子：三叠熔岩窑（第 4 擂台，总工长铁桂把守）。' },
    { x: 28, y: 1, text: '最东崖口牌子：白垩陨石坑（第 5 擂台，长老苍苇把守）。' },
    { x: 13, y: 9, text: '南面石门：时空回音谷 · 纪元共鸣坛。' },
  ],
  triggers: [],
});

export const sz_market = defineMap({
  id: 'sz_market',
  name: '巨蕨迷谷 · 琥珀古林',
  biome: 'rift',
  borderBiome: 'rift',
  bg: 'lawn',
  music: 'town',
  void: '#1a2418',
  // 24 列 × 14 行室外古蕨森林图
  rows: [
    'YYYYYYYYYYYYYYYYYYYYYYYY', // 0
    'wwwwwwwwwwwwwwwwwwwwwwww', // 1
    '222222222222222222222222', // 2  (4,2) 琥珀行商秤砣
    '223333322222222333333322', // 3  (4,3) 行商货台
    '222222222222222222222222', // 4
    '211111111111111111111112', // 5
    '211333311333311333311112', // 6
    '211111111111111111111112', // 7
    '211113333113333111133312', // 8
    '211111111111111111111112', // 9
    '211333311333311333311112', // 10
    '211111111112211111111112', // 11
    '222222222222222222222222', // 12
    'YYYYYYYYYYY==YYYYYYYYYYY', // 13 (11,13)(12,13) 回 sz_street
  ],
  warps: [
    { x: 11, y: 13, to: 'sz_street', tx: 16, ty: 2, dir: 'down' },
    { x: 12, y: 13, to: 'sz_street', tx: 16, ty: 2, dir: 'down' },
  ],
  encounters: ENCOUNTERS.sz_market,
  trees: [
    { x: 3, y: 4, kind: 'cycad' },
    { x: 18, y: 4, kind: 'pine' },
    { x: 12, y: 9, kind: 'cycad' },
  ],
  lights: [
    { x: 5, y: 3, kind: 'torch', r: 42 },
    { x: 10, y: 6, kind: 'amber', color: '#f0b848', r: 44 },
    { x: 18, y: 8, kind: 'amber', color: '#f0b848', r: 42 },
  ],
  furnishings: [
    { x: 4, y: 3, kind: 'tent' },
    { x: 19, y: 11, kind: 'hollow_log' },
  ],
  npcs: [
    { id: 'sz_spot', name: '营帐行商', look: 'duck:9', x: 5, y: 2, dir: 'down', talk: 'sz.spot' },
    { id: 'sz_m1', look: 'worker_a', x: 8, y: 5, dir: 'left', trainer: 'sz_m1', sight: 3 },
    { id: 'sz_m2', look: 'ranger_a', x: 15, y: 7, dir: 'down', trainer: 'sz_m2', sight: 4 },
    { id: 'sz_m3', look: 'ranger_c', x: 20, y: 9, dir: 'left', trainer: 'sz_m3', sight: 3 },
  ],
  objects: [
    { x: 4, y: 3, run: 'sz.spot', text: '琥珀行商补给台：高崖远征才买得到的牛皮硬套索与风干牛肉干。' },
    { x: 10, y: 6, text: '参天树蕨树干里嵌着一大块发光金黄琥珀。' },
  ],
  triggers: [],
});

export const sz_mold = defineMap({
  id: 'sz_mold',
  name: '三叠熔岩窑 · 第 4 擂台',
  biome: 'lava',
  borderBiome: 'rift',
  bg: 'factory',
  music: 'gym',
  void: '#241410',
  // 12 列 × 14 行（锯齿发光琥珀晶洞）
  rows: [
    'X>>>>>>>>>>X', // 0
    '>4444444444>', // 1
    '>4444444444>', // 2  (5,2) 擂主铁桂
    '>uuuu44uuuu>', // 3
    '>4444444444>', // 4
    '>4444444444>', // 5  (3,5) szm_b
    '>444uuuuuuu>', // 6
    '>4444444444>', // 7
    '>4444444444>', // 8
    '>uuuuuuu444>', // 9  (8,9) szm_a
    '>4444444444>', // 10
    '>4444444444>', // 11
    '>4444444444>', // 12
    'X>>>>==>>>>X', // 13 (5,13)(6,13) 回 sz_street
  ],
  warps: [
    { x: 5, y: 13, to: 'sz_street', tx: 23, ty: 2, dir: 'down' },
    { x: 6, y: 13, to: 'sz_street', tx: 23, ty: 2, dir: 'down' },
  ],
  lights: [
    { x: 2, y: 2, kind: 'torch', color: '#ff8a30', r: 44 },
    { x: 9, y: 2, kind: 'torch', color: '#ff8a30', r: 44 },
    { x: 5, y: 7, kind: 'amber', color: '#f0b848', r: 46 },
  ],
  furnishings: [
    { x: 4, y: 0, kind: 'fossil_wall' },
    { x: 8, y: 1, kind: 'barrels' },
  ],
  npcs: [
    { id: 'tiegui', x: 5, y: 2, dir: 'down', talk: 'szm.boss' },
    { id: 'szm_a', look: 'worker_b', x: 8, y: 9, dir: 'left', trainer: 'szm_a', sight: 4 },
    { id: 'szm_b', look: 'worker_c', x: 3, y: 5, dir: 'right', trainer: 'szm_b', sight: 4 },
    { id: 'szm_c', look: 'worker_a', x: 8, y: 4, dir: 'left', trainer: 'szm_c', sight: 4 },
    { id: 'sz_mtutor', name: '熔岩工匠', look: 'worker_b', x: 3, y: 11, dir: 'right', talk: 'szm.tutor' },
  ],
  objects: [
    { x: 2, y: 3, text: '赤红玄武岩壁旁堆满钢梁与胃石标本，高温空气让人喘不过气。' },
  ],
  triggers: [],
});

export const sz_lab = defineMap({
  id: 'sz_lab',
  name: '白垩陨石坑 · 第 5 擂台',
  biome: 'crater',
  borderBiome: 'interior',
  bg: 'lab',
  music: 'gym',
  void: '#1a1c24',
  // 12 列 × 14 行
  floorStyle: 'lab',
  northWall: 'lab',
  rows: [
    '[[[[[[[[[[[[', // 0
    '[7777777777[', // 1
    '[7777777777[', // 2  (5,2) 擂主苍苇
    '[8888778888[', // 3
    '[7777777777[', // 4
    '[7777777777[', // 5  (3,5) szr_b
    '[7779988888[', // 6
    '[7777777777[', // 7
    '[7777777777[', // 8
    '[8888888777[', // 9  (8,9) szr_a
    '[7777777777[', // 10
    '[7777777777[', // 11
    '[7777777777[', // 12
    '[[[[[==[[[[[', // 13 (5,13)(6,13) 回 sz_street
  ],
  warps: [
    { x: 5, y: 13, to: 'sz_street', tx: 29, ty: 2, dir: 'down' },
    { x: 6, y: 13, to: 'sz_street', tx: 29, ty: 2, dir: 'down' },
  ],
  lights: [
    { x: 3, y: 2, kind: 'lamp', r: 44 },
    { x: 8, y: 2, kind: 'lamp', r: 44 },
  ],
  furnishings: [
    { x: 2, y: 0, kind: 'window' },
    { x: 2, y: 2, kind: 'sunbeam' },
    { x: 8, y: 0, kind: 'window' },
    { x: 8, y: 2, kind: 'sunbeam' },
    { x: 1, y: 1, kind: 'specimen' },
    { x: 9, y: 1, kind: 'lab_bench' },
    { x: 1, y: 11, kind: 'bookshelf' },
  ],
  npcs: [
    { id: 'cangwei', x: 5, y: 2, dir: 'down', talk: 'szr.boss' },
    { id: 'szr_a', look: 'acolyte_a', x: 8, y: 9, dir: 'left', trainer: 'szr_a', sight: 4 },
    { id: 'szr_b', look: 'acolyte_b', x: 3, y: 5, dir: 'right', trainer: 'szr_b', sight: 4 },
    { id: 'szr_c', look: 'ranger_b', x: 8, y: 4, dir: 'left', trainer: 'szr_c', sight: 4 },
    { id: 'sz_rtutor', name: '守山弟子', look: 'acolyte_a', x: 3, y: 11, dir: 'right', talk: 'szr.tutor' },
  ],
  objects: [
    { x: 2, y: 3, text: '玻璃化陨石坑壁面：地火余温蒸腾，拖久了对上场的伙伴极不利。' },
  ],
  triggers: [],
});

export const sz_hall = defineMap({
  id: 'sz_hall',
  name: '时空回音谷 · 纪元共鸣坛',
  biome: 'echo',
  borderBiome: 'rift',
  bg: 'expo',
  music: 'town',
  void: '#161622',
  // 22 列 × 13 行
  floorStyle: 'stone',
  northWall: 'stone',
  rows: [
    'XWWWWWWWWWWWWWWWWWWWWX', // 0
    'X]]]]]]]]]]]]]]]]]]]]X', // 1
    '^^^^^^^^^^^^^^^^^^^^^^', // 2  (4,2) 西坛羽暴龙; (17,2) 东坛无畏巨龙
    '^^^^^^^^^^^^^^^^^^^^^^', // 3
    '^^^^^^^^^^^^^^^^^^^^^^', // 4
    '^^^^^^^^^^^^^^^^^^^^^^', // 5
    '^^^^^^^^^^^^^^^^^^^^^^', // 6
    '^^^^^^^^^^^^^^^^^^^^^^', // 7
    '^^^^^^^^^^^^^^^^^^^^^^', // 8
    '^^^^^^^^^^^^^^^^^^^^^^', // 9
    '^^^^^^^^^^^^^^^^^^^^^^', // 10
    '^^^^^^^^^^^^^^^^^^^^^^', // 11
    'XWWWWWWWWW==WWWWWWWWWX', // 12 (10,12)(11,12) 回 sz_street
  ],
  warps: [
    { x: 10, y: 12, to: 'sz_street', tx: 16, ty: 8, dir: 'down' },
    { x: 11, y: 12, to: 'sz_street', tx: 16, ty: 8, dir: 'down' },
  ],
  lights: [
    { x: 4, y: 2, kind: 'amber', color: '#f0b848', r: 48 },
    { x: 17, y: 2, kind: 'amber', color: '#f0b848', r: 48 },
    { x: 11, y: 7, kind: 'torch', r: 50 },
  ],
  furnishings: [
    { x: 9, y: 0, kind: 'fossil_wall' },
    { x: 2, y: 2, kind: 'specimen' },
    { x: 19, y: 2, kind: 'specimen' },
  ],
  npcs: [
    { id: 'sz_host', name: '谷口记事官', look: 'scholar_a', x: 10, y: 10, dir: 'down', talk: 'sz.host' },
    { id: 'sz_leg1', name: '铁轨盟约见证', look: 'duck_ext:0', x: 4, y: 4, dir: 'down', talk: 'sz.titan_left' },
    { id: 'sz_leg2', name: '骨笛盟约见证', look: 'duck_ext:1', x: 17, y: 4, dir: 'down', talk: 'sz.titan_right' },
    { id: 'sz_final', name: '高架铁路拍板会', look: 'duck:3', x: 11, y: 6, dir: 'down', talk: 'sz.summit' },
  ],
  objects: [
    { x: 4, y: 2, block: true, run: 'sz.altar_left', text: '西侧古荒试炼石坛：沉睡着覆羽暴君羽暴龙的回音石印。' },
    { x: 17, y: 2, block: true, run: 'sz.altar_right', text: '东侧铁轨共鸣石坛：沉睡着大地泰坦无畏巨龙的回音石印。' },
    { x: 11, y: 7, block: true, run: 'sz.mine', text: '纪元共鸣中心碑：刻着五纪元拓片与高架避让铁路盟约。' },
  ],
  triggers: [],
});
