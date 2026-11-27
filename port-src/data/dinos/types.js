export const MOVE_TYPES = {
  strike: { name: '搏击', color: '#8c8c7a' },
  care: { name: '调息', color: '#7a9ab8' },
  thunder: { name: '落雷', color: '#3f7fd0' },
  sandstorm: { name: '沙暴', color: '#8a5cc8' },
  wildfire: { name: '野火', color: '#d0503a' },
  mudslide: { name: '泥洪', color: '#2fa57a' },
  rockfall: { name: '飞石', color: '#d0a02a' },
  scorch: { name: '酷暑', color: '#e07a3a' },
  crash: { name: '重撞', color: '#b08a3c' },
  roar: { name: '震吼', color: '#4a9ab0' },
};

export const LINES = {
  horn: { name: '角冠龙族', color: '#d0a02a' },
  sail: { name: '棘帆龙族', color: '#f0b030' },
  wing: { name: '翼龙族', color: '#40c8c0' },
  armor: { name: '甲龙族', color: '#3f7fd0' },
  feather_herb: { name: '羽草龙族', color: '#e0784a' },
  longneck: { name: '巨颈龙族', color: '#8a5cc8' },
  raptor: { name: '驰龙族', color: '#58c070' },
  dome: { name: '厚颅龙族', color: '#b08a3c' },
};

// 严格对齐 8×10 演化闭环（共 24 格非 1 项：每系克制 2 族、被 1 族扛；每族怕 2 系、扛 1 系）
export const TYPE_CHART = {
  thunder: { armor: 2, longneck: 2, dome: 0.5 },
  sandstorm: { wing: 2, dome: 2, horn: 0.5 },
  wildfire: { feather_herb: 2, raptor: 2, sail: 0.5 },
  mudslide: { armor: 2, longneck: 2, wing: 0.5 },
  rockfall: { horn: 2, wing: 2, raptor: 0.5 },
  scorch: { sail: 2, dome: 2, longneck: 0.5 },
  crash: { feather_herb: 2, raptor: 2, armor: 0.5 },
  roar: { horn: 2, sail: 2, feather_herb: 0.5 },
};

export function lineMult(moveType, line) {
  if (!moveType || moveType === 'strike' || moveType === 'care' || !line) return 1;
  const row = TYPE_CHART[moveType];
  return (row && row[line]) || 1;
}

export const COMMS = {
  diurnal: { name: '昼行彩视', color: '#d0a02a' },
  crepuscular: { name: '晨昏夜视', color: '#4a6ae0' },
  migratory: { name: '群居迁徙', color: '#58b868' },
  solitary: { name: '独行领地', color: '#c86048' },
};

export const STATUS = {
  stun: { name: '惊厥', short: '惊厥', color: '#7a7a8a' },
  drowse: { name: '蛰眠', short: '蛰眠', color: '#c8a040' },
};

export const FIELDS = {
  storm_marsh: {
    id: 'storm_marsh',
    name: '卡尼期雷暴泽',
    desc: '三叠纪强雷暴气压乱流，伙伴出招有三成概率被惊得打偏。使出「闭膜定神」可平息。',
    frightChance: 0.3,
  },
  tar_pit: {
    id: 'tar_pit',
    name: '莫里森沥青潭',
    desc: '黏稠沥青与流沙每回合末缠住我方一招两回合。提前裹上「泥壳护身」可防粘。',
    endTurnLock: 2,
    immuneMark: 'stock',
  },
  echo_canyon: {
    id: 'echo_canyon',
    name: '回音共鸣峡谷',
    desc: '岩壁低频回响震荡耳石，挨打时有三成概率陷入「惊厥」。喂「苏铁醒神果」可解。',
    hitStunChance: 0.3,
  },
  gastrolith_flat: {
    id: 'gastrolith_flat',
    name: '南洋杉胃石滩',
    desc: '粗硬针叶与苏铁难消化，回血招式要吞胃石磨两回合才生效。',
    healDelay: 2,
  },
  volcanic_rift: {
    id: 'volcanic_rift',
    name: '暗色岩火山裂谷',
    desc: '地裂热浪蒸腾体液，每回合末场上伙伴扣减十六分之一最大体力。',
    endTurnDrain: 1 / 16,
  },
  // 预留第 4 章黄金谷生态场地
  high_o2_fern: {
    id: 'high_o2_fern',
    name: '高氧蕨林',
    desc: '中生代高氧密林，暴击与野火势头更猛。',
    reserved: true,
  },
  polar_frost: {
    id: 'polar_frost',
    name: '极地雪林',
    desc: '高纬度寒风雪林，每回合考验恒温耐力。',
    reserved: true,
  },
  epoch_vortex: {
    id: 'epoch_vortex',
    name: '叠层风暴眼',
    desc: '三纪元地貌交错翻涌，考验全队临场应变。',
    reserved: true,
  },
};

export const MARKS = {
  stock: { name: '裹泥护身', short: '泥', color: '#5a8a3a', desc: '裹着干泥壳：五回合内全队招式不会被沥青或藤蔓缠住。' },
  leak: { name: '骨刺挂伤', short: '刺', color: '#c04848', desc: '被碎石棘刺擦伤：每回合末掉最大体力的十二分之一，用调息洗清可抖落。' },
  lowpower: { name: '慢息省劲', short: '省', color: '#3a8ab0', desc: '放慢呼吸节奏：五回合内全队招式少耗 1 点元气（最少耗 1 点）。' },
  heartbeat: { name: '林间喘息', short: '息', color: '#c8607a', desc: '踏稳步频喘气：四回合内每回合末场上伙伴多回 1 点元气。' },
};

export const VALUES = {
  predator: { name: '捕猎本能', value: '捕猎本能', line: '盯上羽草和奔跑的驰龙，扑起来格外凶狠。', desc: '对驰龙族、羽草龙族造成的伤害提高一成。' },
  endotherm: { name: '温血恒定', value: '温血恒定', line: '呼吸体温稳稳当当，刮沙也不眯眼，天冷也不犯困。', desc: '命中不会被降低，也不会陷入蛰眠。' },
  herd: { name: '结阵护幼', value: '结阵护幼', line: '自己退下来歇息前，总不忘回头护着接替上场的同伴。', desc: '主动换下场时，接替上场的伙伴回复一成体力。' },
  ambush: { name: '应激突袭', value: '应激突袭', line: '神经绷得像拉满的弓弦，一照面就先蹿出去了。', desc: '面对擂台主或荒野首领时，第一回合必定先出手。' },
  glutton: { name: '骨线暴长', value: '骨线暴长', line: '胃口好得惊人，刚吃饱没多久个头又窜一截。', desc: '打赢对局后多拿一成经验。' },
  cornered: { name: '困兽锁瞳', value: '困兽锁瞳', line: '越是退到悬崖边上，两只眼睛盯得越死。', desc: '体力低于三分之一时，使出的招式绝不落空。' },
};

export const ARCH = {
  free_range: { name: '荒野散牧', desc: '放归山野撒欢，借荒原风火之势。野火、泥洪招式伤害高一成；招式被缠住时多缠一回合。' },
  paddock: { name: '牧栏精饲', desc: '在牧栏细心补钙料、养得骨板厚实。护甲高一成；习惯指令，招式被缠住时少缠一回合。' },
};

export const SPIRITS = {
  brave: { name: '绝境反扑', line: '身边就剩这一只伙伴了，拼尽气力豁出去一搏！伤害翻倍！' },
  innov: { name: '奇招破局', line: '' },
  together: { name: '群龙齐心', line: '全队每只伙伴都上场顶过一阵，这一仗大伙齐心拿下！经验多两成！' },
};

export const CARDS = [
  { id: 'wind', name: '疾风掠影', short: '风', badges: 2, color: '#5ab4e8', boost: { spd: 1 }, desc: '亮出后，这一场全队脚程提高一级。' },
  { id: 'forest', name: '密林潜行', short: '林', badges: 4, color: '#5ab45a', boost: { def: 1 }, desc: '亮出后，这一场全队护甲提高一级。' },
  { id: 'blaze', name: '荒火突袭', short: '火', badges: 6, color: '#e8644a', boost: { atk: 1 }, desc: '亮出后，这一场全队扑击力提高一级。' },
  { id: 'hill', name: '巨岩不动', short: '山', badges: 8, color: '#a08060', guard: 3, desc: '亮出后三回合内，全队不受惊厥与蛰眠影响。' },
];

export const FORMS = ['破壳', '亚成体', '成体', '古王'];

export const FORM_META = [
  { name: '破壳', stage: '破壳期', mult: 1.0, badges: 0, level: 1 },
  { name: '亚成体', stage: '亚成期', mult: 1.25, badges: 2, level: 12 },
  { name: '成体', stage: '成体期', mult: 1.45, badges: 5, level: 24 },
  { name: '古王', stage: '古王期', mult: 1.65, badges: 8, level: 36 },
];

export const MAX_LEVEL = 50;

export function expForLevel(level) {
  if (level <= 1) return 0;
  return Math.floor(1.2 * level * level * level - 15 * level * level + 100 * level - 140);
}
