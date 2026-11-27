// 第二圈：红砂牧野（4 张地图：红砂牧道 wild1、第 1 擂台断塔惊雷谷 gym1、白骨旱溪 route2、第 2 擂台红岩套龙坪 gym2）
import { ENCOUNTERS } from '../dinos/species_wild.js';
import { defineMap } from './schema.js';

export const wild1 = defineMap({
  id: 'wild1',
  name: '红砂牧道 · 苏铁草甸',
  biome: 'canyon',
  borderBiome: 'canyon',
  bg: 'lawn',
  music: 'town',
  void: '#5c3c24',
  // 34 列 × 22 行
  rows: [
    'YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY', // 0
    'Y,,,,,,,,,,,BBB==BBB,,,,,,,,,,,,,Y', // 1
    'Y,"""""""",,BBB==BBB,,,,,,,,,,,,,Y', // 2
    'Y,"""""""",,HHH=EHHHN,,,,,,,,,,,YY', // 3  (16,3) 进第 1 擂台断塔惊雷谷 gym1
    'Y,"""""""",,,F,,::,,,"""""""""",,Y', // 4
    'Y,"""""""",,,,,,::,,F"""""""""",,Y', // 5
    'Y,"""""""",Y,,,,::,,,"""""""""",,Y', // 6
    'Y,"""""""",,,,,,::,Y,"""""""""",,Y', // 7
    'Y,,,,,,,,,,,,n,,::,,,"""""""""",,Y', // 8
    'Y,,,,,,Y,,,,,,,,::,,,,,,,,,,,,,,,Y', // 9
    ':::::::::::::::::::::::::::::::::Y', // 10 西出口 x=0 回 route1 (40,10)
    ':::::::::::::::::::::::::::::::::Y', // 11
    'Y,,,,,,,,,,,,,,,,,,,,,Y,,,,,,,,::Y', // 12
    'Y,,,""""""""""",,"""""",,,,,,,,::Y', // 13
    'Y,,,""""""""""",,"""""",AAAAAAA::Y', // 14
    'Y,,,""""""Y"""",,"""""",AAAAAAA::Y', // 15
    'Y,,,""""""""""",,"""""",AAAAAAA::Y', // 16
    'Y,,,""""""""""",,,,,,,,NHHHEHHH::Y', // 17 (27,17) 进白骨旱溪 route2
    'Y,,,""""""""""",,,,,:::::::::::::Y', // 18
    'Y,Y,,,,,,,,,,,,,,,,,:::::::::::::Y', // 19
    'Y,,,,,,,,,,,,,,Y,,,,,,,,,,,,,,,,,Y', // 20
    'YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY', // 21
  ],
  edges: {
    left: { to: 'route1', x: 40, y: 10 },
  },
  warps: [
    { x: 16, y: 3, to: 'gym1', tx: 5, ty: 12, dir: 'up' },
    { x: 27, y: 17, to: 'route2', tx: 1, ty: 5, dir: 'right' },
  ],
  doors: [
    { x: 0, y: 10, to: 'route1', tx: 40, ty: 10, dir: 'left' },
    { x: 0, y: 11, to: 'route1', tx: 40, ty: 11, dir: 'left' },
  ],
  encounters: ENCOUNTERS.wild1,
  cliffs: [
    { x: 10, y: 1, w: 10, kind: 'canyon', stairX: 15 },
    { x: 23, y: 14, w: 7, kind: 'canyon' },
  ],
  trees: [
    { x: 4, y: 9, kind: 'cycad' },
    { x: 28, y: 9, kind: 'cycad' },
    { x: 9, y: 19, kind: 'cycad' },
  ],
  lights: [
    { x: 15, y: 3, kind: 'torch', r: 40 },
    { x: 26, y: 17, kind: 'torch', r: 40 },
  ],
  npcs: [
    { id: 'qa1', look: 'ranger_a', x: 14, y: 10, dir: 'left', trainer: 'qa1', sight: 3 },
    { id: 'pm1', look: 'ranger_b', x: 22, y: 11, dir: 'down', trainer: 'pm1', sight: 3 },
    { id: 'admin1', look: 'ranger_c', x: 18, y: 18, dir: 'left', trainer: 'admin1', sight: 3 },
    { id: 'wild_guide', name: '采药向导', look: 'ranger_c', x: 12, y: 8, dir: 'down', talk: 'wild1.tutor' },
  ],
  objects: [
    { x: 20, y: 3, text: '木桩路标：北去断塔惊雷谷（第 1 擂台），雷雨响起时小心受惊。' },
    { x: 23, y: 17, text: '木桩路标：东南通往白骨旱溪 · 风化石林与红岩套龙坪。' },
  ],
  triggers: [],
});

export const gym1 = defineMap({
  id: 'gym1',
  name: '断塔惊雷谷 · 第 1 擂台',
  biome: 'gym_thunder',
  borderBiome: 'interior',
  bg: 'gym1',
  music: 'gym',
  void: '#161c2c',
  // 12 列 × 14 行
  rows: [
    'ZZZZZZZZZZZZ', // 0
    'ZggggggggggZ', // 1
    'ZggggggggggZ', // 2  (5,2) 擂主老灯
    'ZZZZZgggZZZZ', // 3
    'ZggggggggggZ', // 4
    'ZggggggggggZ', // 5  (3,5) gym1b
    'ZZZZZZZZgggZ', // 6
    'ZggggggggggZ', // 7
    'ZggggggggggZ', // 8
    'ZgggZZZZZZZZ', // 9  (8,9) gym1a
    'ZggggggggggZ', // 10
    'ZggggggggggZ', // 11
    'ZggggggggggZ', // 12
    'ZZZZZ==ZZZZZ', // 13 (5,13)(6,13) 回 wild1
  ],
  warps: [
    { x: 5, y: 13, to: 'wild1', tx: 16, ty: 4, dir: 'down' },
    { x: 6, y: 13, to: 'wild1', tx: 16, ty: 4, dir: 'down' },
  ],
  northWall: 'stone',
  lights: [
    { x: 2, y: 2, kind: 'torch', r: 42 },
    { x: 9, y: 2, kind: 'torch', r: 42 },
    { x: 2, y: 11, kind: 'torch', r: 40 },
    { x: 9, y: 11, kind: 'torch', r: 40 },
  ],
  furnishings: [
    { x: 4, y: 0, kind: 'fossil_wall' },
    { x: 8, y: 1, kind: 'specimen' },
  ],
  npcs: [
    { id: 'laodeng', x: 5, y: 2, dir: 'down', talk: 'gym1.boss' },
    { id: 'gym1a', look: 'acolyte_a', x: 8, y: 9, dir: 'left', trainer: 'gym1a', sight: 4 },
    { id: 'gym1b', look: 'acolyte_b', x: 3, y: 5, dir: 'right', trainer: 'gym1b', sight: 3 },
    { id: 'gym1_guide', name: '听风弟子', look: 'acolyte_a', x: 3, y: 11, dir: 'right', talk: 'gym1.guide' },
  ],
  objects: [
    { x: 2, y: 1, text: '三叠纪焦黑石柱：表面刻着卡尼期雷暴纹路，空气里微微噼啪作响。' },
  ],
  triggers: [],
});

export const route2 = defineMap({
  id: 'route2',
  name: '白骨旱溪 · 风化石林',
  biome: 'canyon',
  borderBiome: 'canyon',
  bg: 'lawn',
  music: 'town',
  void: '#483424',
  // 26 列 × 11 行干涸古河床室外图（消灭走廊写字楼）
  rows: [
    'YYYYYYYYYYYYYYYYYYYYYYYYYY', // 0
    'YYY,YYYYYYY,YYYYYYYY,YYYYY', // 1
    'mmmmmmmZoooooommmmmmmZoooo', // 2
    'mmmmmmmZoooooommmmmmmZoooo', // 3
    'mmmmmmmooooooommmmmmmooooo', // 4
    '=oooooooooooooooooooooooo=', // 5  (0,5) 回 wild1; (25,5) 进 gym2
    '=oooooooooooooooooooooooo=', // 6
    'ZZZZoZZZZZZZZZZoZZZZZZZZZZ', // 7
    'mmmmmmmmoooooommmmmmmmoooo', // 8
    'mmmmmmmmoooooommmmmmmmoooo', // 9
    'YYYYYYYYYYYYYYYYYYYYYYYYYY', // 10
  ],
  warps: [
    { x: 0, y: 5, to: 'wild1', tx: 27, ty: 18, dir: 'down' },
    { x: 0, y: 6, to: 'wild1', tx: 27, ty: 18, dir: 'down' },
    { x: 25, y: 5, to: 'gym2', tx: 5, ty: 12, dir: 'up' },
    { x: 25, y: 6, to: 'gym2', tx: 5, ty: 12, dir: 'up' },
  ],
  encounters: ENCOUNTERS.route2,
  trees: [
    { x: 3, y: 4, kind: 'cycad' },
    { x: 13, y: 4, kind: 'cycad' },
    { x: 19, y: 9, kind: 'cycad' },
  ],
  lights: [
    { x: 2, y: 5, kind: 'torch', r: 36 },
    { x: 23, y: 5, kind: 'torch', r: 36 },
  ],
  npcs: [
    { id: 'pm2', look: 'worker_a', x: 8, y: 5, dir: 'left', trainer: 'pm2', sight: 2 },
    { id: 'qa2', look: 'worker_b', x: 15, y: 6, dir: 'up', trainer: 'qa2', sight: 3 },
    { id: 'pmc', look: 'worker_c', x: 21, y: 5, dir: 'left', trainer: 'pmc', sight: 2 },
    { id: 'route2_trainer', name: '游方驯手', look: 'ranger_a', x: 11, y: 8, dir: 'down', talk: 'route2.arch_helper' },
  ],
  objects: [
    { x: 3, y: 1, text: '铁轨测绘木桩旁插着一根骨笛警示桩，红绳缠得紧绷。' },
    { x: 22, y: 8, text: '风化石柱底露出一截旧铜哨的划痕——石头年轻时来过这儿找线索。' },
  ],
  triggers: [],
});

export const gym2 = defineMap({
  id: 'gym2',
  name: '红岩套龙坪 · 第 2 擂台',
  biome: 'gym_redrock',
  borderBiome: 'canyon',
  bg: 'gym2',
  music: 'gym',
  void: '#3c2618',
  // 12 列 × 14 行
  rows: [
    'QQQQQQQQQQQQ', // 0
    'QooooooooooQ', // 1
    'QooooooooooQ', // 2  (5,2) 擂主石头
    'QrrrrooorrrQ', // 3
    'QooooooooooQ', // 4
    'QooooooooooQ', // 5  (3,5) gym2b
    'QooorrrrrrrQ', // 6
    'QooooooooooQ', // 7
    'QooooooxxooQ', // 8
    'QrrrrrrroooQ', // 9  (8,9) gym2a
    'QooooooooooQ', // 10
    'QooooooooooQ', // 11
    'QooooooooooQ', // 12
    'QQQQQ==QQQQQ', // 13 (5,13)(6,13) 回 route2
  ],
  warps: [
    { x: 5, y: 13, to: 'route2', tx: 24, ty: 5, dir: 'left' },
    { x: 6, y: 13, to: 'route2', tx: 24, ty: 5, dir: 'left' },
  ],
  lights: [
    { x: 2, y: 2, kind: 'torch', r: 42 },
    { x: 9, y: 2, kind: 'torch', r: 42 },
    { x: 2, y: 11, kind: 'torch', r: 40 },
    { x: 9, y: 11, kind: 'torch', r: 40 },
  ],
  furnishings: [
    { x: 4, y: 0, kind: 'fossil_wall' },
    { x: 8, y: 1, kind: 'barrels' },
  ],
  npcs: [
    { id: 'shitou', x: 5, y: 2, dir: 'down', talk: 'gym2.boss' },
    { id: 'gym2a', look: 'cowboy_a', x: 8, y: 9, dir: 'left', trainer: 'gym2a', sight: 4 },
    { id: 'gym2b', look: 'cowboy_b', x: 3, y: 5, dir: 'right', trainer: 'gym2b', sight: 4 },
    { id: 'gym2_guide', name: '套索老汉', look: 'cowboy_a', x: 3, y: 11, dir: 'right', talk: 'gym2.guide' },
  ],
  objects: [
    { x: 7, y: 8, text: '沾满黑色沥青泥的木桩：莫里森沥青潭容易黏住脚爪，裹泥滑脱才能破局。' },
  ],
  triggers: [],
});
