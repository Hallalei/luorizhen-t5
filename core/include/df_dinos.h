/* 恐龙、招式、道具、遭遇表、驯龙客、对战文字的格式。
 * 由 tools/export-dinos.mjs 从 duck-frontier 的 JS 原文导出，之后直接改 C（改了这里也要改 core/data/dinos.c）。
 * 所有 id 都是从 0 数的下标；「没有」写 DF_NONE。 */
#pragma once
#include <stdint.h>

#define DF_NONE 0xFF

/* ---------- 下标 ---------- */
enum { DF_SP_PARASAUR = 0, DF_SP_SPINO = 1, DF_SP_TAPEJARA = 2, DF_SP_ANUROGNATHUS = 3, DF_SP_BARYONYX = 4, DF_SP_VELOCIRAPTOR = 5, DF_SP_EDAPHOSAURUS = 6, DF_SP_PROTOCERATOPS = 7, DF_SP_MICRORAPTOR = 8, DF_SP_COELOPHYSIS = 9, DF_SP_PLATEOSAURUS = 10, DF_SP_MAIASAURA = 11, DF_SP_MINMI = 12, DF_SP_AMARGASAURUS = 13, DF_SP_PSITTACOSAURUS = 14, DF_SP_ORYCTODROMEUS = 15, DF_SP_PTERODAUSTRO = 16, DF_SP_MICROPACHY = 17, DF_SP_BOREALOPELTA = 18, DF_SP_STEGOCERAS = 19, DF_SP_PACHYCEPHALOSAURUS = 20, DF_SP_BRACHIOSAURUS = 21, DF_SP_EUOPLOCEPHALUS = 22, DF_SP_DIMORPHODON = 23, DF_SP_BEIPIAOSAURUS = 24, DF_SP_SHANTUNGOSAURUS = 25, DF_SP_YUTYRANNUS = 26, DF_SP_TYRANNOSAURUS = 27, DF_SP_DEINOCHEIRUS = 28, DF_SP_SUPERSAURUS = 29, DF_SP_DREADNOUGHTUS = 30, DF_NSPECIES = 31 };
enum { DF_MV_GATHER = 0, DF_MV_BRACE = 1, DF_MV_CLAW_SWIPE = 2, DF_MV_TAIL_LASH = 3, DF_MV_JAW_SNAP = 4, DF_MV_STRUGGLE = 5, DF_MV_ROAR_RALLY = 6, DF_MV_NEST_NAP = 7, DF_MV_GASTROLITH_REST = 8, DF_MV_BASK_SUN = 9, DF_MV_MUD_COAT = 10, DF_MV_SLOW_PACE = 11, DF_MV_FEATHER_TUCK = 12, DF_MV_DUST_FEINT = 13, DF_MV_DROWSE_HISS = 14, DF_MV_WARNING_CALL = 15, DF_MV_VINE_SNARE = 16, DF_MV_CURL_GUARD = 17, DF_MV_TAIL_PARRY = 18, DF_MV_WING_DUCK = 19, DF_MV_WATER_COUNTER = 20, DF_MV_BONE_BRACE = 21, DF_MV_MIRE_GUARD = 22, DF_MV_MEMBRANE_SEAL = 23, DF_MV_STORM_SPARK = 24, DF_MV_STATIC_FEATHER = 25, DF_MV_LIGHTNING_DIVE = 26, DF_MV_CARNIAN_BOLT = 27, DF_MV_THUNDER_WHIP = 28, DF_MV_SAND_PUFF = 29, DF_MV_DUST_SQUALL = 30, DF_MV_ECHO_GALE = 31, DF_MV_ASH_VORTEX = 32, DF_MV_SONAR_CREST = 33, DF_MV_EMBER_SPIT = 34, DF_MV_BRUSH_FIRE = 35, DF_MV_EMBER_BITE = 36, DF_MV_ASH_BLAST = 37, DF_MV_FEATHER_BLAZE = 38, DF_MV_MUD_SPLASH = 39, DF_MV_ALLUVIAL_RUSH = 40, DF_MV_TAR_TRAP = 41, DF_MV_FLOOD_SURGE = 42, DF_MV_MIRE_CRUSH = 43, DF_MV_TIDE_ROAR = 44, DF_MV_PEBBLE_KICK = 45, DF_MV_GRAVEL_FLING = 46, DF_MV_SHALE_RAIN = 47, DF_MV_BOULDER_TOSS = 48, DF_MV_NOON_GLARE = 49, DF_MV_SAIL_HEAT = 50, DF_MV_THERMAL_WAVE = 51, DF_MV_GREENHOUSE_BAKE = 52, DF_MV_SOLAR_CREST = 53, DF_MV_HEAD_BUTT = 54, DF_MV_HORN_CHARGE = 55, DF_MV_CLUB_SMASH = 56, DF_MV_DOME_RAM = 57, DF_MV_TITAN_STOMP = 58, DF_MV_JAW_CRUSHER = 59, DF_MV_BARK_SNAP = 60, DF_MV_CREST_HORN = 61, DF_MV_PACK_HOWL = 62, DF_MV_INFRASOUND = 63, DF_MV_RIFT_BELLOW = 64, DF_NMOVES = 65 };
enum { DF_TYPE_STRIKE = 0, DF_TYPE_CARE = 1, DF_TYPE_THUNDER = 2, DF_TYPE_SANDSTORM = 3, DF_TYPE_WILDFIRE = 4, DF_TYPE_MUDSLIDE = 5, DF_TYPE_ROCKFALL = 6, DF_TYPE_SCORCH = 7, DF_TYPE_CRASH = 8, DF_TYPE_ROAR = 9, DF_NTYPES = 10 };
enum { DF_LINE_HORN = 0, DF_LINE_SAIL = 1, DF_LINE_WING = 2, DF_LINE_ARMOR = 3, DF_LINE_FEATHER_HERB = 4, DF_LINE_LONGNECK = 5, DF_LINE_RAPTOR = 6, DF_LINE_DOME = 7, DF_NLINES = 8 };
enum { DF_FIELD_STORM_MARSH = 0, DF_FIELD_TAR_PIT = 1, DF_FIELD_ECHO_CANYON = 2, DF_FIELD_GASTROLITH_FLAT = 3, DF_FIELD_VOLCANIC_RIFT = 4, DF_FIELD_HIGH_O2_FERN = 5, DF_FIELD_POLAR_FROST = 6, DF_FIELD_EPOCH_VORTEX = 7, DF_NFIELDS = 8 };
enum { DF_MARK_STOCK = 0, DF_MARK_LEAK = 1, DF_MARK_LOWPOWER = 2, DF_MARK_HEARTBEAT = 3, DF_NMARKS = 4 };
enum { DF_VALUE_PREDATOR = 0, DF_VALUE_ENDOTHERM = 1, DF_VALUE_HERD = 2, DF_VALUE_AMBUSH = 3, DF_VALUE_GLUTTON = 4, DF_VALUE_CORNERED = 5, DF_NVALUES = 6 };
enum { DF_ARCH_FREE_RANGE = 0, DF_ARCH_PADDOCK = 1, DF_NARCH = 2 };
enum { DF_SPIRIT_BRAVE = 0, DF_SPIRIT_INNOV = 1, DF_SPIRIT_TOGETHER = 2, DF_NSPIRITS = 3 };
enum { DF_CARD_WIND = 0, DF_CARD_FOREST = 1, DF_CARD_BLAZE = 2, DF_CARD_HILL = 3, DF_NCARDS = 4 };
enum { DF_STATUS_STUN = 0, DF_STATUS_DROWSE = 1, DF_NSTATUS = 2 };
enum { DF_ITEM_COFFEE = 0, DF_ITEM_ESPRESSO = 1, DF_ITEM_REBOOT = 2, DF_ITEM_RETRO = 3, DF_ITEM_SZ_BANK = 4, DF_ITEM_SZ_BALL = 5, DF_NITEMS = 6 };
enum { DF_TR_QA1 = 0, DF_TR_PM1 = 1, DF_TR_ADMIN1 = 2, DF_TR_GYM1A = 3, DF_TR_GYM1B = 4, DF_TR_GYM1BOSS = 5, DF_TR_PM2 = 6, DF_TR_QA2 = 7, DF_TR_PMC = 8, DF_TR_GYM2A = 9, DF_TR_GYM2B = 10, DF_TR_GYM2BOSS = 11, DF_TR_HK_B1 = 12, DF_TR_HK_B2 = 13, DF_TR_HK_B3 = 14, DF_TR_HK_DEMO = 15, DF_TR_HKG_A = 16, DF_TR_HKG_B = 17, DF_TR_HKG_C = 18, DF_TR_HKGBOSS = 19, DF_TR_SZ_M1 = 20, DF_TR_SZ_M2 = 21, DF_TR_SZ_M3 = 22, DF_TR_SZM_A = 23, DF_TR_SZM_B = 24, DF_TR_SZM_C = 25, DF_TR_SZMBOSS = 26, DF_TR_SZR_A = 27, DF_TR_SZR_B = 28, DF_TR_SZR_C = 29, DF_TR_SZRBOSS = 30, DF_TR_SZ_L1 = 31, DF_TR_SZ_L2 = 32, DF_NTRAINERS = 33 };
enum { DF_BADGE_NET = 0, DF_BADGE_SHORT = 1, DF_BADGE_SIGNAL = 2, DF_BADGE_MOLD = 3, DF_BADGE_REL = 4, DF_BADGE_CERT = 5, DF_BADGE_PTEST = 6, DF_BADGE_YIELD = 7, DF_NBADGES = 8 };
enum { DF_ENC_WILD1 = 0, DF_ENC_ROUTE2 = 1, DF_ENC_HK_BEACH = 2, DF_ENC_SZ_MARKET = 3, DF_NENC = 4 };
enum { DF_STAT_ATK, DF_STAT_DEF, DF_STAT_SPD, DF_STAT_ACC, DF_STAT_EVA, DF_NSTAT };
/* 恐龙图：64×64 一格，sheet 是 dinos_early / dinos_wild / dinos_legends 三张图 */
enum { DF_SHEET_DINOS_EARLY, DF_SHEET_DINOS_WILD, DF_SHEET_DINOS_LEGENDS };
#define DF_DINO_CELL 64

/* ---------- 数值：data/config.js 的 NUM ---------- */
#define DF_EN_MAX 10          /* 元气上限 */
#define DF_GATHER_EN 5       /* 喘口气回多少元气 */
#define DF_BENCH_EN 1        /* 场下伙伴每回合回多少元气 */
#define DF_ATK_VS_STA 1.5  /* 打中正在调息的对手 */
#define DF_GUARD_TAKEN 0.3 /* 打中正在守御的对手 */
#define DF_FOE_SUPER_MULT 1.25 /* 对方打出克制时的倍率 */
#define DF_FOE_EXTRA_COST 2 /* 对方出招多耗的元气 */
#define DF_MARKV_LEAK_FRAC 0.08333333333333333
#define DF_MARKV_LOWPOWER 1
#define DF_MARKV_HEARTBEAT 1
#define DF_AI_GUARD_WILD 0.05
#define DF_AI_GUARD_TRAINER 0.1
#define DF_PREDATOR_MULT 1.1
#define DF_FREE_RANGE_MULT 1.1
#define DF_PADDOCK_DEF_MULT 1.1
#define DF_FOE_STAT_MULT 0.85
#define DF_FOE_STAT_MULT_LATE 0.75
#define DF_FOE_LATE_AT 24
#define DF_FOE_MOVES_MAX 2
#define DF_FOE_MOVES_MORE_AT 99
#define DF_FOE_MOVES_SUPPORT 1
#define DF_FOE_EXP_DEFAULT 85
#define DF_FOE_CATCH_DEFAULT 120
#define DF_MAX_LEVEL 50

/* ---------- 结构 ---------- */
/* 一项能力增减：stat 是 DF_STAT_*，d 是升降几级 */
typedef struct { uint8_t stat; int8_t d; } df_boost;
/* 几项能力增减，按原文的先后顺序 */
typedef struct { uint8_t n; df_boost b[3]; } df_boosts;
/* 学招：到 level 级学 move */
typedef struct { uint8_t level, move; } df_learn;

/* 分化形态：长到 br_at 形态时二选一。pitch 是一句大白话说它长什么样；bias 是体力、扑击、护甲、脚程的倍率 */
typedef struct {
    const char *id, *name, *pitch;
    double bias[4];
    const df_learn *learn; uint8_t nlearn;
} df_branch;

/* 荒野首领的阶段：体力比例掉到 hp_below 以下时换场地、加能力、吼一句 */
typedef struct { double hp_below; uint8_t field; df_boosts boost; const char *roar; } df_phase;

typedef struct {
    const char *id, *name;
    uint8_t line, value;      /* DF_LINE_*，DF_VALUE_* 或 DF_NONE */
    uint8_t base[4];          /* 体力、扑击、护甲、脚程 */
    uint8_t legend;
    uint16_t exp, catch_rate; /* 0 表示按龙族查表 */
    const df_learn *learn; uint8_t nlearn;
    uint8_t br_at, nbr; const df_branch *br; /* 第几形态起分化；没有分化 nbr 为 0 */
    const df_phase *phases; uint8_t nphases;
    uint8_t sheet, col, row;  /* 图在哪张、第几列第几行（64×64 一格） */
} df_species;

/* 守御招挡住强攻以后的追加效果 */
typedef struct {
    double heal, hurt;        /* 回自己最大体力的几成；反震对手最大体力的几成 */
    uint8_t en, drain;        /* 回自己元气；磨对手元气 */
    df_boosts self, foe;
} df_guard_eff;

typedef struct {
    const char *id, *name, *desc;
    uint8_t type, pow;
    int16_t acc;              /* -1 表示必中（原文 acc: null） */
    uint8_t cost;
    uint8_t guard;            /* 守御招 */
    df_guard_eff g;
    /* 追加效果（原文 eff） */
    double recoil, self_dmg, heal, chance, crit; /* chance -1 表示必定触发；crit 0 表示默认 1/16 */
    df_boosts self_boost, foe_boost;
    uint8_t clear_mark, self_mark, foe_mark, status; /* DF_MARK_* / DF_STATUS_* 或 DF_NONE */
    uint8_t lock, drain_pp, clear_foe_boosts;
    const char *lock_why;     /* 缠住招式时的说法，NULL 用默认 */
    uint8_t clear_field;      /* eff.clearField */
    uint8_t clears_field;     /* move.clearsField */
    uint8_t mark_side, mark_id; /* move.appliesMark：side 0 没有，1 自己，2 对方 */
    const char *icon;         /* 原文 move.icon，没有是 NULL */
} df_move;

typedef struct { const char *id, *name, *short_name, *desc; uint8_t turns; } df_mark;
typedef struct { const char *id, *name, *line, *desc; } df_value;
typedef struct { const char *id, *name, *line; } df_spirit;
typedef struct { const char *id, *name, *short_name, *desc; uint8_t badges; df_boosts boost; uint8_t guard; } df_card;
typedef struct { const char *id, *name, *desc; uint8_t reserved; } df_field;
typedef struct { const char *id, *name, *desc; } df_arch;
typedef struct { const char *id, *name; } df_named;
typedef struct { const char *name, *stage; double mult; uint8_t badges, level; } df_form_meta;

/* 对战里能用的道具：use 是 DF_USE_* */
enum { DF_USE_HEAL, DF_USE_CURE, DF_USE_CATCH };
typedef struct { const char *id, *name, *desc; uint8_t use; uint16_t amount; double ball; uint16_t price; } df_item;

/* 驯龙客：gym 是剧情里按擂台打（kind 'gym'），badge 是打赢后剧情发的星章 */
typedef struct { uint8_t sp, level; } df_foe_slot;
typedef struct {
    const char *id, *title, *look, *before, *after;
    df_foe_slot party[6]; uint8_t nparty;
    uint16_t money;
    uint8_t field, boss, gym, badge;
} df_trainer;

typedef struct { const char *id, *name, *gym, *desc; } df_badge;

/* 野外遭遇：table 每行 [物种, 权重, 最低级, 最高级]；season、rain 只有物种和权重 */
typedef struct { uint8_t sp, weight, lmin, lmax; } df_enc_row;
typedef struct {
    const char *id;
    double rate;
    const df_enc_row *table; uint8_t ntable;
    const df_enc_row *season; uint8_t nseason;
    df_enc_row rain; uint8_t has_rain;
} df_enc;

extern const df_species DF_SPECIES[DF_NSPECIES];
extern const df_move DF_MOVES[DF_NMOVES];
extern const df_named DF_TYPES[DF_NTYPES];
extern const df_named DF_LINES[DF_NLINES];
extern const double DF_TYPE_CHART[DF_NTYPES][DF_NLINES]; /* 系打族的倍率，搏击、调息恒为 1 */
extern const df_field DF_FIELDS[DF_NFIELDS];
extern const df_mark DF_MARKS[DF_NMARKS];
extern const df_value DF_VALUES[DF_NVALUES];
extern const df_arch DF_ARCHS[DF_NARCH];
extern const df_spirit DF_SPIRITS[DF_NSPIRITS];
extern const df_card DF_CARDS[DF_NCARDS];
extern const df_named DF_STATUS_NAMES[DF_NSTATUS];
extern const df_form_meta DF_FORMS[4];
extern const uint8_t DF_FOE_FORM_LEVELS[4];     /* 野生、对手恐龙几级长到第几形态 */
extern const uint8_t DF_FOE_EXP[DF_NLINES];     /* 打倒对方按龙族给的基础经验 */
extern const uint8_t DF_FOE_CATCH[DF_NLINES];   /* 按龙族的套索难度 */
extern const uint8_t DF_PREDATOR_LINES[DF_NLINES]; /* 「捕猎本能」对哪些族加伤害 */
extern const uint8_t DF_FREE_RANGE_TYPES[DF_NTYPES]; /* 「荒野散牧」加伤害的系 */
extern const uint32_t DF_EXP_FOR_LEVEL[DF_MAX_LEVEL + 2]; /* 到第 n 级要的总经验，[0] [1] 都是 0 */
extern const df_item DF_ITEMS[DF_NITEMS];
extern const df_trainer DF_TRAINERS[DF_NTRAINERS];
extern const df_badge DF_BADGES[DF_NBADGES];
extern const df_enc DF_ENCS[DF_NENC];

/* ---------- 对战文字：UI_TEXT.battle 拍平，加上 engine.js 里写死的几句（x 开头），{name} 是占位符 ---------- */
enum {
    DF_TX_NAME_OF = 0,
    DF_TX_WHO = 1,
    DF_TX_SIDE_PLAYER = 2,
    DF_TX_SIDE_FOE = 3,
    DF_TX_WILD_APPEAR = 4,
    DF_TX_TRAINER_SEND = 5,
    DF_TX_TRAINER_CHALLENGE = 6,
    DF_TX_PLAYER_SEND = 7,
    DF_TX_FIELD_INTRO = 8,
    DF_TX_CANT_RUN_BOSS = 9,
    DF_TX_CANT_RUN_TRAINER = 10,
    DF_TX_RUN_OK = 11,
    DF_TX_RUN_FAIL = 12,
    DF_TX_CMD_PROMPT = 13,
    DF_TX_CMDS_0 = 14,
    DF_TX_CMDS_1 = 15,
    DF_TX_CMDS_2 = 16,
    DF_TX_CMDS_3 = 17,
    DF_TX_KINDS_ATK = 18,
    DF_TX_KINDS_DEF = 19,
    DF_TX_KINDS_STA = 20,
    DF_TX_WHY_EN = 21,
    DF_TX_WHY_LOCK = 22,
    DF_TX_WHY_COOLDOWN = 23,
    DF_TX_WHY_SAY_LOCK = 24,
    DF_TX_WHY_SAY_EN = 25,
    DF_TX_WHY_SAY_COOLDOWN = 26,
    DF_TX_EN_LABEL = 27,
    DF_TX_MOVE_USE = 28,
    DF_TX_MOVE_MISS = 29,
    DF_TX_FOE_MISS = 30,
    DF_TX_CRIT = 31,
    DF_TX_SUPER_HIT = 32,
    DF_TX_RESIST_HIT = 33,
    DF_TX_COUNTER_STA = 34,
    DF_TX_COUNTER_GUARD = 35,
    DF_TX_REFUND_STA = 36,
    DF_TX_GUARD_OK = 37,
    DF_TX_GUARD_FAIL = 38,
    DF_TX_GUARD_HURT = 39,
    DF_TX_GUARD_EN = 40,
    DF_TX_GATHER_OK = 41,
    DF_TX_GATHER_FULL = 42,
    DF_TX_FRIGHT_MISS = 43,
    DF_TX_FIELD_CLEARED = 44,
    DF_TX_REMOLD_DELAY = 45,
    DF_TX_REMOLD_HEAL = 46,
    DF_TX_AGING_TICK = 47,
    DF_TX_HEAL_OK = 48,
    DF_TX_HEAL_FULL = 49,
    DF_TX_RECOIL = 50,
    DF_TX_STUN_TRY = 51,
    DF_TX_STUN_END = 52,
    DF_TX_DROWSE_TURN = 53,
    DF_TX_DROWSE_END = 54,
    DF_TX_STUN_INFLICT = 55,
    DF_TX_DROWSE_INFLICT = 56,
    DF_TX_ALREADY_STATUS = 57,
    DF_TX_CARD_GUARD_BLOCK = 58,
    DF_TX_MARK_PUT = 59,
    DF_TX_MARK_END = 60,
    DF_TX_MARK_LEAK_TICK = 61,
    DF_TX_MARK_CLEAR = 62,
    DF_TX_STOCK_PROTECT = 63,
    DF_TX_MOVE_LOCKED = 64,
    DF_TX_MOVE_UNLOCKED = 65,
    DF_TX_BOOST_UP = 66,
    DF_TX_BOOST_DOWN = 67,
    DF_TX_BOOST_CAP = 68,
    DF_TX_CLEAR_BOOSTS = 69,
    DF_TX_DRAIN_EN = 70,
    DF_TX_DRAIN_ZERO = 71,
    DF_TX_STAT_NAMES_ATK = 72,
    DF_TX_STAT_NAMES_DEF = 73,
    DF_TX_STAT_NAMES_SPD = 74,
    DF_TX_STAT_NAMES_ACC = 75,
    DF_TX_STAT_NAMES_EVA = 76,
    DF_TX_FAINT_FOE = 77,
    DF_TX_FAINT_PLAYER = 78,
    DF_TX_ALL_FAINT = 79,
    DF_TX_TRAINER_WIN = 80,
    DF_TX_TRAINER_MONEY = 81,
    DF_TX_TRAINER_SEND_NEXT = 82,
    DF_TX_SWITCH_OUT = 83,
    DF_TX_SWITCH_IN = 84,
    DF_TX_SWITCH_TEAM_HEAL = 85,
    DF_TX_EXP_GAIN = 86,
    DF_TX_LEGEND_CAPPED = 87,
    DF_TX_LEVEL_UP = 88,
    DF_TX_LEARN_ALREADY = 89,
    DF_TX_LEARN_NEW = 90,
    DF_TX_LEARN_ASK = 91,
    DF_TX_LEARN_GIVE_UP = 92,
    DF_TX_LEARN_SWAP = 93,
    DF_TX_FORGET_OPT = 94,
    DF_TX_CATCH_NO_TRAINER = 95,
    DF_TX_CATCH_NO_LEGEND = 96,
    DF_TX_CATCH_THROW = 97,
    DF_TX_CATCH_SUCCESS = 98,
    DF_TX_CATCH_FAIL_0 = 99,
    DF_TX_CATCH_FAIL_1 = 100,
    DF_TX_CATCH_FAIL_2 = 101,
    DF_TX_HEAL_ITEM_OK = 102,
    DF_TX_HEAL_ITEM_AMT = 103,
    DF_TX_CURE_OK = 104,
    DF_TX_NO_ITEM = 105,
    DF_TX_BAG_EMPTY = 106,
    DF_TX_CARDS_ENTRY = 107,
    DF_TX_CARD_USED = 108,
    DF_TX_CARD_BOOST = 109,
    DF_TX_CARD_GUARD = 110,
    DF_TX_CARD_ALREADY = 111,
    DF_TX_CARD_CONFIRM = 112,
    DF_TX_CARD_PICK_PROMPT = 113,
    DF_TX_SWITCH_PROMPT = 114,
    DF_TX_SWITCH_FAINT_PROMPT = 115,
    DF_TX_SWITCH_ONLY_ONE = 116,
    DF_TX_SWITCH_SAME = 117,
    DF_TX_SWITCH_DOWN = 118,
    DF_TX_VALUE_PREDATOR = 119,
    DF_TX_VALUE_ENDOTHERM = 120,
    DF_TX_VALUE_CORNERED = 121,
    DF_TX_VALUE_AMBUSH = 122,
    DF_TX_VALUE_GLUTTON = 123,
    DF_TX_X_VALUE_SAY = 124,
    DF_TX_X_SPIRIT_SAY = 125,
    DF_TX_X_INNOV = 126,
    DF_TX_X_HERD = 127,
    DF_TX_X_GUARD_GONE = 128,
    DF_TX_X_LOCK_DEFAULT = 129,
    DF_TX_X_LOCK_TAR = 130,
    DF_TX_X_FOE_SIDE = 131,
    DF_TX_X_RIVAL = 132,
    DF_NTX = 133
};
extern const char *const DF_TXT[DF_NTX];
