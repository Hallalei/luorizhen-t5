// 第一圈：落日镇（3 张核心地图：42×27 全景星露谷式落日镇 route1、镇公所与驯龙马厩合院 tower、老银矿酒窖 b1）
import { defineMap } from './schema.js';

export const ROUTE1_PLOTS = [
  [2, 19], [3, 19], [4, 19], [5, 19],
  [2, 20], [3, 20], [4, 20], [5, 20],
  [2, 21], [3, 21], [4, 21], [5, 21],
];

export const route1 = defineMap({
  id: 'route1',
  name: '落日镇 · 车站前街与绿洲牧场',
  biome: 'town',
  borderBiome: 'forest',
  bg: 'lawn',
  music: 'town',
  void: '#6b4f35',
  bgImage: 'sunset_town_bg',
  // 42 列 × 27 行，严格对齐 672×432 sunset_town_bg.png；玩家出生在车站月台前 (6,9)；四向无缝通往 backhill / westwood / reedlake / wild1
  rows: [
    'YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY::YYYYYYYYY', // 0  北出口 (31,0)(32,0) 通往后山松林 backhill
    'Y______________,,,,,,,,,,,,,,,,::,,,,,,,,Y', // 1  北侧蒸汽铁轨与 locomotive
    'Y,,,,,,,,,,,,,,,,,::,,,,,,,,,,,::,,,,,,,,Y', // 2
    'Y,,,,,,,,,,,,,,,,,::,,,,,,,,,,,::,,,,,,,,Y', // 3
    'Y,#######,#######,HEEH#########::########Y', // 4  (19,4)(20,4) 镇公所合院牌坊
    'Y,#######,#######,:::,#########::########Y', // 5
    'Y,#######,#######,:::,#########::########Y', // 6
    'Y,####E##,###E###,:::,#####E###::###E####Y', // 7  (6,7)车站 (13,7)杂货店 (27,7)酒馆->b1 (36,7)警长署->tower
    'Y::::::::::::::::::::::::::::::::::::::::Y', // 8  站前与主街石板广场
    'Y::::::::::::::::::::::::::::::::::::::::Y', // 9  出生点 (6,9)
    '::::::::::::::::::::::::::::::::::::::::::', // 10 西出口 (0,10..11) -> westwood; 东出口 (41,10..11) -> wild1
    '::::::::::::::::::::::::::::::::::::::::::', // 11
    'Y######:,,######,,,:::,########,,#####,,,Y', // 12 西南:马厩小屋/邮局  东南:棉婶牧场屋/谷仓
    'Y######:,,######,,,:::,########,,#####,,,Y', // 13
    'Y###E##:,,###E##,,,:::,###E####,,##E##,,,Y', // 14 (4,14)小屋木床 (12,14)邮局 (25,14)棉婶屋 (34,14)谷仓货棚
    'Y,,:::::::::::::::::::::::::::::::::::,,,Y', // 15 南区横贯沙路
    'Y,,,,,,:,,,,,,,,,,,:::,,,,,,,,,,,,,,,,,,,Y', // 16
    'Y,,,,,,:,,,,,,,,,,,:::,,,,,,,,,,,,,,,,,,,Y', // 17
    'Y,,,,,,,,,,,,,,,,,,:::,TTT,TTTT,,,,,,,,,,Y', // 18 牧场三幼龙围栏 (23..31,18..22)
    'Y,%%%%,N,,,,,,,,,,,:::,T.......T,,,,,,,,,Y', // 19 (2..5,19..21) 12格菜地, (7,19) 出货箱 shipping_bin
    'Y,%%%%,,,,,~~~~,,,,:::,T.......T,,,,,,,,,Y', // 20 (10..15,20..23) 绿洲钓鱼池塘
    'Y,%%%%,,,,~~~~~~,,,:::,T.......T,,#####,,Y', // 21 (34..38,21..24) 南侧老灯小屋
    'Y,,,,,,,,,~~~~~~,,,:::,TTTT,TTTT,,#####,,Y', // 22
    'Y,,,,,,,,,,~~~~,,,,:::,,,,,,,,,,,,#####,,Y', // 23
    'Y,,,,,,,,,,,,,,,,,,:::,,,,,,,,,,,,##E##,,Y', // 24 (36,24) 老灯小屋门口
    'Y,,,,,,,,,,,,,,,,,,:::,,,,,,,,,,,,,,,,,,,Y', // 25
    'YYYYYYYYYYYYYYYYYY:::YYYYYYYYYYYYYYYYYYYYY', // 26 南出口 (18..20,26) 通往南芦苇浅滩 reedlake
  ],
  zones: [
    { x0: 1, y0: 0, x1: 17, y1: 10, name: '落日镇车站与杂货广场' },
    { x0: 21, y0: 1, x1: 40, y1: 10, name: '大酒馆与警长署东街' },
    { x0: 1, y0: 12, x1: 17, y1: 25, name: '玩家牧场小屋、菜地与绿洲池塘' },
    { x0: 21, y0: 12, x1: 40, y1: 25, name: '棉婶牧场、三幼龙栏与南侧老灯小屋' },
  ],
  edges: {
    up: { to: 'backhill', x: 17, y: 26 },
    left: { to: 'westwood', x: 34, y: 12 },
    down: { to: 'reedlake', x: 18, y: 1 },
    right: { to: 'wild1', x: 1, y: 10 },
  },
  warps: [
    { x: 19, y: 4, to: 'tower', tx: 19, ty: 20, dir: 'up' },
    { x: 20, y: 4, to: 'tower', tx: 20, ty: 20, dir: 'up' },
    { x: 27, y: 7, to: 'b1', tx: 2, ty: 2, dir: 'down' },
    { x: 36, y: 7, to: 'tower', tx: 5, ty: 19, dir: 'up' },
    { x: 25, y: 14, to: 'tower', tx: 16, ty: 20, dir: 'up' },
  ],
  doors: [
    { x: 31, y: 0, to: 'backhill', tx: 17, ty: 26, dir: 'up' },
    { x: 32, y: 0, to: 'backhill', tx: 18, ty: 26, dir: 'up' },
    { x: 0, y: 10, to: 'westwood', tx: 34, ty: 12, dir: 'left' },
    { x: 0, y: 11, to: 'westwood', tx: 34, ty: 13, dir: 'left' },
    { x: 18, y: 26, to: 'reedlake', tx: 17, ty: 1, dir: 'down' },
    { x: 19, y: 26, to: 'reedlake', tx: 18, ty: 1, dir: 'down' },
    { x: 20, y: 26, to: 'reedlake', tx: 19, ty: 1, dir: 'down' },
    { x: 41, y: 10, to: 'wild1', tx: 1, ty: 10, dir: 'right' },
    { x: 41, y: 11, to: 'wild1', tx: 1, ty: 11, dir: 'right' },
  ],
  trees: [
    { x: 1, y: 17, kind: 'oak' },
    { x: 17, y: 23, kind: 'pine' },
    { x: 22, y: 23, kind: 'oak' },
    { x: 39, y: 17, kind: 'cycad' },
  ],
  lights: [
    { x: 8, y: 8, kind: 'lamp', r: 42 },
    { x: 17, y: 8, kind: 'lamp', r: 42 },
    { x: 21, y: 8, kind: 'lamp', r: 42 },
    { x: 32, y: 8, kind: 'lamp', r: 42 },
    { x: 18, y: 15, kind: 'lamp', r: 42 },
    { x: 31, y: 15, kind: 'lamp', r: 42 },
  ],
  houses: [
    { look: 'locomotive', x: 2, y: 0, w: 3, h: 2 },
    { look: 'station', x: 2, y: 2, w: 7, h: 6 },
    { look: 'store_front', x: 10, y: 2, w: 7, h: 6, shop: 'cart' },
    { look: 'tavern', x: 22, y: 1, w: 10, h: 7 },
    { look: 'sheriff', x: 33, y: 2, w: 8, h: 6 },
    { look: 'stable', x: 1, y: 10, w: 6, h: 5 },
    { look: 'post_front', x: 9, y: 10, w: 6, h: 5 },
    { look: 'ranch_house', x: 22, y: 10, w: 8, h: 5 },
    { look: 'barn', x: 32, y: 10, w: 5, h: 5, shop: 'ranch_barn' },
    { look: 'deng_hut', x: 34, y: 20, w: 5, h: 5 },
  ],
  npcs: [
    { id: 'xiaoman', x: 8, y: 9, dir: 'left', talk: 'route1.xiaoman' },
    { id: 'atuo', x: 12, y: 10, dir: 'left', talk: 'route1.atuo' },
    { id: 'maisui', x: 16, y: 10, dir: 'left', talk: 'b1.maisui' },
    { id: 'jiutong', x: 19, y: 12, dir: 'up', talk: 'b1.jiutong' },
    { id: 'laojiang', x: 34, y: 11, dir: 'left', talk: 'tower.laojiang' },
    { id: 'chengtuo', x: 38, y: 11, dir: 'left', talk: 'route1.chengtuo' },
  ],
  objects: [
    { x: 6, y: 7, text: '落日镇大钟车站：每日清晨蒸汽机车鸣笛停靠，沿着月台往东可接通支线列车。' },
    { x: 13, y: 7, run: 'shop.window', args: { shop: 'cart' } },
    { x: 12, y: 8, text: '站前杂货与铁壶咖啡摊：现磨黑咖、菜籽和麻绳套索样样都有。' },
    { x: 18, y: 4, text: '北面牌坊写着：落日镇公所 · 东厢育龙马厩合院。' },
    { x: 27, y: 8, text: '红瓦大酒馆门廊：往下就是麦穗与九筒守着的地下老银矿热汤夜市。' },
    { x: 31, y: 2, text: '北山路牌：往北翻过山道直通后山松林与雾气汤泉。' },
    { x: 2, y: 9, text: '西河路牌：顺着大道往西走就能进西河湾古苏铁秘林。' },
    { x: 17, y: 24, text: '南渡路牌：沿着十字大道往南直通南芦苇浅滩与篝火渡口。' },
    { x: 34, y: 8, run: 'route1.bundles' },
    { x: 39, y: 9, text: '东门路牌：前去红砂牧道 · 苏铁草甸（野生恐龙出没，小心风沙）。' },
    { x: 4, y: 14, kind: 'bed', run: 'tower.rest', text: '推门回小屋木床歇息一宿，结算今天出货箱银元并迎来清晨 06:00。' },
    { x: 12, y: 14, text: '落日镇邮局信箱：白砚给小满寄来的白垩潮汐画稿就从这儿收发。' },
    { x: 34, y: 14, run: 'shop.window', args: { shop: 'ranch_barn' } },
    { x: 33, y: 15, text: '牧场干草谷仓：可买菜籽与麻绳套索，也能照料留棚幼龙。' },
    { x: 7, y: 19, kind: 'shipping_bin', run: 'farm.shipBox', text: '木制出货箱：把收获的作物、河鲜和山货放进去，夜里睡醒就会结清银元。' },
    { x: 9, y: 21, text: '绿洲老柳池塘：水清草深，切出竹钓竿就能碰上四季河鲜与暗河菊石。' },
    { x: 9, y: 18, run: 'route1.chair' },
    { x: 25, y: 19, run: 'ranch.starter.parasaur' },
    { x: 27, y: 19, run: 'ranch.starter.spino' },
    { x: 29, y: 19, run: 'ranch.starter.tapejara' },
    { x: 36, y: 24, text: '南侧老灯小屋：门前晒着几片古老羊齿蕨标本，屋里常点着防潮矿灯。' },
    { x: 4, y: 1, run: 'route1.train' },
    { x: 38, y: 10, run: 'route1.shuttle' },
  ],
  triggers: [],
});

export const tower = defineMap({
  id: 'tower',
  name: '落日镇 · 镇公所与驯龙马厩合院',
  biome: 'courtyard',
  borderBiome: 'forest',
  bg: 'lawn',
  music: 'town',
  void: '#4a3828',
  // 40 列 × 23 行室外木栏合院（彻底废弃写字楼）
  rows: [
    'WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW', // 0
    'wHwwHwwHwwwwWwHwwHwwwHwwHwwHwwwwwHwwwwww', // 1
    'P.....U.....W.SSSS.PP......K..........SP', // 2
    '............W...........................', // 3
    '.Tb..N......W.TbbbT..::::::..T..T.......', // 4  (15..17,4) 三只幼龙暖栏
    '.h..........W........::::::..h..h.......', // 5
    '............W........::::::.............', // 6
    '.N..........W..TT....::::::.............', // 7
    '............W........::::::.......TT....', // 8
    '............W......P....................', // 9
    'P...........W.......P..................P', // 10
    '............W...........................', // 11
    '............W...........P..........P....', // 12
    '............WWWWEEEEWWWWWWWW............', // 13
    'Pqqqqq.....PwHwwEwwwwbwwwwbw............', // 14  (16,14) 下老银矿酒窖 b1; (18,14) 委托板; (22,14) 月历
    '.q.T.q......P..............P...::::::...', // 15
    '.q.T...........................::::::...', // 16
    '.q...q.............TT..........:.TT.:...', // 17
    '.qqqqq.........................::::::...', // 18
    '...............................::::::...', // 19
    '.U..SS..SS..P.....::::.....PP..........P', // 20
    'P.................:==:..........P......P', // 21  (19,21)(20,21) 南门回 route1
    'WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW', // 22
  ],
  zones: [
    { x0: 1, y0: 1, x1: 11, y1: 12, name: '镇公所警长值守厢' },
    { x0: 13, y0: 1, x1: 21, y1: 12, name: '棉婶东厢幼龙暖棚' },
    { x0: 22, y0: 1, x1: 38, y1: 12, name: '驯龙沙圈与修缮公示区' },
    { x0: 12, y0: 13, x1: 27, y1: 21, name: '驿站前院与酒窖梯口' },
  ],
  warps: [
    { x: 16, y: 14, to: 'b1', tx: 2, ty: 2, dir: 'down' },
    { x: 19, y: 21, to: 'route1', tx: 19, ty: 5, dir: 'down' },
    { x: 20, y: 21, to: 'route1', tx: 20, ty: 5, dir: 'down' },
  ],
  npcs: [
    { id: 'laojiang', x: 5, y: 5, dir: 'down', talk: 'tower.laojiang' },
    { id: 'mianshen', x: 16, y: 6, dir: 'down', talk: 'tower.mianshen' },
  ],
  objects: [
    { x: 15, y: 4, run: 'ranch.starter.parasaur' },
    { x: 16, y: 4, run: 'ranch.starter.spino' },
    { x: 17, y: 4, run: 'ranch.starter.tapejara' },
    { x: 14, y: 2, text: '木棚黑板：小副栉龙 / 小棘龙 / 小古神翼龙，挑定了一起往西门绿洲踏步吧。' },
    { x: 6, y: 2, text: '失物招领木架：在镇外捡着旧铁牌、裂罗盘，交给警长老姜记账兑银元。' },
    { x: 18, y: 14, run: 'lobby.board' },
    { x: 22, y: 14, run: 'lobby.calendar' },
    { x: 29, y: 4, run: 'route1.bundles' },
    { x: 30, y: 4, text: '落日镇六大社区修缮工程图板：齐心修通驿道、大灶台与灌溉渠。' },
    { x: 34, y: 17, kind: 'bed', run: 'tower.rest', text: '干净干草铺就的驿站歇脚木床，躺上去睡一觉就能结算今日出货箱并迎来明早 06:00。' },
  ],
  trees: [
    { x: 24, y: 3, kind: 'oak' },
    { x: 36, y: 3, kind: 'pine' },
    { x: 10, y: 18, kind: 'oak' },
  ],
  lights: [
    { x: 5, y: 2, kind: 'lamp', r: 44 },
    { x: 16, y: 2, kind: 'lamp', r: 42 },
    { x: 18, y: 14, kind: 'lamp', r: 42 },
    { x: 34, y: 16, kind: 'lamp', r: 40 },
  ],
  furnishings: [
    { x: 3, y: 1, kind: 'window' },
    { x: 3, y: 2, kind: 'sunbeam' },
    { x: 8, y: 1, kind: 'wanted' },
    { x: 4, y: 3, kind: 'desk' },
    { x: 10, y: 2, kind: 'bookshelf' },
    { x: 2, y: 10, kind: 'plant' },
    { x: 32, y: 15, kind: 'screen' },
  ],
  triggers: [
    { x: 19, y: 21, run: 'ranch.exit_check' },
    { x: 20, y: 21, run: 'ranch.exit_check' },
  ],
});

export const b1 = defineMap({
  id: 'b1',
  name: '老银矿酒窖 · 地下热汤夜市街',
  biome: 'cellar',
  borderBiome: 'interior',
  floorStyle: 'wood',
  northWall: 'tavern',
  bg: 'office',
  music: 'town',
  void: '#120d0a',
  // 24 列 × 14 行 Cutaway 暗场切面多分区精装酒馆（保持 (2,1) 梯口、(4,2)/(10,2)/(15,2) 镇民与柜台、(7,7)(8,6) 坐标不变）
  rows: [
    'XWWWWWWWWWWWWWWWWWWXXXXX', // 0  Cutaway 北墙与东侧暗场
    'XwwEwwwwwwwwwwwwwwwXXXXX', // 1  (2,1) 木梯回 tower
    'XooooooooooooooooooXXXXX', // 2  (4,2)麦穗 (10,2)小满 (15,2)九筒
    'XooottttooytoootvtoXXXXX', // 3  (4,3)灶台窗口 (10,3)草茶摊窗口 (15,3)九筒杂货窗口
    'XooooooooooooooooooooWXX', // 4  东侧扩展卡牌酒廊包厢
    'XooJooo======ooooooooWXX', // 5  中轴红金编织地毯 '='
    'Xootoot======tootootoWXX', // 6  (8,6) 阿拓桌边歇脚
    'Xoooooo======ooooooooWXX', // 7  (7,7) 石头躲雨桌
    'Xootoot======tootootoWXX', // 8
    'XooooooooooooooooooooWXX', // 9
    'XXooooooooooooooWWWWWWXX', // 10 南西暖火壁炉客厅，东南 L 型切角留暗场 'X'
    'XXoo===oooo===ooXXXXXXXX', // 11
    'XXWWWWWWWWWWWWWWXXXXXXXX', // 12
    'XXXXXXXXXXXXXXXXXXXXXXXX', // 13
  ],
  warps: [
    { x: 2, y: 1, to: 'tower', tx: 16, ty: 15, dir: 'down' },
  ],
  lights: [
    { x: 4, y: 2, kind: 'torch', color: '#ff9640', r: 46 },
    { x: 10, y: 2, kind: 'lamp', r: 40 },
    { x: 16, y: 2, kind: 'lamp', r: 40 },
    { x: 8, y: 10, kind: 'fireplace', color: '#ff8a30', r: 58 },
  ],
  furnishings: [
    { x: 6, y: 0, kind: 'window' },
    { x: 6, y: 2, kind: 'sunbeam' },
    { x: 13, y: 0, kind: 'window' },
    { x: 13, y: 2, kind: 'sunbeam' },
    { x: 8, y: 1, kind: 'painting' },
    { x: 3, y: 3, kind: 'bar' },
    { x: 4, y: 1, kind: 'bottle_shelf' },
    { x: 15, y: 1, kind: 'shelf' },
    { x: 6, y: 6, kind: 'card_table' },
    { x: 13, y: 6, kind: 'card_table' },
    { x: 7, y: 10, kind: 'fireplace' },
    { x: 18, y: 4, kind: 'barrels' },
    { x: 18, y: 8, kind: 'plant' },
    { x: 5, y: 4, kind: 'stool' },
    { x: 11, y: 4, kind: 'stool' },
  ],
  npcs: [
    { id: 'maisui', x: 4, y: 2, dir: 'down', talk: 'b1.maisui' },
    { id: 'xiaoman', x: 10, y: 2, dir: 'down', talk: 'b1.xiaoman' },
    { id: 'jiutong', x: 15, y: 2, dir: 'down', talk: 'b1.jiutong' },
  ],
  objects: [
    { x: 4, y: 3, run: 'shop.window', args: { shop: 'inn_stove' } },
    { x: 10, y: 3, run: 'shop.window', args: { shop: 'tea_stall' } },
    { x: 15, y: 3, run: 'shop.window', args: { shop: 'mart' } },
    { x: 16, y: 3, run: 'b1.mart' },
    { x: 6, y: 3, text: '铜锅底下炭火劈啪作响，锅沿贴着麦穗手写木牌：热汤先付钱，欠账先剥果。' },
    { x: 18, y: 9, text: '酒窖壁炉旁堆着百年橡木桶，冬天下雪大伙爱挤在绿呢牌桌边喝汤打牌。' },
  ],
  triggers: [],
});
