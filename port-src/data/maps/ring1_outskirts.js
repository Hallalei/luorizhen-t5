// 第一圈四向周边星露谷级重塑地图：后山汤泉 backhill (36×28)、叠层古矿坑 mine1 (30×26)、西河湾 westwood (36×28)、南芦苇浅滩 reedlake (36×26)
import { ENCOUNTERS } from '../dinos/species_wild.js';
import { defineMap } from './schema.js';

// 1. 北出：后山松林 · 雾气汤泉（36 列 × 28 行）
export const backhill = defineMap({
  id: 'backhill',
  name: '后山松林 · 雾气汤泉',
  biome: 'hotspring',
  borderBiome: 'forest',
  bg: 'lawn',
  music: 'town',
  void: '#2b442a',
  rows: [
    'YZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZY', // 0  北侧 3 格高青石悬崖 (1..34, 0..2)
    'YZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZY', // 1  正中 (16..18,0..2) 镶嵌唯一矿洞大门 mineGate
    'YZZZZZZZZZZZZZZZZEZZZZZZZZZZZZZZZZZY', // 2  (17,2) -> E 矿洞入口通往 mine1
    'Y,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,,Y', // 3
    'Y,,,,,"""",,,,,......,,,,,"""",,,,,Y', // 4  中层汤泉台地：圆润卵石热泉池
    'Y,,,,,"""",,,..~~~~~~..,,,"""",,,,,Y', // 5
    'Y,,,,,,,,,,,.~~~~~~~~~~.,,,,,,,,,,,Y', // 6
    'Y,,,,,,,,,,..~~~~~~~~~~~.,,,,,,,,,,Y', // 7
    'Y,,,,,,,,,,..~~~~~~~~~~~.,,,,,,,,,,Y', // 8
    'Y,,,,,,,,,,,..~~..~~~~~~.,,,,,,,,,,Y', // 9  (16,9) 奇案三热泉石龛 backhill.shrine
    'Y,,,,,,,,,,,,...~.~~~~~..,,,,,,,,,,Y', // 10
    'Y,,,,,,,"""",,....:::....,,,""",,,,Y', // 11
    'Y,,,,,,,,,,,,......::,,,,,,,,,,,,,,Y', // 12 -> 36 chars
    'Y,,,,,,,,,,,...::::::,,,,,,,,,,,,,,Y', // 13 (14,13) 棉婶散步平台
    'YZZZZZZZZZZZZZZZZ==ZZZZZZZZZZZZZZZZY', // 14 中横 3 格高青石悬崖 (1..34, 14..16)
    'YZZZZZZZZZZZZZZZZ==ZZZZZZZZZZZZZZZZY', // 15 (17..18, 14..16) 嵌入式木石阶梯
    'YZZZZZZZZZZZZZZZZ==ZZZZZZZZZZZZZZZZY', // 16
    'Y,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,,Y', // 17
    'Y,,,,""""""",,,,,::,,,,,""""""",,,,Y', // 18
    'Y,,,,""""""",,,,,::::,,,."""""",,,,Y', // 19
    'Y,,,,,,,,,,,,,,,,,,:::,,,,,,,,,,,,,Y', // 20
    'Y,,,,,,,Y,,,,,,,,,,,,::,,,,,,Y,,,,,Y', // 21
    'Y,,,,""""""",,,,,,,,::,,,,,"""",,,,Y', // 22
    'Y,,,,""""""",,,,,,,::,,,,,""""""",,Y', // 23
    'Y,,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,Y', // 24
    'Y,,,,"""",,,Y,,,,,::,,,,,Y,,"""",,,Y', // 25
    'Y,,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,Y', // 26
    'YYYYYYYYYYYYYYYYY::YYYYYYYYYYYYYYYYY', // 27 (17..18,27) 南返 route1 (31..32,1)
  ],
  zones: [
    { x0: 4, y0: 3, x1: 31, y1: 13, name: '雾气热泉台地与矿洞大门' },
    { x0: 2, y0: 17, x1: 33, y1: 26, name: '后山松林登山小径' },
  ],
  edges: {
    down: { to: 'route1', x: 31, y: 1 },
  },
  warps: [
    { x: 17, y: 2, to: 'mine1', tx: 14, ty: 21, dir: 'up' },
  ],
  doors: [
    { x: 17, y: 27, to: 'route1', tx: 31, ty: 1, dir: 'down' },
    { x: 18, y: 27, to: 'route1', tx: 32, ty: 1, dir: 'down' },
  ],
  cliffs: [
    { x: 1, y: 0, w: 34, kind: 'pine' },
    { x: 1, y: 14, w: 34, kind: 'pine', stairX: 17 },
  ],
  mineGate: { x: 16, y: 0 },
  trees: [
    { x: 4, y: 8, kind: 'pine' },
    { x: 31, y: 8, kind: 'pine' },
    { x: 6, y: 12, kind: 'pine' },
    { x: 29, y: 12, kind: 'oak' },
    { x: 5, y: 21, kind: 'pine' },
    { x: 12, y: 22, kind: 'pine' },
    { x: 25, y: 22, kind: 'oak' },
    { x: 31, y: 21, kind: 'pine' },
  ],
  lights: [
    { x: 15, y: 2, kind: 'lamp', r: 44 },
    { x: 19, y: 2, kind: 'lamp', r: 44 },
    { x: 11, y: 7, kind: 'lamp', r: 40 },
    { x: 24, y: 7, kind: 'lamp', r: 40 },
    { x: 26, y: 10, kind: 'torch', r: 46 },
  ],
  furnishings: [
    { x: 10, y: 8, kind: 'screen' },
    { x: 25, y: 9, kind: 'tent' },
    { x: 28, y: 12, kind: 'hollow_log' },
  ],
  encounters: ENCOUNTERS.wild1,
  npcs: [],
  spots: [
    { x: 12, y: 7, kind: 'hotspring', heal: true },
    { x: 12, y: 8, kind: 'hotspring', heal: true },
    { x: 13, y: 6, kind: 'hotspring', heal: true },
    { x: 13, y: 9, kind: 'hotspring', heal: true },
    { x: 14, y: 10, kind: 'hotspring', heal: true },
    { x: 15, y: 10, kind: 'hotspring', heal: true },
    { x: 16, y: 10, kind: 'hotspring', heal: true },
    { x: 21, y: 6, kind: 'hotspring', heal: true },
    { x: 23, y: 7, kind: 'hotspring', heal: true },
    { x: 23, y: 8, kind: 'hotspring', heal: true },
    { x: 24, y: 9, kind: 'hotspring', heal: true },
    { x: 16, y: 9, kind: 'shrine', talk: 'backhill.shrine' },
  ],
  objects: [
    { x: 14, y: 11, text: '乳蓝雾气热泉：踩进鹅卵石泉岸即可舒缓疲劳、回满体力与伙伴伤势。' },
    { x: 15, y: 3, text: '粗木矿洞大门：矿灯微摇，往里便是叠层古矿坑的琥珀深层。' },
    { x: 16, y: 26, text: '下山路牌：沿着弯弯沙路往南直通落日镇北街。' },
  ],
  triggers: [],
});

// 2. 后山北洞：叠层古矿坑 · 琥珀层（30 列 × 26 行，X 为锯齿洞窟黑场虚空，u 为发光晶石遭遇）
export const mine1 = defineMap({
  id: 'mine1',
  name: '叠层古矿坑 · 琥珀层',
  biome: 'mine',
  borderBiome: 'rift',
  bg: 'factory',
  music: 'town',
  void: '#100c14',
  rows: [
    'XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX', // 0
    'XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX', // 1
    'XXXXXXXXXXWWWWWWWWWWXXXXXXXXXX', // 2  北侧锯齿琥珀岩壁与洞窟顶面
    'XXXXXXXXXXooooooooooXXXXXXXXXX', // 3
    'XXXXXXXooooooo..oooooooXXXXXXX', // 4  (14,4) 古矿石碑 mine1.tablet
    'XXXXXXooooo..uuuu..oooooXXXXXX', // 5
    'XXXXXoooo..________..ooooXXXXX', // 6  上层古矿车铁轨
    'XXXXooo...oooXXXXooo...oooXXXX', // 7
    'XXXooo..uuuooXXXXoouuu..oooXXX', // 8
    'XXXoo..uuuu.oXXXXo.uuuu..ooXXX', // 9  东西两条蜿蜒支道
    'XXXooo..ooooXXXXXXoooo..oooXXX', // 10
    'XXXXooo..ooooXXXXoooo..oooXXXX', // 11
    'XXXXXoooo..oooooooo..ooooXXXXX', // 12
    'XXXXXXoooo...____...ooooXXXXXX', // 13 中层交汇大厅与矿车残轨
    'XXXXXoooo..oooooooo..ooooXXXXX', // 14
    'XXXXoooo..uuuoXXouuu..ooooXXXX', // 15
    'XXXXooo..uuuuoXXouuuu..oooXXXX', // 16
    'XXXXooo...oooXXXXooo...oooXXXX', // 17
    'XXXXXoooo..ooXXXXoo..ooooXXXXX', // 18
    'XXXXXXoooo..oooooo..ooooXXXXXX', // 19
    'XXXXXXXXooo..oooo..oooXXXXXXXX', // 20
    'XXXXXXXXXXooooooooooXXXXXXXXXX', // 21 (14,21) 下行/上行返回落点
    'XXXXXXXXXXXXWWEEWWXXXXXXXXXXXX', // 22 (14,22) 唯一精致木梯回 backhill (17,3)
    'XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX', // 23
    'XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX', // 24
    'XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX', // 25
  ],
  zones: [
    { x0: 4, y0: 3, x1: 25, y1: 11, name: '北深琥珀圣殿与百年石碑' },
    { x0: 4, y0: 12, x1: 25, y1: 22, name: '叠层晶簇矿道' },
  ],
  warps: [
    { x: 14, y: 22, to: 'backhill', tx: 17, ty: 3, dir: 'down' },
    { x: 15, y: 22, to: 'backhill', tx: 17, ty: 3, dir: 'down' },
  ],
  lights: [
    { x: 11, y: 3, kind: 'torch', r: 44 },
    { x: 18, y: 3, kind: 'torch', r: 44 },
    { x: 5, y: 9, kind: 'amber', color: '#f0b848', r: 38 },
    { x: 24, y: 9, kind: 'amber', color: '#f0b848', r: 38 },
    { x: 14, y: 13, kind: 'torch', r: 48 },
    { x: 6, y: 16, kind: 'amber', color: '#f0b848', r: 38 },
    { x: 23, y: 16, kind: 'amber', color: '#f0b848', r: 38 },
    { x: 14, y: 21, kind: 'torch', r: 42 },
  ],
  furnishings: [
    { x: 13, y: 2, kind: 'fossil_wall' },
    { x: 9, y: 13, kind: 'barrels' },
    { x: 20, y: 13, kind: 'barrels' },
  ],
  encounters: ENCOUNTERS.route2,
  npcs: [],
  spots: [
    { x: 6, y: 7, kind: 'ore', text: '洞壁嵌着块金亮铜铁矿石，照着火把一闪一闪。' },
    { x: 23, y: 7, kind: 'fossil', text: '深灰页岩缝里露出一节完整的古老肋骨印痕。' },
    { x: 14, y: 4, kind: 'tablet', talk: 'mine1.tablet' },
  ],
  objects: [
    { x: 12, y: 21, text: '木框洞口绳梯：顺着上方飘来的松林暖风爬上去就能回到后山汤泉。' },
    { x: 11, y: 6, text: '百年前停运的窄轨矿车轮印，枕木旁还凝着金黄琥珀脂滴。' },
  ],
  triggers: [],
});

// 3. 西出：西河湾 · 古苏铁秘林（36 列 × 28 行，蜿蜒分叉溪流切出河心花草岛 + 3 座原木板桥）
export const westwood = defineMap({
  id: 'westwood',
  name: '西河湾 · 古苏铁秘林',
  biome: 'forest',
  borderBiome: 'forest',
  bg: 'lawn',
  music: 'town',
  void: '#2b442a',
  rows: [
    'YYYYYYYYYYYYYYYYY~~~YYYYYYYYYYYYYYYY', // 0
    'YYY,,,,Y,,,,,,,,~~~,,,,,,,,,,Y,,,YYY', // 1
    'YY,,,""""""",,,~~~,,,,.""""""",,,,YY', // 2
    'YY,,,""""""",,,~~~,,,,.""""""",,,,YY', // 3
    'Y,,,,,,,,,,,,,,,~~~,,,,,,,,,,,,,,,,Y', // 4
    'Y,,,,""""""",,,,,~~~,,,,,."""""",,,Y', // 5
    'Y,,,,""""""",,,,,~~~~,,,,."""""",,,Y', // 6
    'Y,,,,,,,,,,,,,,,~~~~~~,,,,,,,,,,,,,Y', // 7
    'Y,,,,,,,,,,,,~~~,,,,~~~,,,,,,,,,,,,Y', // 8  河流分叉绕过中央河心小岛 (12..21, 9..17)
    'Y,,,,Y,,,,,~~~,,,,,,,,~~~,,,,,Y,,,,Y', // 9
    'Y,,,."""",,~~,,..::..,,~~,,."""",,,Y', // 10
    'Y,,,."""",,~~,,..::..,,~~~,,"""",,,Y', // 11
    'Y,,....::..==..::::::..===..::::::::', // 12 (8,12) 奇案一线索; 两座东西桥 (10..11,12..13)(21..23,12..13)
    'Y,,....::..==..::::::..===..::::::::', // 13 (13,13) 小满写生; 东出 (35,12..13) -> route1
    'Y,,,,."""",,~~,,....,,~~~,,,."""",,Y', // 14
    'Y,,,,."""",,~~,,....,,~~,,,,."""",,Y', // 15
    'Y,,,,,,,,,,,~~~,,,,,,~~~,,,,,,,,,,,Y', // 16
    'Y,,,,,Y,,,,,,~~~~,,~~~~,,,,,,,Y,,,,Y', // 17
    'Y,,,,,"""",,,,,~==~~~~,,,,."""""",,Y', // 18 第 3 座南端原木桥 (15..16,18..19)
    'Y,,,,,"""",,,,,~==~~~,,,,,."""""",,Y', // 19
    'Y,,,,,,,,,,,,,,,~~~,,,,,,,,,,,,,,,,Y', // 20
    'Y,,,,,,,"""",,,,,~~~,,,,,""""""",,,Y', // 21
    'YY,,,,,,"""",,,,,~~~,,,,,""""""",,,Y', // 22
    'YY,,,,,,,,,,,,,,,~~~,,,,,,,,,,,,,,,Y', // 23
    'YYY,,,,Y,,,,,,,,,~~~,,,,,,,Y,,,,,YYY', // 24
    'YYY,,,,,,,,,,,,,,~~~,,,,,,,,,,,,,YYY', // 25
    'YYYY,,,,,,,,,,,,,~~~,,,,,,,,,,,,YYYY', // 26
    'YYYYYYYYYYYYYYYYY~~~YYYYYYYYYYYYYYYY', // 27
  ],
  zones: [
    { x0: 1, y0: 1, x1: 11, y1: 26, name: '西河湾西岸苏铁密林' },
    { x0: 12, y0: 9, x1: 20, y1: 17, name: '河心野花小岛' },
    { x0: 22, y0: 1, x1: 34, y1: 26, name: '东岸木桥林道' },
  ],
  edges: {
    right: { to: 'route1', x: 1, y: 10 },
  },
  doors: [
    { x: 35, y: 12, to: 'route1', tx: 1, ty: 10, dir: 'right' },
    { x: 35, y: 13, to: 'route1', tx: 1, ty: 11, dir: 'right' },
  ],
  bridges: [
    { x: 11, y: 12, w: 2, h: 2, dir: 'h' },
    { x: 23, y: 12, w: 3, h: 2, dir: 'h' },
    { x: 16, y: 18, w: 2, h: 2, dir: 'v' },
  ],
  trees: [
    { x: 5, y: 8, kind: 'cycad' },
    { x: 29, y: 8, kind: 'oak' },
    { x: 16, y: 11, kind: 'oak' },
    { x: 4, y: 19, kind: 'oak' },
    { x: 28, y: 18, kind: 'cycad' },
    { x: 24, y: 24, kind: 'pine' },
  ],
  lights: [
    { x: 15, y: 12, kind: 'lamp', r: 40 },
    { x: 31, y: 11, kind: 'lamp', r: 38 },
  ],
  furnishings: [
    { x: 5, y: 16, kind: 'hollow_log' },
    { x: 29, y: 15, kind: 'tent' },
  ],
  encounters: ENCOUNTERS.wild1,
  npcs: [],
  spots: [
    { x: 8, y: 12, kind: 'clue', talk: 'westwood.clue' },
    { x: 22, y: 11, kind: 'bridge', text: '桥头木桩工具箱：三座松木板桥修得扎实平顺，连着河心岛与两岸。' },
  ],
  objects: [
    { x: 32, y: 11, text: '西林路牌：往东回落日镇主街，走过木桥就是河心野花岛与西岸苏铁林。' },
    { x: 18, y: 14, text: '清凉河水：水底卵石间飘着两片被啃过牙印的防风草绿叶。' },
  ],
  triggers: [],
});

// 4. 南出：南芦苇浅滩 · 篝火渡口（36 列 × 26 行，南侧蜿蜒弧形大湖 + 6 格长木栈桥码头）
export const reedlake = defineMap({
  id: 'reedlake',
  name: '南芦苇浅滩 · 篝火渡口',
  biome: 'lake',
  borderBiome: 'forest',
  bg: 'beach',
  music: 'town',
  void: '#395a63',
  rows: [
    'YYYYYYYYYYYYYYYYY:::YYYYYYYYYYYYYYYY', // 0  (17..19,0) 回 route1 (18..20,25)
    'YYY,,,,,,,,,,,,,,:::,,,,,,,,,,,,,YYY', // 1
    'YY,,,"""""""",,,,,::,,,,,.""""""",,Y', // 2
    'YY,,,"""""""",,,,,::,,,,,.""""""",,Y', // 3
    'Y,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,,Y', // 4
    'Y,,,,,Y,,,,,,,,,,::,,,,,,,,,,Y,,,,,Y', // 5
    'Y,,,"""""""",,,,,,::,,,,."""""""",,Y', // 6
    'Y,,,"""""""",,,,,,::,,,,."""""""",,Y', // 7
    'Y,,,,,,,,,,,,,,,,::,,,,,,,,,,,,,,,,Y', // 8
    'Y,,,,,,,,,,..............,,,,,,,,,,Y', // 9
    'Y,,,,,,,,,................,,,,,,,,,Y', // 10
    'Y,,,,,,,,,....a..::..a....,,,,,,,,,Y', // 11 (15,11) 露天篝火石圈与木桩坐垫
    'Y,,,,,,,,,.......::.......,,,,,,,,,Y', // 12
    'Y,,""""",,.......::.......,,""""",,Y', // 13 (15,13) 九筒散步湖畔步道
    'Y,,""""",,.......::.......,,""""",,Y', // 14
    'Y,,,,,,,,,.......::.......,,,,,,,,,Y', // 15
    'Y,,,~~~,,,,,,,,,a::a,,,,,,,,,~~~,,,Y', // 16 蜿蜒弧形湖岸 + 6 格长木栈桥 (17..18, 16..21)
    'Y,,~~~~~~~,,,,,,a==a,,,,,,,~~~~~~,,Y', // 17
    'Y,~~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~,Y', // 18
    'Y~~~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~Y', // 19
    'Y~~~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~Y', // 20
    'Y~~~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~Y', // 21
    'Y~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~Y', // 22
    'Y~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~Y', // 23
    'Y~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~Y', // 24
    'YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY', // 25
  ],
  zones: [
    { x0: 1, y0: 1, x1: 34, y1: 15, name: '北岸草甸与篝火渡口营地' },
    { x0: 1, y0: 16, x1: 34, y1: 24, name: '南芦苇长湾与木栈码头' },
  ],
  edges: {
    up: { to: 'route1', x: 19, y: 25 },
  },
  doors: [
    { x: 17, y: 0, to: 'route1', tx: 18, ty: 25, dir: 'up' },
    { x: 18, y: 0, to: 'route1', tx: 19, ty: 25, dir: 'up' },
    { x: 19, y: 0, to: 'route1', tx: 20, ty: 25, dir: 'up' },
  ],
  bridges: [
    { x: 17, y: 17, w: 2, h: 5, dir: 'v' },
  ],
  trees: [
    { x: 6, y: 8, kind: 'oak' },
    { x: 29, y: 8, kind: 'oak' },
    { x: 5, y: 13, kind: 'pine' },
    { x: 30, y: 13, kind: 'cycad' },
  ],
  lights: [
    { x: 15, y: 11, kind: 'torch', color: '#ff9c40', r: 54 },
    { x: 16, y: 16, kind: 'lamp', r: 36 },
    { x: 19, y: 16, kind: 'lamp', r: 36 },
  ],
  furnishings: [
    { x: 14, y: 11, kind: 'stool' },
    { x: 16, y: 11, kind: 'stool' },
    { x: 22, y: 10, kind: 'tent' },
    { x: 9, y: 15, kind: 'hollow_log' },
  ],
  encounters: ENCOUNTERS.wild1,
  npcs: [],
  spots: [
    { x: 15, y: 11, kind: 'campfire', text: '湖畔露天篝火石圈：傍晚大伙常围着暖火烤鱼聊天，萤火虫就在芦苇尖上绕圈。' },
    { x: 17, y: 21, kind: 'pier', text: '湖心木栈码头：六格长的栈桥直探进芦苇深水区，甩竹钓竿最容易咬钩。' },
  ],
  objects: [
    { x: 15, y: 11, text: '篝火石圈与木桩坐垫：暖灰底下还透着橘红炭火，添两根松枝就能照亮整片湖岸。' },
    { x: 17, y: 21, text: '木栈垂钓码头：站在栈桥尽头迎着芦苇晚风，水面上浮着几圈涟漪。' },
    { x: 16, y: 1, text: '渡口路牌：往北沿着十字大道回到落日镇中心广场。' },
  ],
  triggers: [],
});
