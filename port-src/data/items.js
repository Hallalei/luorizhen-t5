export const ITEMS = {
  // 种子（落日杂货铺与牧场货棚售卖）
  s_parsnip: { name: '防风草籽', k: 'seed', price: 20, crop: 'parsnip', iconIdx: 4 },
  s_onion: { name: '小葱种子', k: 'seed', price: 40, crop: 'onion', iconIdx: 4 },
  s_herb: { name: '香菜种子', k: 'seed', price: 30, crop: 'herb', iconIdx: 4 },
  s_radish: { name: '白萝卜种子', k: 'seed', price: 60, crop: 'radish', iconIdx: 4 },
  s_tomato: { name: '番茄种子', k: 'seed', price: 100, crop: 'tomato', iconIdx: 4 },
  s_chili: { name: '辣椒种子', k: 'seed', price: 120, crop: 'chili', iconIdx: 4 },
  s_mint: { name: '薄荷种子', k: 'seed', price: 150, crop: 'mint', iconIdx: 4 },
  s_pumpkin: { name: '南瓜种子', k: 'seed', price: 150, crop: 'pumpkin', iconIdx: 4 },
  s_sun: { name: '向日葵种子', k: 'seed', price: 80, crop: 'sunflower', iconIdx: 4 },
  s_berry: { name: '草莓种子', k: 'seed', price: 200, crop: 'berry', iconIdx: 4 },
  s_coffee: { name: '咖啡树苗', k: 'seed', price: 600, crop: 'bean', iconIdx: 4 },

  // 自种作物
  parsnip: { name: '防风草', k: 'crop', sell: 45, giftable: true, iconIdx: 8, desc: '自己种下的清甜防风草，四天就能拔出饱满块根。' },
  onion: { name: '小葱', k: 'crop', sell: 60, giftable: true, iconIdx: 8, desc: '自己种的新鲜小葱，老矿井灶台下汤少不了这一把葱花。' },
  herb: { name: '香菜', k: 'crop', sell: 40, giftable: true, iconIdx: 8, desc: '自己种的香菜，气味很冲，爱吃的人离老远就闻得出来。' },
  radish: { name: '白萝卜', k: 'crop', sell: 110, giftable: true, iconIdx: 8, desc: '水灵灵的大白萝卜，炖进老汤锅里最吸油水。' },
  tomato: { name: '番茄', k: 'crop', sell: 180, giftable: true, iconIdx: 9, desc: '晒饱落日阳光的红番茄，切开沙瓤甜得直冒汁。' },
  chili: { name: '红辣椒', k: 'crop', sell: 230, giftable: true, iconIdx: 9, desc: '晒得红亮亮的边疆辣子，麦穗的辣炖肉离了它就少半条魂。' },
  mint: { name: '薄荷叶', k: 'crop', sell: 120, giftable: true, iconIdx: 8, desc: '绿洲水边剪的清凉薄荷，掐了过两天还能再冒新芽。' },
  pumpkin: { name: '大南瓜', k: 'crop', sell: 300, giftable: true, iconIdx: 9, desc: '只有秋天才熟透的金黄大南瓜，棉婶拿它熬汤能暖一宿。' },
  sunflower: { name: '向日葵', k: 'crop', sell: 150, giftable: true, iconIdx: 5, desc: '夏天对着日头开的向日葵，小满总爱拿它当画画的参照。' },
  berry: { name: '红草莓', k: 'crop', sell: 420, giftable: true, iconIdx: 9, desc: '只有春天结的甜草莓，整个落日镇没谁会嫌弃。' },
  bean: { name: '深烘咖啡豆', k: 'crop', sell: 260, giftable: true, iconIdx: 6, desc: '自家晒干的咖啡豆，老姜值夜班全靠它磨粉顶着。' },

  // 镇上铺子卖的吃食与特产（送礼或路上垫肚子）
  stew_meat: { name: '红辣炖肉', k: 'food', price: 90, shop: 'inn_stove', giftable: true, iconIdx: 9, desc: '麦穗大铜锅慢炖的辣肉块，端上桌还冒着热辣白气。' },
  bean_roast: { name: '焦香烤豆子', k: 'food', price: 40, shop: 'inn_stove', giftable: true, iconIdx: 7, desc: '铁锅干焙的咸香豆子，九筒洗牌时手里离不了的零嘴。' },
  roasted_peas: { name: '烤豌豆', k: 'food', price: 35, shop: 'inn_stove', giftable: true, iconIdx: 7, desc: '炭火砂锅翻炒得香脆的烤豌豆，揣兜里边走边嚼也适合送邻里。' },
  mint_tea: { name: '蜂蜜草本茶', k: 'food', price: 60, shop: 'tea_stall', giftable: true, iconIdx: 6, desc: '用温热水泡开的蜂蜜草茶，喝一口浑身松快。' },
  sour_tea: { name: '无糖柠檬茶', k: 'food', price: 50, shop: 'tea_stall', giftable: true, iconIdx: 6, desc: '一点糖没放的冰柠檬茶，酸得直激灵。' },
  hard_biscuit: { name: '耐嚼全麦饼', k: 'food', price: 35, shop: 'mart', giftable: true, iconIdx: 7, desc: '走镖人揣在马鞍袋里的干粮硬饼，顶饿又耐放。' },
  cactus_fruit: { name: '烤仙人掌果', k: 'food', price: 55, shop: 'mart', giftable: true, iconIdx: 9, desc: '火炭上滚过一圈的红果子，剥开焦皮里头甜津津的。' },
  black_coffee: { name: '手磨黑咖啡', k: 'food', price: 80, shop: 'cart', giftable: true, iconIdx: 6, desc: '不加糖也不加奶的黑咖啡，苦得发亮，最提神。' },
  ice_coffee: { name: '双份冰黑咖', k: 'food', price: 110, shop: 'cart', giftable: true, iconIdx: 6, desc: '加倍浓度的冰镇黑咖啡，工棚里赶图纸全凭这一口。' },
  salt_fish: { name: '白盐烤咸鱼', k: 'food', price: 70, shop: 'hk_qbl', giftable: true, iconIdx: 10, desc: '白盐湾海风晾晒后炭烤的咸鱼干，越嚼越香。' },
  shell_soup: { name: '热海贝汤', k: 'food', price: 85, shop: 'hk_qbl', giftable: true, iconIdx: 10, desc: '白盐湾刚捞的鲜贝煮成的浓白热汤，鲜掉眉毛。' },
  cycad_fruit: { name: '干苏铁果', k: 'food', price: 75, shop: 'sz_czf', giftable: true, iconIdx: 11, desc: '老山林里收的干苏铁果，古时候食草巨龙也爱啃。' },
  snow_bamboo: { name: '竹筒雪水茶', k: 'food', price: 65, shop: 'sz_czf', giftable: true, iconIdx: 6, desc: '千层峡高崖积雪化水泡的山茶，清冽透心。' },

  // 对战携带物品（有 use 字段）
  coffee: { name: '热黑咖啡', k: 'battle', price: 300, use: 'heal', amount: 20, shop: 'mart', iconIdx: 6, desc: '铁壶煮出来的热黑咖，喂伙伴喝一口，立刻回复 20 点体力。' },
  espresso: { name: '浓煎苦咖', k: 'battle', price: 700, use: 'heal', amount: 60, shop: 'mart', iconIdx: 6, desc: '熬得发黑的一小杯浓汁，苦得直咧嘴，回复 60 点体力。' },
  reboot: { name: '苏铁醒神果', k: 'battle', price: 250, use: 'cure', shop: 'mart', iconIdx: 11, desc: '嚼着清凉刺鼻的干果子，惊厥、蛰眠这些迷糊劲当场就好。' },
  retro: { name: '麻绳套索', k: 'battle', price: 200, use: 'catch', ball: 1, shop: 'mart', iconIdx: 2, desc: '在荒野甩向野生恐龙，套稳了就能结交成伙伴。对手越累越好套。' },
  sz_bank: { name: '风干牛肉干', k: 'battle', price: 1800, use: 'heal', amount: 100, shop: 'sz_spot', giftable: true, iconIdx: 7, desc: '一大块风干咸牛肉，嚼劲十足，能帮伙伴回满 100 点体力。' },
  sz_ball: { name: '牛皮硬套索', k: 'battle', price: 900, use: 'catch', ball: 1.6, shop: 'sz_spot', iconIdx: 2, desc: '老牛皮拧成的结实绳索，甩得远、扣得稳，比麻绳套索好套得多。' },

  // 绿洲河鲜与活化石（钓鱼所得）
  f_crucian: { name: '绿洲鲫鱼', k: 'fish', sell: 60, giftable: true, iconIdx: 10, desc: '落日镇河湾里最常见的小鱼，一年四季都能钓上来。' },
  f_grass: { name: '大草鱼', k: 'fish', sell: 90, giftable: true, iconIdx: 10, desc: '白天在水草边游，个头沉，收线时力气可不小。' },
  f_minnow: { name: '小白条', k: 'fish', sell: 40, giftable: true, iconIdx: 10, desc: '大清早才浮上水面的小鱼，成群结队转圈。' },
  f_loach: { name: '泥鳅', k: 'fish', sell: 110, giftable: true, iconIdx: 10, desc: '只有下雨天才从河底泥缝里钻出来，滑溜得很。' },
  f_carp: { name: '红尾鲤', k: 'fish', sell: 130, giftable: true, iconIdx: 10, desc: '春秋两季才见得着的肥鲤鱼，鳞片亮闪闪的。' },
  f_mandarin: { name: '石斑鳜', k: 'fish', sell: 260, giftable: true, iconIdx: 10, desc: '只有春天河水暖了才肯咬钩，灶台老饕见了眼睛直放光。' },
  f_shrimp: { name: '绿洲河虾', k: 'fish', sell: 80, giftable: true, iconIdx: 10, desc: '春夏天蹲在芦苇根底下的青壳河虾，油炸或喂幼龙都香。' },
  f_crayfish: { name: '红壳螯虾', k: 'fish', sell: 150, giftable: true, iconIdx: 10, desc: '夏天傍晚和夜里才爬上岸边石缝的硬壳大虾。' },
  f_snail: { name: '石螺', k: 'fish', sell: 50, giftable: true, iconIdx: 10, desc: '夏天贴在河滩石头上的小螺，一摸一大把。' },
  f_perch: { name: '金鲈鱼', k: 'fish', sell: 200, giftable: true, iconIdx: 10, desc: '只有秋天才肥的金纹鲈鱼，清炖最鲜。' },
  f_crab: { name: '河蟹', k: 'fish', sell: 280, giftable: true, iconIdx: 10, desc: '秋天傍晚才横着爬出来的河蟹，钳子可凶。' },
  f_gar: { name: '雀鳝幼鱼', k: 'fish', sell: 220, giftable: true, iconIdx: 10, desc: '继承了白垩纪古鱼骨鳞的凶猛猎手，夏秋夜里才出来游猎。' },
  f_silver: { name: '银鱼', k: 'fish', sell: 160, giftable: true, iconIdx: 10, desc: '只有冬天才游到浅水区的透明银鱼，细得像一根银针。' },
  f_ammonite: { name: '旋纹活菊石', k: 'fish', sell: 320, giftable: true, iconIdx: 10, desc: '顺着白垩纪地下水脉溜进绿洲的带壳头足小生灵，白砚看得比金子还重。' },
  f_ice: { name: '冰鳞古鱼', k: 'fish', sell: 600, giftable: true, iconIdx: 10, desc: '鳞片像薄冰透光，传说只在冬夜飘雪时肯露头。' },
  j_rope: { name: '泡烂的旧绳结', k: 'junk', sell: 5, giftable: true, iconIdx: 2, desc: '河底钩上来的断绳结，不知哪年谁掉进水里的。' },
  j_tin: { name: '瘪铁皮罐头', k: 'junk', sell: 10, giftable: true, iconIdx: 11, desc: '锈得看不出字样的老铁皮罐，拿去当废铁都不太值钱。' },

  // 荒原拾荒与失物
  w_flower: { name: '野向日葵', k: 'find', sell: 40, giftable: true, iconIdx: 5, desc: '春天风里开得泼辣的小野花，晒干了还能夹进龙谱里。' },
  w_clover: { name: '四叶苜蓿', k: 'find', sell: 150, giftable: true, iconIdx: 5, desc: '春天草滩上难得摸到一株的幸运草，谁收到都欢喜。' },
  w_lotus: { name: '脆莲蓬', k: 'find', sell: 70, giftable: true, iconIdx: 8, desc: '夏天绿洲池塘边摘下来的青莲蓬。' },
  w_amber: { name: '亮琥珀块', k: 'find', sell: 160, giftable: true, iconIdx: 11, desc: '裹着远古松脂的小块琥珀，对着太阳看里面还封着半片蕨叶。' },
  w_chestnut: { name: '毛栗子', k: 'find', sell: 60, giftable: true, iconIdx: 9, desc: '秋天山坡树底下捡的油栗子，搁炭火边一烤就崩开。' },
  w_ginkgo: { name: '蕨叶标本', k: 'find', sell: 30, giftable: true, iconIdx: 8, desc: '压得平平整整的古老羊齿蕨叶，老灯最爱夹在笔记里。' },
  w_pine: { name: '干松果', k: 'find', sell: 40, giftable: true, iconIdx: 11, desc: '冬天枯草边捡的硬松果，丢进灶膛能烧好一阵。' },
  w_plum: { name: '寒腊梅', k: 'find', sell: 90, giftable: true, iconIdx: 5, desc: '寒冬腊月里照样开花的一小枝黄梅花，香味冷冽。' },
  hk_shell: { name: '白盐古螺壳', k: 'find', sell: 60, giftable: true, iconIdx: 11, desc: '白垩浅海滩退潮后留在白盐沙上的旋纹海螺壳。' },
  l_badge: { name: '落灰旧铁牌', k: 'lost', iconIdx: 11, desc: '不知哪位镖客或巡牧人掉在路边的铁牌，交给镇公所的老姜。' },
  l_compass: { name: '裂面小罗盘', k: 'lost', iconIdx: 11, desc: '指针老是被琥珀岩层带偏的小罗盘，交给镇公所的老姜。' },
  l_scarf: { name: '褪色三角巾', k: 'lost', iconIdx: 5, desc: '挂在灌木枝头上的一块旧布巾，交给镇公所的老姜。' },
};

for (const id in ITEMS) {
  const it = ITEMS[id];
  if (!it.desc) it.desc = it.k === 'seed' ? '种在牧场菜地或屋檐花盆里，按时浇水就能收成。' : '';
}

export const GOOD_KIND = {
  seed: '菜籽',
  crop: '收成',
  food: '吃食',
  fish: '河鲜',
  find: '野采',
  lost: '失物',
  junk: '杂物',
  battle: '行囊物',
};

export const CROPS = {
  parsnip: { seed: 's_parsnip', days: 4, in: [0, 1, 2], pot: true, color: '#f0d898', shape: 'root', propRow: 0 },
  onion: { seed: 's_onion', days: 2, in: [0, 1, 2], pot: true, color: '#58b868', shape: 'leaf' },
  herb: { seed: 's_herb', days: 2, in: [0, 2], pot: true, color: '#7ac85a', shape: 'leaf' },
  radish: { seed: 's_radish', days: 3, in: [2], pot: true, color: '#f4f4f0', shape: 'root' },
  tomato: { seed: 's_tomato', days: 3, in: [0, 1], color: '#e84838', shape: 'fruit' },
  chili: { seed: 's_chili', days: 4, in: [1, 2], color: '#d82a2a', shape: 'fruit', propRow: 3 },
  mint: { seed: 's_mint', days: 3, again: 2, in: [0, 1], pot: true, color: '#4ad0a0', shape: 'leaf' },
  pumpkin: { seed: 's_pumpkin', days: 5, in: [2], color: '#f09030', shape: 'ground', propRow: 2 },
  sunflower: { seed: 's_sun', days: 4, in: [1], pot: true, color: '#f8d030', shape: 'flower', propRow: 1 },
  berry: { seed: 's_berry', days: 5, in: [0], pot: true, color: '#f04868', shape: 'ground' },
  bean: { seed: 's_coffee', days: 7, again: 2, in: [0, 1, 2], color: '#a03a2a', shape: 'fruit' },
};

export const TOOLS = {
  hoe: { id: 'hoe', name: '铁锄头', k: 'tool', iconIdx: 0, desc: '对着农田草地挥下去，翻出松软耕土好撒籽。' },
  can: { id: 'can', name: '铜水壶', k: 'tool', iconIdx: 1, maxWater: 20, desc: '舀水塘清水的铜壶，浇透湿土才能让菜芽每天往上窜。' },
  lasso: { id: 'lasso', name: '驯龙套索', k: 'tool', iconIdx: 2, itemId: 'retro', desc: '甩向野龙的麻绳套索，也能检查身边伙伴的精气神。' },
  rod: { id: 'rod', name: '竹钓竿', k: 'tool', iconIdx: 3, desc: '在绿洲鱼塘或白盐海边抛竿，钓鱼看水花节奏收线。' },
};

export const INITIAL_HOTBAR = [
  { kind: 'tool', id: 'hoe', name: '铁锄头', iconIdx: 0 },
  { kind: 'tool', id: 'can', name: '铜水壶', iconIdx: 1 },
  { kind: 'item', id: 'retro', name: '麻绳套索', iconIdx: 2 },
  { kind: 'tool', id: 'rod', name: '竹钓竿', iconIdx: 3 },
  { kind: 'item', id: 's_parsnip', name: '防风草籽', iconIdx: 4 },
  { kind: 'item', id: 'w_flower', name: '野向日葵', iconIdx: 5 },
  { kind: 'item', id: 'black_coffee', name: '手磨黑咖啡', iconIdx: 6 },
  { kind: 'item', id: 'roasted_peas', name: '烤豌豆', iconIdx: 7 },
];

export const STARTER_BAG = {
  coffee: 2,
  retro: 5,
  s_parsnip: 6,
  w_flower: 2,
  black_coffee: 1,
  roasted_peas: 2,
};

export const FISH = {
  f_crucian: { in: [0, 1, 2, 3], w: 30, hard: 1 },
  f_grass: { in: [0, 1, 2, 3], at: ['am', 'lunch', 'pm'], w: 20, hard: 2 },
  f_minnow: { in: [0, 1, 2, 3], at: ['early', 'am'], w: 25, hard: 1 },
  f_loach: { in: [0, 1, 2, 3], wx: ['rain'], w: 30, hard: 2 },
  f_carp: { in: [0, 2], w: 15, hard: 2 },
  f_mandarin: { in: [0], w: 8, hard: 3 },
  f_shrimp: { in: [0, 1], w: 18, hard: 1 },
  f_crayfish: { in: [1], at: ['dusk', 'night'], w: 18, hard: 2 },
  f_snail: { in: [1], w: 20, hard: 1 },
  f_perch: { in: [2], w: 12, hard: 3 },
  f_crab: { in: [2], at: ['dusk', 'night'], w: 10, hard: 3 },
  f_gar: { in: [1, 2], at: ['night'], w: 10, hard: 3 },
  f_silver: { in: [3], w: 18, hard: 2 },
  f_ammonite: { in: [0, 1, 2, 3], at: ['dusk', 'night'], wx: ['rain', 'wind'], w: 8, hard: 3 },
  f_ice: { in: [3], at: ['night'], wx: ['snow'], w: 12, hard: 3 },
  j_rope: { in: [0, 1, 2, 3], w: 5, hard: 1 },
  j_tin: { in: [0, 1, 2, 3], w: 4, hard: 1 },
};

export const FINDS = {
  season: [
    ['w_flower', 'w_flower', 'w_clover'],
    ['w_lotus', 'w_amber'],
    ['w_chestnut', 'w_ginkgo', 'w_ginkgo'],
    ['w_pine', 'w_plum'],
  ],
  lost: ['l_badge', 'l_compass', 'l_scarf'],
  spots: [
    [3, 16], [16, 17], [15, 24], [8, 24], [22, 17], [28, 24],
    [39, 16], [38, 19], [31, 16], [10, 17], [26, 24], [3, 24],
    [7, 23], [36, 17], [17, 21], [21, 20], [32, 23], [14, 17],
  ],
};

export const GEAR = {
  sprinkler: { name: '木槽引水渠', desc: '接通水渠以后，牧场菜地不用每天手工浇水了。', price: 1500 },
  cup: { name: '铜皮保温壶', desc: '每天第一杯热饮多回 2 格体力。' },
  card: { name: '灶台包饭牌', desc: '午饭和晚饭各自算一顿正经饭，一天能吃饱两回。' },
  scooter: { name: '驿站快靴', desc: '穿在脚上按住加速键，在荒原镇道跑得更快。' },
  dnd: { name: '安睡木牌', desc: '挂在腰上后，等级差太多的野生小龙不会主动扑上来。' },
  bed: { name: '行军折叠床', desc: '精力透支昏过去以后，第二天只扣 3 格体力。' },
};

export const OUTFITS = [
  { id: 'lanyard', name: '天蓝领巾', from: '下火车时随身系着', need: { start: true }, desc: '刚在落日镇月台下车时就系在脖子上的天蓝三角巾，一迎风就飘。' },
  { id: 'tee', name: '牧场格子衫', from: '行囊里自带的', need: { start: true }, desc: '背包底压着的一件洗软的格子衬衫，种地赶集穿它最利索。' },
  { id: 'detective', name: '铁星风衣', from: '断塔惊雷谷看客相赠', need: { badge: 'net' }, desc: '带着铜扣的短风衣，领口别着一颗风砂磨亮的铁星。' },
  { id: 'explorer', name: '帆布套索马甲', from: '棉婶翻箱底送的', need: { badge: 'short' }, desc: '石头穿小了的耐磨帆布马甲，缝着好几个能塞草籽和套索的大兜。' },
  { id: 'trainer', name: '淘金毡帽', from: '老灯旧箱里翻出来的', need: { flag: 'od_done' }, desc: '一顶压出折痕的宽边旧毡帽，正适合挡落日镇正午的烈日。' },
  { id: 'smart', name: '庆典红马褂', from: '九筒杂货铺', need: { buy: 3000 }, desc: '红呢子滚边的西部礼服，秋冬庆典上站台上最体面。' },
  { id: 'outdoor', name: '荒原鹿皮装', from: '秤砣转赠', need: { pit: 10 }, desc: '宽檐斗篷配鹿皮短袄，秤砣年轻时跑遍白盐湾穿的旧行头。' },
  { id: 'pr', name: '驿站信使衫', from: '小满缝制的', need: { later: true }, desc: '浅青布衫配斜挎牛皮信袋，跑长途传信轻快得很。' },
  { id: 'fire', name: '赤岩披肩', from: '铁桂工棚裁的', need: { later: true }, desc: '防火星溅射的厚火红帆布披肩，进熔岩窑最实用。' },
  { id: 'armor', name: '银马刺长袍', from: '回音谷留念', need: { later: true }, desc: '缀着一对旧银马刺的深色长袍，站在峡谷高处迎风作响。' },
];

export function outfitById(id) {
  return OUTFITS.find((o) => o.id === id) || OUTFITS[0];
}

export function outfitHow(o) {
  const n = o.need;
  if (n.start) return '打从踏进落日镇起就带在身上。';
  if (n.badge) return `赢下第 ${n.badge === 'net' ? 1 : 2} 座擂台星章后拿到。`;
  if (n.flag) return '在秋收驯龙祭集齐印章后拿到。';
  if (n.buy) return `攒够 ${n.buy} 银元去铺子买下。`;
  if (n.pit) return `收服满 ${n.pit} 种不同的恐龙后由老镖客转赠。`;
  return '后续边疆章节中解锁。';
}

export const SHOPS = {
  inn_stove: {
    name: '老矿井灶台',
    keeper: 'maisui',
    map: 'b1',
    win: [4, 3],
    back: [4, 4],
    date: true,
    label: '麦穗的老矿井灶台，大铜锅正咕嘟滚着浓汤',
    eat: ['喝一碗麦穗的大锅热汤？', '一碗西部大锅炖', true],
    sign: { at: [4, 1], text: '灶台', color: '#a84432', read: '木牌写着：老矿井灶台。热汤顶饿，欠账先干活。' },
    buys: { onion: 1.3, chili: 1.3, radish: 1.3, f_mandarin: 1.3, f_perch: 1.3 },
    add: [
      [['onion', 'chili'], 2, '麦穗抓起你带的小葱辣子切进锅里：「自家地里拔的，熬出来就是香！」'],
      [['fish'], 3, '麦穗掂掂你刚钓的鲜鱼：「扔进锅里提鲜，今天这碗算加菜。」'],
    ],
  },
  tea_stall: {
    name: '草本热茶摊',
    keeper: 'xiaoman',
    map: 'b1',
    win: [10, 3],
    back: [10, 4],
    date: true,
    cup: true,
    label: '灶台旁的草本茶柜，摆着薄荷叶和野蜜罐',
    eat: ['来一碗热蜂蜜草茶？', '一碗蜂蜜草茶'],
    sign: { at: [10, 1], text: '草茶', color: '#3b7a57', read: '木牌写着：现煮薄荷草茶，驱寒解乏，顺便借看龙谱草稿。' },
    buys: { mint: 1.4, berry: 1.3 },
    add: [[['mint'], 2, '小满顺手把你带的鲜薄荷叶拍碎丢进壶里：「这杯算你特调的！」']],
  },
  mart: {
    name: '九筒杂货铺',
    keeper: 'jiutong',
    map: 'b1',
    win: [15, 3],
    back: [15, 4],
    sign: { at: [15, 1], text: '杂货', color: '#6b4e8c', read: '木牌写着：菜籽、套索、热黑咖，童叟无欺（别信九筒洗的牌）。' },
    buys: { radish: 1.2, tomato: 1.3, f_crayfish: 1.3 },
  },
  cart: {
    name: '站前杂货与咖啡铺',
    keeper: 'atuo',
    map: 'route1',
    win: [13, 7],
    back: [13, 8],
    cup: true,
    label: '火车站前广场的咖啡杂货铺，炭炉正冒青烟',
    note: { at: [12, 8], text: '铺前黑板：早班黑咖啡，专治赶早车打盹与长途奔波。' },
    house: { look: 'store_front', at: [10, 2] },
    buys: { bean: { even: 1.6, odd: 1.2 }, parsnip: 1.3 },
  },
  ranch_barn: {
    name: '牧场干草谷仓',
    keeper: 'mianshen',
    map: 'route1',
    win: [34, 14],
    back: [34, 15],
    date: true,
    label: '棉婶照看的牧场谷仓，堆着麻绳、草籽和热麦饼',
    eat: ['在牧场棚里喝碗热麦糊吃块菜饼？', '一顿暖胃牧场饭', true],
    note: { at: [33, 15], text: '谷仓木牌：自家种的菜都能寄卖，想买套索和种子也尽管来。' },
    house: { look: 'barn', at: [32, 10] },
    buys: { pumpkin: 1.4, bean: { even: 1.2, odd: 1.6 }, f_grass: 1.2, f_carp: 1.2, parsnip: 1.2 },
    add: [[['tomato', 'pumpkin', 'parsnip'], 2, '棉婶接过你的菜切进炖锅：「自己种的东西，吃进肚里最踏实。」']],
  },
  hk_qbl: {
    name: '白盐海风汤铺',
    keeper: 'baiyan',
    map: 'hk_street',
    win: [10, 1],
    back: [10, 2],
    label: '断轨老街的敞棚鱼汤摊，海风里飘着贝肉鲜香',
    eat: ['来一碗白盐海贝汤？', '一碗白盐海贝汤', true],
    house: { look: 'qbl', at: [8, 0] },
    buys: { f_ammonite: 1.5, hk_shell: 1.4 },
  },
  sz_czf: {
    name: '千层前哨茶棚',
    keeper: 'tiegui',
    map: 'sz_street',
    win: [10, 1],
    back: [10, 2],
    label: '铁轨施工队搭在峡口的铁皮热茶棚，蒸气直往上冒',
    eat: ['来一碗热山茶配干粮？', '一顿前哨热饭', true],
    house: { look: 'czf', at: [8, 0] },
    buys: { w_amber: 1.4, w_ginkgo: 1.3 },
  },
  sz_spot: {
    name: '琥珀行商营帐',
    keeper: 'chengtuo',
    map: 'sz_market',
    sign: { at: [4, 1], text: '行商', color: '#c84a3a', read: '木牌写着：高崖深谷补给货，现钱现结，不赊账。' },
    stock: [
      ['coffee', 1200],
      ['espresso', 2800],
      ['reboot', 1000],
      ['retro', 800],
      ['sz_bank', 1800],
      ['sz_ball', 900],
    ],
  },
};

export function shopTable(key, picker) {
  const out = {};
  for (const id in SHOPS) {
    if (SHOPS[id][key] !== undefined) {
      out[id] = picker ? picker(SHOPS[id]) : SHOPS[id][key];
    }
  }
  return out;
}
