/* 恐龙、招式、道具、遭遇表、驯龙客、对战文字：由 tools/export-dinos.mjs 从 duck-frontier 导出，之后直接改这里。 */
#include "df_dinos.h"
#include <stddef.h>

static const df_learn LEARN_PARASAUR[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {4, DF_MV_ROAR_RALLY}, {7, DF_MV_EMBER_SPIT}, {9, DF_MV_NEST_NAP}, {10, DF_MV_SHALE_RAIN}, {12, DF_MV_BARK_SNAP}, {14, DF_MV_CURL_GUARD}, {16, DF_MV_PACK_HOWL}, {20, DF_MV_BONE_BRACE}, {24, DF_MV_HORN_CHARGE}, {28, DF_MV_BOULDER_TOSS}};
static const df_learn LEARN_PARASAUR_BR0[] = {{26, DF_MV_BONE_BRACE}};
static const df_learn LEARN_PARASAUR_BR1[] = {{26, DF_MV_BASK_SUN}};
static const df_branch BR_PARASAUR[] = {
    {"short_crest", "短冠镇群副栉龙", "头冠短而厚，顶得住冲撞", {1.0, 1.0, 1.2, 0.8}, LEARN_PARASAUR_BR0, 1},
    {"long_crest", "长冠号角副栉龙", "头冠长得像号角，叫声传得远", {1.2, 1.0, 1.0, 0.8}, LEARN_PARASAUR_BR1, 1},
};
static const df_learn LEARN_SPINO[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {5, DF_MV_ROAR_RALLY}, {7, DF_MV_NOON_GLARE}, {9, DF_MV_STATIC_FEATHER}, {11, DF_MV_BARK_SNAP}, {12, DF_MV_BRUSH_FIRE}, {13, DF_MV_PEBBLE_KICK}, {14, DF_MV_WING_DUCK}, {16, DF_MV_THERMAL_WAVE}, {18, DF_MV_NEST_NAP}, {20, DF_MV_ALLUVIAL_RUSH}, {21, DF_MV_MEMBRANE_SEAL}, {25, DF_MV_FLOOD_SURGE}, {30, DF_MV_CARNIAN_BOLT}};
static const df_learn LEARN_SPINO_BR0[] = {{26, DF_MV_BASK_SUN}};
static const df_learn LEARN_SPINO_BR1[] = {{26, DF_MV_STORM_SPARK}};
static const df_branch BR_SPINO[] = {
    {"tall_sail", "高帆控温棘龙", "背帆又高又厚，硬碰硬不怕", {1.2, 1.0, 1.1, 0.7}, LEARN_SPINO_BR0, 1},
    {"river_fin", "激流追猎棘龙", "背帆窄长，在水里追得快", {0.9, 1.0, 0.9, 1.2}, LEARN_SPINO_BR1, 1},
};
static const df_learn LEARN_TAPEJARA[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {4, DF_MV_MUD_COAT}, {6, DF_MV_STORM_SPARK}, {8, DF_MV_BARK_SNAP}, {11, DF_MV_EMBER_SPIT}, {12, DF_MV_WING_DUCK}, {14, DF_MV_NEST_NAP}, {17, DF_MV_PACK_HOWL}, {19, DF_MV_DUST_SQUALL}, {22, DF_MV_FEATHER_TUCK}, {26, DF_MV_SONAR_CREST}, {32, DF_MV_BONE_BRACE}};
static const df_learn LEARN_ANUROGNATHUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {5, DF_MV_BRUSH_FIRE}, {7, DF_MV_NOON_GLARE}, {9, DF_MV_NEST_NAP}, {11, DF_MV_WING_DUCK}, {13, DF_MV_MUD_COAT}, {15, DF_MV_THERMAL_WAVE}, {17, DF_MV_FEATHER_TUCK}, {21, DF_MV_ECHO_GALE}, {27, DF_MV_SLOW_PACE}, {32, DF_MV_SHALE_RAIN}};
static const df_learn LEARN_ANUROGNATHUS_BR0[] = {{26, DF_MV_FEATHER_TUCK}};
static const df_learn LEARN_ANUROGNATHUS_BR1[] = {{26, DF_MV_SLOW_PACE}};
static const df_branch BR_ANUROGNATHUS[] = {
    {"bark_mimic", "树皮拟态蛙嘴龙", "毛色像树皮，贴在树上看不出来", {1.1, 1.0, 1.1, 0.8}, LEARN_ANUROGNATHUS_BR0, 1},
    {"night_hawk", "极速夜巡蛙嘴龙", "翅膀窄尖，夜里飞得最快", {0.8, 1.0, 0.9, 1.3}, LEARN_ANUROGNATHUS_BR1, 1},
};
static const df_learn LEARN_BARYONYX[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {5, DF_MV_MEMBRANE_SEAL}, {9, DF_MV_STATIC_FEATHER}, {11, DF_MV_ECHO_GALE}, {14, DF_MV_MUD_SPLASH}, {16, DF_MV_WATER_COUNTER}, {18, DF_MV_MUD_COAT}, {20, DF_MV_FLOOD_SURGE}, {23, DF_MV_LIGHTNING_DIVE}, {28, DF_MV_ALLUVIAL_RUSH}, {33, DF_MV_GASTROLITH_REST}};
static const df_learn LEARN_BARYONYX_BR0[] = {{26, DF_MV_MIRE_GUARD}};
static const df_learn LEARN_BARYONYX_BR1[] = {{26, DF_MV_FLOOD_SURGE}};
static const df_branch BR_BARYONYX[] = {
    {"marsh_ambush", "河湾伏鳄重爪龙", "皮厚骨重，蹲在泥湾里等", {1.1, 1.0, 1.1, 0.8}, LEARN_BARYONYX_BR0, 1},
    {"riffle_fisher", "浅滩掠鱼重爪龙", "腿长，踩着浅滩追鱼", {0.9, 1.0, 0.9, 1.2}, LEARN_BARYONYX_BR1, 1},
};
static const df_learn LEARN_VELOCIRAPTOR[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_TAIL_LASH}, {5, DF_MV_SAND_PUFF}, {9, DF_MV_EMBER_BITE}, {12, DF_MV_DUST_FEINT}, {15, DF_MV_PEBBLE_KICK}, {19, DF_MV_HORN_CHARGE}, {23, DF_MV_PACK_HOWL}, {27, DF_MV_SHALE_RAIN}, {32, DF_MV_ASH_BLAST}};
static const df_learn LEARN_VELOCIRAPTOR_BR0[] = {{26, DF_MV_DUST_FEINT}};
static const df_learn LEARN_VELOCIRAPTOR_BR1[] = {{26, DF_MV_JAW_SNAP}};
static const df_branch BR_VELOCIRAPTOR[] = {
    {"sprint_pack", "疾奔追猎伶盗龙", "腿长身轻，总是先出手", {0.9, 1.0, 0.9, 1.2}, LEARN_VELOCIRAPTOR_BR0, 1},
    {"sickle_pin", "重爪压制伶盗龙", "镰刀爪更粗，咬住不松口", {1.1, 1.0, 1.1, 0.8}, LEARN_VELOCIRAPTOR_BR1, 1},
};
static const df_learn LEARN_EDAPHOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {5, DF_MV_BASK_SUN}, {9, DF_MV_SAIL_HEAT}, {13, DF_MV_GASTROLITH_REST}, {17, DF_MV_BRUSH_FIRE}, {21, DF_MV_THERMAL_WAVE}, {25, DF_MV_MIRE_GUARD}, {30, DF_MV_GREENHOUSE_BAKE}};
static const df_learn LEARN_EDAPHOSAURUS_BR0[] = {{26, DF_MV_GASTROLITH_REST}};
static const df_learn LEARN_EDAPHOSAURUS_BR1[] = {{26, DF_MV_ASH_BLAST}};
static const df_branch BR_EDAPHOSAURUS[] = {
    {"sun_root", "扎根晒背帆背龙", "肚子宽、腿粗，趴着晒太阳不挪窝", {1.2, 1.0, 1.1, 0.7}, LEARN_EDAPHOSAURUS_BR0, 1},
    {"display_sail", "烈日炫帆帆背龙", "背帆鲜亮，晒热了就往前冲", {0.9, 1.0, 0.9, 1.2}, LEARN_EDAPHOSAURUS_BR1, 1},
};
static const df_learn LEARN_PROTOCERATOPS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {5, DF_MV_ROAR_RALLY}, {7, DF_MV_SAND_PUFF}, {9, DF_MV_HEAD_BUTT}, {13, DF_MV_TAIL_PARRY}, {16, DF_MV_HORN_CHARGE}, {20, DF_MV_DUST_SQUALL}, {24, DF_MV_DOME_RAM}, {28, DF_MV_BOULDER_TOSS}};
static const df_learn LEARN_PROTOCERATOPS_BR0[] = {{26, DF_MV_TAIL_PARRY}};
static const df_learn LEARN_PROTOCERATOPS_BR1[] = {{26, DF_MV_HORN_CHARGE}};
static const df_branch BR_PROTOCERATOPS[] = {
    {"wide_frill", "宽盾御沙原角龙", "颈盾又宽又厚，挡风挡沙", {1.2, 1.0, 1.1, 0.8}, LEARN_PROTOCERATOPS_BR0, 1},
    {"light_frill", "轻盾疾冲原角龙", "颈盾轻，后腿有劲，冲得猛", {0.9, 1.0, 0.9, 1.2}, LEARN_PROTOCERATOPS_BR1, 1},
};
static const df_learn LEARN_MICRORAPTOR[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {5, DF_MV_DUST_FEINT}, {9, DF_MV_SAND_PUFF}, {12, DF_MV_BRUSH_FIRE}, {16, DF_MV_FEATHER_TUCK}, {20, DF_MV_LIGHTNING_DIVE}, {24, DF_MV_SONAR_CREST}, {29, DF_MV_EMBER_BITE}};
static const df_learn LEARN_MICRORAPTOR_BR0[] = {{26, DF_MV_SONAR_CREST}};
static const df_learn LEARN_MICRORAPTOR_BR1[] = {{26, DF_MV_WING_DUCK}};
static const df_branch BR_MICRORAPTOR[] = {
    {"glider_wing", "疾风掠影小盗龙", "四只翅膀更宽，滑翔又远又快", {0.9, 1.0, 0.9, 1.2}, LEARN_MICRORAPTOR_BR0, 1},
    {"roost_plume", "夜栖敛羽小盗龙", "羽毛浓密，夜里藏着等猎物", {1.1, 1.0, 1.1, 0.8}, LEARN_MICRORAPTOR_BR1, 1},
};
static const df_learn LEARN_COELOPHYSIS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_TAIL_LASH}, {6, DF_MV_NOON_GLARE}, {10, DF_MV_PEBBLE_KICK}, {13, DF_MV_JAW_SNAP}, {16, DF_MV_BRUSH_FIRE}, {21, DF_MV_GRAVEL_FLING}, {26, DF_MV_ASH_BLAST}, {31, DF_MV_PACK_HOWL}};
static const df_learn LEARN_PLATEOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_MEMBRANE_SEAL}, {5, DF_MV_EMBER_SPIT}, {9, DF_MV_NEST_NAP}, {13, DF_MV_HEAD_BUTT}, {15, DF_MV_TAIL_PARRY}, {18, DF_MV_SAIL_HEAT}, {22, DF_MV_GASTROLITH_REST}, {26, DF_MV_CREST_HORN}, {31, DF_MV_HORN_CHARGE}};
static const df_learn LEARN_MAIASAURA[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {5, DF_MV_MUD_COAT}, {9, DF_MV_GASTROLITH_REST}, {11, DF_MV_WING_DUCK}, {14, DF_MV_HEAD_BUTT}, {18, DF_MV_BONE_BRACE}, {23, DF_MV_PACK_HOWL}, {28, DF_MV_HORN_CHARGE}, {33, DF_MV_NEST_NAP}};
static const df_learn LEARN_MAIASAURA_BR0[] = {{26, DF_MV_MIRE_GUARD}};
static const df_learn LEARN_MAIASAURA_BR1[] = {{26, DF_MV_FEATHER_TUCK}};
static const df_branch BR_MAIASAURA[] = {
    {"nest_keeper", "筑巢守卫慈母龙", "肩宽骨重，守着窝不走", {1.1, 1.0, 1.2, 0.8}, LEARN_MAIASAURA_BR0, 1},
    {"herd_scout", "迁徙哨兵慈母龙", "腿长步轻，走在龙群最前头", {0.9, 1.0, 0.9, 1.2}, LEARN_MAIASAURA_BR1, 1},
};
static const df_learn LEARN_MINMI[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_MUD_SPLASH}, {6, DF_MV_EMBER_SPIT}, {10, DF_MV_ROAR_RALLY}, {14, DF_MV_DUST_SQUALL}, {16, DF_MV_WATER_COUNTER}, {18, DF_MV_BONE_BRACE}, {22, DF_MV_TAIL_PARRY}, {27, DF_MV_HEAD_BUTT}, {31, DF_MV_SHALE_RAIN}};
static const df_learn LEARN_MINMI_BR0[] = {{26, DF_MV_CLUB_SMASH}};
static const df_learn LEARN_MINMI_BR1[] = {{26, DF_MV_ECHO_GALE}};
static const df_branch BR_MINMI[] = {
    {"bell_tail", "旋尾防卫敏迷龙", "背甲更厚，尾巴甩起来像锤子", {1.1, 1.0, 1.1, 0.8}, LEARN_MINMI_BR0, 1},
    {"scout_plate", "轻甲巡猎敏迷龙", "侧甲变薄，钻窄道又快又灵", {0.9, 1.0, 0.9, 1.2}, LEARN_MINMI_BR1, 1},
};
static const df_learn LEARN_AMARGASAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_CREST_HORN}, {5, DF_MV_MEMBRANE_SEAL}, {9, DF_MV_STATIC_FEATHER}, {14, DF_MV_ECHO_GALE}, {16, DF_MV_WATER_COUNTER}, {18, DF_MV_BONE_BRACE}, {23, DF_MV_PACK_HOWL}, {28, DF_MV_RIFT_BELLOW}, {33, DF_MV_GASTROLITH_REST}};
static const df_learn LEARN_AMARGASAURUS_BR0[] = {{26, DF_MV_HORN_CHARGE}};
static const df_learn LEARN_AMARGASAURUS_BR1[] = {{26, DF_MV_SONAR_CREST}};
static const df_branch BR_AMARGASAURUS[] = {
    {"heavy_neck", "重颈震地阿玛加龙", "脖子粗、前腿壮，正面硬顶", {1.1, 1.0, 1.1, 0.8}, LEARN_AMARGASAURUS_BR0, 1},
    {"wind_sail", "鸣帆共振阿玛加龙", "颈刺修长，迎风一抖嗡嗡响", {0.9, 1.0, 0.9, 1.2}, LEARN_AMARGASAURUS_BR1, 1},
};
static const df_learn LEARN_PSITTACOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {6, DF_MV_BRUSH_FIRE}, {10, DF_MV_ROAR_RALLY}, {12, DF_MV_BONE_BRACE}, {15, DF_MV_HEAD_BUTT}, {19, DF_MV_CURL_GUARD}, {24, DF_MV_PEBBLE_KICK}, {29, DF_MV_SHALE_RAIN}, {34, DF_MV_DOME_RAM}};
static const df_learn LEARN_ORYCTODROMEUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {5, DF_MV_MUD_SPLASH}, {9, DF_MV_DUST_FEINT}, {13, DF_MV_MIRE_GUARD}, {17, DF_MV_ALLUVIAL_RUSH}, {21, DF_MV_GRAVEL_FLING}, {26, DF_MV_TAR_TRAP}, {31, DF_MV_BOULDER_TOSS}};
static const df_learn LEARN_ORYCTODROMEUS_BR0[] = {{26, DF_MV_MIRE_GUARD}};
static const df_learn LEARN_ORYCTODROMEUS_BR1[] = {{26, DF_MV_DUST_FEINT}};
static const df_branch BR_ORYCTODROMEUS[] = {
    {"deep_burrow", "深穴筑垒掘奔龙", "前腿粗，挖洞筑窝守得住", {1.2, 1.0, 1.1, 0.8}, LEARN_ORYCTODROMEUS_BR0, 1},
    {"fern_dash", "丛林疾窜掘奔龙", "后腿修长，在蕨丛里来回窜", {0.9, 1.0, 0.9, 1.2}, LEARN_ORYCTODROMEUS_BR1, 1},
};
static const df_learn LEARN_PTERODAUSTRO[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {6, DF_MV_MUD_COAT}, {10, DF_MV_EMBER_SPIT}, {12, DF_MV_CURL_GUARD}, {15, DF_MV_ALLUVIAL_RUSH}, {19, DF_MV_FEATHER_TUCK}, {24, DF_MV_FLOOD_SURGE}, {29, DF_MV_MIRE_GUARD}, {34, DF_MV_SONAR_CREST}};
static const df_learn LEARN_MICROPACHY[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HEAD_BUTT}, {6, DF_MV_EMBER_SPIT}, {9, DF_MV_ROAR_RALLY}, {12, DF_MV_BARK_SNAP}, {15, DF_MV_PEBBLE_KICK}, {18, DF_MV_HORN_CHARGE}, {22, DF_MV_FEATHER_TUCK}, {28, DF_MV_DOME_RAM}, {33, DF_MV_SONAR_CREST}};
static const df_learn LEARN_BOREALOPELTA[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HEAD_BUTT}, {6, DF_MV_EMBER_SPIT}, {10, DF_MV_MUD_COAT}, {13, DF_MV_MIRE_GUARD}, {16, DF_MV_FEATHER_TUCK}, {21, DF_MV_CLUB_SMASH}, {26, DF_MV_TAIL_PARRY}, {31, DF_MV_DOME_RAM}, {36, DF_MV_ASH_BLAST}};
static const df_learn LEARN_STEGOCERAS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HEAD_BUTT}, {5, DF_MV_EMBER_SPIT}, {10, DF_MV_SAND_PUFF}, {12, DF_MV_TAIL_PARRY}, {15, DF_MV_HORN_CHARGE}, {20, DF_MV_BONE_BRACE}, {25, DF_MV_DOME_RAM}, {30, DF_MV_THERMAL_WAVE}, {35, DF_MV_ASH_BLAST}};
static const df_learn LEARN_STEGOCERAS_BR0[] = {{26, DF_MV_ECHO_GALE}};
static const df_learn LEARN_STEGOCERAS_BR1[] = {{26, DF_MV_BONE_BRACE}};
static const df_branch BR_STEGOCERAS[] = {
    {"light_crest", "轻冠巡原剑角龙", "头上的刺少了，跑得更快", {1.0, 1.0, 0.9, 1.2}, LEARN_STEGOCERAS_BR0, 1},
    {"thick_dome", "厚颅耐撞剑角龙", "头顶骨更厚，撞几回都不晕", {1.2, 1.0, 1.2, 0.7}, LEARN_STEGOCERAS_BR1, 1},
};
static const df_learn LEARN_PACHYCEPHALOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HEAD_BUTT}, {5, DF_MV_ROAR_RALLY}, {9, DF_MV_PEBBLE_KICK}, {13, DF_MV_BONE_BRACE}, {16, DF_MV_HORN_CHARGE}, {20, DF_MV_TAIL_PARRY}, {25, DF_MV_DOME_RAM}, {30, DF_MV_BOULDER_TOSS}, {35, DF_MV_JAW_CRUSHER}};
static const df_learn LEARN_PACHYCEPHALOSAURUS_BR0[] = {{26, DF_MV_HORN_CHARGE}};
static const df_learn LEARN_PACHYCEPHALOSAURUS_BR1[] = {{26, DF_MV_DOME_RAM}};
static const df_branch BR_PACHYCEPHALOSAURUS[] = {
    {"thorn_crown", "刺冠冲阵肿头龙", "头上一圈尖刺，冲得又快又猛", {0.9, 1.0, 1.0, 1.2}, LEARN_PACHYCEPHALOSAURUS_BR0, 1},
    {"round_dome", "圆颅硬撞肿头龙", "头顶圆得像铁锅，最耐撞", {1.2, 1.0, 1.2, 0.7}, LEARN_PACHYCEPHALOSAURUS_BR1, 1},
};
static const df_learn LEARN_BRACHIOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HEAD_BUTT}, {6, DF_MV_GASTROLITH_REST}, {10, DF_MV_SAIL_HEAT}, {14, DF_MV_BONE_BRACE}, {18, DF_MV_HORN_CHARGE}, {22, DF_MV_THERMAL_WAVE}, {27, DF_MV_CREST_HORN}, {32, DF_MV_TITAN_STOMP}};
static const df_learn LEARN_BRACHIOSAURUS_BR0[] = {{26, DF_MV_GASTROLITH_REST}};
static const df_learn LEARN_BRACHIOSAURUS_BR1[] = {{26, DF_MV_RIFT_BELLOW}};
static const df_branch BR_BRACHIOSAURUS[] = {
    {"canopy_watch", "高冠望远腕龙", "胸厚腿粗，站着稳如山", {1.1, 1.0, 1.1, 0.8}, LEARN_BRACHIOSAURUS_BR0, 1},
    {"ridge_lead", "迁徙领航腕龙", "步子迈得大，领着龙群赶路", {0.9, 1.0, 0.9, 1.2}, LEARN_BRACHIOSAURUS_BR1, 1},
};
static const df_learn LEARN_EUOPLOCEPHALUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {7, DF_MV_MUD_COAT}, {11, DF_MV_EMBER_SPIT}, {13, DF_MV_BONE_BRACE}, {16, DF_MV_HEAD_BUTT}, {20, DF_MV_TAIL_PARRY}, {24, DF_MV_CLUB_SMASH}, {29, DF_MV_SLOW_PACE}, {34, DF_MV_DOME_RAM}};
static const df_learn LEARN_EUOPLOCEPHALUS_BR0[] = {{26, DF_MV_TAIL_PARRY}};
static const df_learn LEARN_EUOPLOCEPHALUS_BR1[] = {{26, DF_MV_CLUB_SMASH}};
static const df_branch BR_EUOPLOCEPHALUS[] = {
    {"spiked_shoulder", "刺肩威慑包头龙", "肩上的刺更长，转身反扑快", {0.9, 1.0, 1.0, 1.2}, LEARN_EUOPLOCEPHALUS_BR0, 1},
    {"mace_tail", "巨锤重甲包头龙", "甲壳最厚，尾锤最大", {1.2, 1.0, 1.2, 0.7}, LEARN_EUOPLOCEPHALUS_BR1, 1},
};
static const df_learn LEARN_DIMORPHODON[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_PEBBLE_KICK}, {6, DF_MV_MUD_COAT}, {10, DF_MV_EMBER_SPIT}, {12, DF_MV_WING_DUCK}, {15, DF_MV_JAW_SNAP}, {19, DF_MV_FEATHER_TUCK}, {24, DF_MV_LIGHTNING_DIVE}, {29, DF_MV_ASH_BLAST}, {34, DF_MV_BOULDER_TOSS}};
static const df_learn LEARN_BEIPIAOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {5, DF_MV_ROAR_RALLY}, {9, DF_MV_BARK_SNAP}, {14, DF_MV_HEAD_BUTT}, {16, DF_MV_WATER_COUNTER}, {18, DF_MV_GASTROLITH_REST}, {23, DF_MV_SHALE_RAIN}, {28, DF_MV_ALLUVIAL_RUSH}, {33, DF_MV_VINE_SNARE}};
static const df_learn LEARN_BEIPIAOSAURUS_BR0[] = {{26, DF_MV_TAIL_LASH}};
static const df_learn LEARN_BEIPIAOSAURUS_BR1[] = {{26, DF_MV_GASTROLITH_REST}};
static const df_branch BR_BEIPIAOSAURUS[] = {
    {"canopy_reach", "树冠采叶北票龙", "胳膊长，够得着树顶的叶子", {1.0, 1.0, 0.9, 1.2}, LEARN_BEIPIAOSAURUS_BR0, 1},
    {"wide_belly", "宽腹囤食北票龙", "肚子大，囤得下一冬的粮", {1.2, 1.0, 1.1, 0.8}, LEARN_BEIPIAOSAURUS_BR1, 1},
};
static const df_learn LEARN_SHANTUNGOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_MUD_COAT}, {10, DF_MV_SLOW_PACE}, {15, DF_MV_CURL_GUARD}, {20, DF_MV_SAIL_HEAT}, {30, DF_MV_HORN_CHARGE}, {40, DF_MV_SOLAR_CREST}, {42, DF_MV_THERMAL_WAVE}};
static const df_phase PH_SHANTUNGOSAURUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "巨型山东龙抖开厚重脊甲，低沉号鸣震动整座崖壁！"},
    {0.5, DF_FIELD_GASTROLITH_FLAT, {2, {{DF_STAT_DEF, 1}, {DF_STAT_ATK, 1}}}, "山东龙昂首踏裂岩滩，掀起「南洋杉胃石滩」尘烟进入二阶段！"},
};
static const df_learn LEARN_YUTYRANNUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_HORN_CHARGE}, {10, DF_MV_SHALE_RAIN}, {15, DF_MV_BONE_BRACE}, {20, DF_MV_ALLUVIAL_RUSH}, {25, DF_MV_THERMAL_WAVE}, {30, DF_MV_DOME_RAM}, {40, DF_MV_FEATHER_BLAZE}};
static const df_phase PH_YUTYRANNUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "羽暴龙抖落一身暗红粗羽，盯着来者发出闷雷般的吼声！"},
    {0.5, DF_FIELD_VOLCANIC_RIFT, {2, {{DF_STAT_ATK, 1}, {DF_STAT_SPD, 1}}}, "羽暴龙彻底撕开伪装，浑身绒羽裹挟热浪引动「暗色岩火山裂谷」！"},
};
static const df_learn LEARN_TYRANNOSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {10, DF_MV_ASH_VORTEX}, {15, DF_MV_BONE_BRACE}, {20, DF_MV_ALLUVIAL_RUSH}, {25, DF_MV_DOME_RAM}, {30, DF_MV_ASH_BLAST}, {40, DF_MV_JAW_CRUSHER}};
static const df_phase PH_TYRANNOSAURUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "霸王龙压低巨颅迈步而出，地面石子随着步点轻轻跳动！"},
    {0.5, DF_FIELD_ECHO_CANYON, {1, {{DF_STAT_ATK, 2}}}, "霸王龙闭口送出沉闷次声波，触发「回音共鸣峡谷」震响全场！"},
};
static const df_learn LEARN_DEINOCHEIRUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_EMBER_SPIT}, {10, DF_MV_STATIC_FEATHER}, {15, DF_MV_WING_DUCK}, {20, DF_MV_LIGHTNING_DIVE}, {25, DF_MV_MUD_SPLASH}, {30, DF_MV_SLOW_PACE}, {40, DF_MV_TIDE_ROAR}};
static const df_phase PH_DEINOCHEIRUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "恐手龙晃动背脊高帆踏出浅水，巨爪划开水雾发出破空尖啸！"},
    {0.5, DF_FIELD_TAR_PIT, {1, {{DF_STAT_SPD, 2}}}, "恐手龙搅翻湿地底泥化作「莫里森沥青潭」，身形更显鬼魅疾速！"},
};
static const df_learn LEARN_SUPERSAURUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_NEST_NAP}, {10, DF_MV_ECHO_GALE}, {15, DF_MV_MIRE_GUARD}, {20, DF_MV_ASH_VORTEX}, {25, DF_MV_CARNIAN_BOLT}, {30, DF_MV_RIFT_BELLOW}, {40, DF_MV_THUNDER_WHIP}};
static const df_phase PH_SUPERSAURUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "超龙缓步踏上礁岸高台，长尾在半空缓缓卷起一圈气流！"},
    {0.5, DF_FIELD_STORM_MARSH, {2, {{DF_STAT_ATK, 1}, {DF_STAT_SPD, 1}}}, "超龙鞭尾突破音障炸裂天云，引来「卡尼期雷暴泽」闪电狂涌！"},
};
static const df_learn LEARN_DREADNOUGHTUS[] = {{1, DF_MV_CLAW_SWIPE}, {1, DF_MV_NEST_NAP}, {10, DF_MV_MUD_SPLASH}, {15, DF_MV_WATER_COUNTER}, {20, DF_MV_FLOOD_SURGE}, {25, DF_MV_PACK_HOWL}, {30, DF_MV_CREST_HORN}, {40, DF_MV_TITAN_STOMP}};
static const df_phase PH_DREADNOUGHTUS[] = {
    {1.0, DF_NONE, {0, {{0, 0}}}, "无畏巨龙仰天长吟一声，沉重四柱如山岳立在石坛正中！"},
    {0.5, DF_FIELD_VOLCANIC_RIFT, {2, {{DF_STAT_DEF, 1}, {DF_STAT_ATK, 1}}}, "无畏巨龙重踏大地唤醒裂谷余温，全维威势毫无保留地绽放！"},
};
const df_species DF_SPECIES[DF_NSPECIES] = {
    [DF_SP_PARASAUR] = {"parasaur", "副栉龙", DF_LINE_HORN, DF_VALUE_CORNERED, {62, 50, 66, 40}, 0, 0, 0, LEARN_PARASAUR, 12, 2, 2, BR_PARASAUR, NULL, 0, 0, 0, 0},
    [DF_SP_SPINO] = {"spino", "棘龙", DF_LINE_SAIL, DF_VALUE_GLUTTON, {45, 55, 45, 60}, 0, 0, 0, LEARN_SPINO, 15, 2, 2, BR_SPINO, NULL, 0, 0, 1, 0},
    [DF_SP_TAPEJARA] = {"tapejara", "古神翼龙", DF_LINE_WING, DF_VALUE_HERD, {65, 40, 55, 45}, 0, 0, 0, LEARN_TAPEJARA, 13, 2, 0, NULL, NULL, 0, 0, 2, 0},
    [DF_SP_ANUROGNATHUS] = {"anurognathus", "蛙嘴龙", DF_LINE_WING, DF_VALUE_ENDOTHERM, {42, 48, 42, 70}, 0, 0, 0, LEARN_ANUROGNATHUS, 12, 2, 2, BR_ANUROGNATHUS, NULL, 0, 0, 3, 1},
    [DF_SP_BARYONYX] = {"baryonyx", "重爪龙", DF_LINE_SAIL, DF_VALUE_GLUTTON, {56, 62, 46, 50}, 0, 0, 0, LEARN_BARYONYX, 12, 2, 2, BR_BARYONYX, NULL, 0, 0, 1, 1},
    [DF_SP_VELOCIRAPTOR] = {"velociraptor", "伶盗龙", DF_LINE_RAPTOR, DF_VALUE_PREDATOR, {48, 60, 44, 66}, 0, 0, 0, LEARN_VELOCIRAPTOR, 10, 2, 2, BR_VELOCIRAPTOR, NULL, 0, 0, 3, 2},
    [DF_SP_EDAPHOSAURUS] = {"edaphosaurus", "帆背龙", DF_LINE_SAIL, DF_VALUE_ENDOTHERM, {54, 56, 50, 50}, 0, 0, 0, LEARN_EDAPHOSAURUS, 9, 2, 2, BR_EDAPHOSAURUS, NULL, 0, 0, 2, 1},
    [DF_SP_PROTOCERATOPS] = {"protoceratops", "原角龙", DF_LINE_HORN, DF_VALUE_AMBUSH, {58, 54, 60, 38}, 0, 0, 0, LEARN_PROTOCERATOPS, 10, 2, 2, BR_PROTOCERATOPS, NULL, 0, 0, 3, 0},
    [DF_SP_MICRORAPTOR] = {"microraptor", "小盗龙", DF_LINE_RAPTOR, DF_VALUE_PREDATOR, {46, 58, 42, 68}, 0, 0, 0, LEARN_MICRORAPTOR, 9, 2, 2, BR_MICRORAPTOR, NULL, 0, 1, 2, 2},
    [DF_SP_COELOPHYSIS] = {"coelophysis", "腔骨龙", DF_LINE_RAPTOR, DF_VALUE_GLUTTON, {52, 58, 48, 62}, 0, 0, 0, LEARN_COELOPHYSIS, 9, 2, 0, NULL, NULL, 0, 0, 3, 2},
    [DF_SP_PLATEOSAURUS] = {"plateosaurus", "板龙", DF_LINE_LONGNECK, DF_VALUE_HERD, {55, 55, 55, 45}, 0, 0, 0, LEARN_PLATEOSAURUS, 10, 2, 0, NULL, NULL, 0, 0, 2, 2},
    [DF_SP_MAIASAURA] = {"maiasaura", "慈母龙", DF_LINE_HORN, DF_VALUE_HERD, {58, 50, 65, 40}, 0, 0, 0, LEARN_MAIASAURA, 10, 2, 2, BR_MAIASAURA, NULL, 0, 0, 0, 1},
    [DF_SP_MINMI] = {"minmi", "敏迷龙", DF_LINE_ARMOR, DF_VALUE_PREDATOR, {50, 60, 45, 50}, 0, 0, 0, LEARN_MINMI, 10, 2, 2, BR_MINMI, NULL, 0, 0, 0, 2},
    [DF_SP_AMARGASAURUS] = {"amargasaurus", "阿玛加龙", DF_LINE_LONGNECK, DF_VALUE_PREDATOR, {56, 60, 52, 46}, 0, 0, 0, LEARN_AMARGASAURUS, 10, 2, 2, BR_AMARGASAURUS, NULL, 0, 1, 1, 2},
    [DF_SP_PSITTACOSAURUS] = {"psittacosaurus", "鹦鹉嘴龙", DF_LINE_FEATHER_HERB, DF_VALUE_CORNERED, {65, 52, 58, 38}, 0, 0, 0, LEARN_PSITTACOSAURUS, 10, 2, 0, NULL, NULL, 0, 0, 1, 2},
    [DF_SP_ORYCTODROMEUS] = {"oryctodromeus", "掘奔龙", DF_LINE_FEATHER_HERB, DF_VALUE_PREDATOR, {56, 52, 52, 56}, 0, 0, 0, LEARN_ORYCTODROMEUS, 9, 2, 2, BR_ORYCTODROMEUS, NULL, 0, 1, 2, 1},
    [DF_SP_PTERODAUSTRO] = {"pterodaustro", "南翼龙", DF_LINE_WING, DF_VALUE_ENDOTHERM, {68, 42, 64, 32}, 0, 0, 0, LEARN_PTERODAUSTRO, 10, 2, 0, NULL, NULL, 0, 1, 3, 0},
    [DF_SP_MICROPACHY] = {"micropachy", "微肿头龙", DF_LINE_DOME, DF_VALUE_AMBUSH, {45, 50, 45, 65}, 0, 0, 0, LEARN_MICROPACHY, 10, 2, 0, NULL, NULL, 0, 0, 0, 3},
    [DF_SP_BOREALOPELTA] = {"borealopelta", "北方盾龙", DF_LINE_ARMOR, DF_VALUE_GLUTTON, {54, 58, 56, 46}, 0, 0, 0, LEARN_BOREALOPELTA, 10, 2, 0, NULL, NULL, 0, 1, 1, 1},
    [DF_SP_STEGOCERAS] = {"stegoceras", "剑角龙", DF_LINE_DOME, DF_VALUE_AMBUSH, {52, 54, 56, 50}, 0, 0, 0, LEARN_STEGOCERAS, 10, 2, 2, BR_STEGOCERAS, NULL, 0, 1, 3, 2},
    [DF_SP_PACHYCEPHALOSAURUS] = {"pachycephalosaurus", "肿头龙", DF_LINE_DOME, DF_VALUE_AMBUSH, {62, 56, 68, 34}, 0, 0, 0, LEARN_PACHYCEPHALOSAURUS, 10, 2, 2, BR_PACHYCEPHALOSAURUS, NULL, 0, 1, 3, 2},
    [DF_SP_BRACHIOSAURUS] = {"brachiosaurus", "腕龙", DF_LINE_LONGNECK, DF_VALUE_HERD, {68, 52, 60, 34}, 0, 0, 0, LEARN_BRACHIOSAURUS, 9, 2, 2, BR_BRACHIOSAURUS, NULL, 0, 1, 0, 2},
    [DF_SP_EUOPLOCEPHALUS] = {"euoplocephalus", "包头龙", DF_LINE_ARMOR, DF_VALUE_ENDOTHERM, {60, 50, 65, 30}, 0, 0, 0, LEARN_EUOPLOCEPHALUS, 10, 2, 2, BR_EUOPLOCEPHALUS, NULL, 0, 1, 0, 1},
    [DF_SP_DIMORPHODON] = {"dimorphodon", "双型齿翼龙", DF_LINE_WING, DF_VALUE_CORNERED, {50, 65, 45, 55}, 0, 0, 0, LEARN_DIMORPHODON, 10, 2, 0, NULL, NULL, 0, 1, 2, 0},
    [DF_SP_BEIPIAOSAURUS] = {"beipiaosaurus", "北票龙", DF_LINE_FEATHER_HERB, DF_VALUE_PREDATOR, {60, 48, 62, 40}, 0, 0, 0, LEARN_BEIPIAOSAURUS, 10, 2, 2, BR_BEIPIAOSAURUS, NULL, 0, 1, 3, 1},
    [DF_SP_SHANTUNGOSAURUS] = {"shantungosaurus", "山东龙", DF_LINE_HORN, DF_VALUE_CORNERED, {110, 85, 105, 50}, 1, 0, 0, LEARN_SHANTUNGOSAURUS, 8, 2, 0, NULL, PH_SHANTUNGOSAURUS, 2, 2, 0, 0},
    [DF_SP_YUTYRANNUS] = {"yutyrannus", "羽暴龙", DF_LINE_RAPTOR, DF_VALUE_GLUTTON, {80, 95, 100, 75}, 1, 0, 0, LEARN_YUTYRANNUS, 8, 2, 0, NULL, PH_YUTYRANNUS, 2, 2, 1, 0},
    [DF_SP_TYRANNOSAURUS] = {"tyrannosaurus", "霸王龙", DF_LINE_RAPTOR, DF_VALUE_AMBUSH, {80, 100, 75, 95}, 1, 0, 0, LEARN_TYRANNOSAURUS, 8, 2, 0, NULL, PH_TYRANNOSAURUS, 2, 2, 2, 0},
    [DF_SP_DEINOCHEIRUS] = {"deinocheirus", "恐手龙", DF_LINE_FEATHER_HERB, DF_VALUE_PREDATOR, {75, 80, 80, 110}, 1, 0, 0, LEARN_DEINOCHEIRUS, 8, 2, 0, NULL, PH_DEINOCHEIRUS, 2, 2, 0, 1},
    [DF_SP_SUPERSAURUS] = {"supersaurus", "超龙", DF_LINE_LONGNECK, DF_VALUE_ENDOTHERM, {95, 90, 95, 65}, 1, 0, 0, LEARN_SUPERSAURUS, 8, 2, 0, NULL, PH_SUPERSAURUS, 2, 2, 1, 1},
    [DF_SP_DREADNOUGHTUS] = {"dreadnoughtus", "无畏巨龙", DF_LINE_LONGNECK, DF_VALUE_HERD, {85, 85, 85, 85}, 1, 0, 0, LEARN_DREADNOUGHTUS, 8, 2, 0, NULL, PH_DREADNOUGHTUS, 2, 2, 2, 1},
};

const df_move DF_MOVES[DF_NMOVES] = {
    [DF_MV_GATHER] = {"gather", "喘口气", "收步歇一口气，攒回 5 点元气。随时可用，但这回合挨打会更疼。", DF_TYPE_CARE, 0, -1, 0, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BRACE] = {"brace", "扎稳硬顶", "四肢压低重心硬顶一回合，挡下大半攻击伤害。不能连续两回合使用。", DF_TYPE_CARE, 0, -1, 1, 1, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_CLAW_SWIPE] = {"claw_swipe", "利爪扑击", "贴地窜上去划出一爪。基础搏击招，打哪一族都是一倍。", DF_TYPE_STRIKE, 40, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_TAIL_LASH] = {"tail_lash", "长尾扫击", "借着腰胯发力甩出长尾，把面前对手扫开。", DF_TYPE_STRIKE, 55, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_JAW_SNAP] = {"jaw_snap", "狠狠一咬", "张开布满锯齿的颌骨死死咬住，劲头极沉。", DF_TYPE_STRIKE, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_STRUGGLE] = {"struggle", "拼命一扑", "退无可退时豁出性命扑上去，自身也会受点震伤。", DF_TYPE_STRIKE, 50, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.25, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_ROAR_RALLY] = {"roar_rally", "仰头鼓劲", "昂首喷气给自己鼓劲，扑击力提升，但会先消耗一点体力。", DF_TYPE_CARE, 0, -1, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.125, 0.0, -1.0, 0.0, {1, {{DF_STAT_ATK, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_NEST_NAP] = {"nest_nap", "趴沙打盹", "缩进干燥沙窝歇一会，回复一半体力，顺便把骨刺抖落。", DF_TYPE_CARE, 0, -1, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.5, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_MARK_LEAK, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_GASTROLITH_REST] = {"gastrolith_rest", "吞石养胃", "吞下圆润胃石理顺肠胃，回复三成体力并清掉骨刺伤势。", DF_TYPE_CARE, 0, -1, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.3, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_MARK_LEAK, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BASK_SUN] = {"bask_sun", "晒背回血", "舒展背脊沐浴阳光，回复四成体力。", DF_TYPE_CARE, 0, -1, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.4, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_MUD_COAT] = {"mud_coat", "裹层泥甲", "在河滩滚上一层干泥甲，护甲提升，五回合内全队招式不怕缠住。", DF_TYPE_CARE, 0, -1, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {1, {{DF_STAT_DEF, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_MARK_STOCK, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 1, DF_MARK_STOCK, "flag"},
    [DF_MV_SLOW_PACE] = {"slow_pace", "匀气省力", "放匀呼吸保留气力，脚程提升，五回合内全队出招少耗 1 点元气。", DF_TYPE_CARE, 0, -1, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {1, {{DF_STAT_SPD, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_MARK_LOWPOWER, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 1, DF_MARK_LOWPOWER, "flag"},
    [DF_MV_FEATHER_TUCK] = {"feather_tuck", "收羽蓄势", "收拢羽毛贴地蓄势，护甲与脚程同时提高。", DF_TYPE_CARE, 0, -1, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {2, {{DF_STAT_DEF, 1}, {DF_STAT_SPD, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_DUST_FEINT] = {"dust_feint", "急转闪躲", "摆动僵直尾杆急停变向，身法提升，更难被打中。", DF_TYPE_CARE, 0, -1, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {1, {{DF_STAT_EVA, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_DROWSE_HISS] = {"drowse_hiss", "哼催眠曲", "发出节奏平稳的低频喘息，让对手犯困陷入蛰眠。", DF_TYPE_CARE, 0, 80, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_STATUS_DROWSE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_WARNING_CALL] = {"warning_call", "瞪眼吓唬", "竖起头冠死死盯住对手，同时削弱对方的扑击力与脚程。", DF_TYPE_CARE, 0, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {2, {{DF_STAT_ATK, -1}, {DF_STAT_SPD, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_VINE_SNARE] = {"vine_snare", "藤蔓绊脚", "掀翻一丛粗韧树蕨缠住对方脚步，封住一招两回合。", DF_TYPE_CARE, 0, 90, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 2, 0, 0, "被粗蕨藤缠住了腿", DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_CURL_GUARD] = {"curl_guard", "缩肚硬扛", "护住柔软腹腔硬吃冲击，挡住强攻时顺带缓回八分之一体力。", DF_TYPE_CARE, 0, -1, 2, 1, {0.125, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_TAIL_PARRY] = {"tail_parry", "骨刺反弹", "迎着扑击亮出肩棘尾锤，挡下强攻时反震对手八分之一体力。", DF_TYPE_CARE, 0, -1, 2, 1, {0.0, 0.125, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_WING_DUCK] = {"wing_duck", "收翼闪开", "贴地收拢翼膜灵巧闪卸，挡住强攻后还能省回 2 点元气。", DF_TYPE_CARE, 0, -1, 1, 1, {0.0, 0.0, 2, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_WATER_COUNTER] = {"water_counter", "踩水卸力", "踏水侧身把来势带偏，挡住强攻后让对手白耗 3 点元气。", DF_TYPE_CARE, 0, -1, 2, 1, {0.0, 0.0, 0, 3, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BONE_BRACE] = {"bone_brace", "骨甲格挡", "把厚实骨板斜迎上去，挡住强攻后自身护甲再升一级。", DF_TYPE_CARE, 0, -1, 2, 1, {0.0, 0.0, 0, 0, {1, {{DF_STAT_DEF, 1}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_MIRE_GUARD] = {"mire_guard", "守住窝口", "背靠岩壁稳守巢口，挡住强攻后挫伤对手扑击力。", DF_TYPE_CARE, 0, -1, 3, 1, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {1, {{DF_STAT_ATK, -1}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_MEMBRANE_SEAL] = {"membrane_seal", "闭眼放电", "闭合瞬膜迎着雷光甩出静电一击，彻底平息「卡尼期雷暴泽」的受惊乱流。", DF_TYPE_THUNDER, 35, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_FIELD_STORM_MARSH, DF_FIELD_STORM_MARSH, 0, DF_NONE, NULL},
    [DF_MV_STORM_SPARK] = {"storm_spark", "摩擦起电", "干燥沙尘摩擦起电扑向对手，四回合内每回合末多回 1 点元气。", DF_TYPE_THUNDER, 45, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_MARK_HEARTBEAT, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 1, DF_MARK_HEARTBEAT, NULL},
    [DF_MV_STATIC_FEATHER] = {"static_feather", "绒毛放电", "抖落带着旱季静电的绒毛噼啪电击对手，对重甲长颈格外管用。", DF_TYPE_THUNDER, 60, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_LIGHTNING_DIVE] = {"lightning_dive", "雷云俯冲", "借着雷暴云下沉气流高速俯冲劈下，专破笨重护甲。", DF_TYPE_THUNDER, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_CARNIAN_BOLT] = {"carnian_bolt", "当头霹雳", "引动洪积雷暴云层轰然炸落，有概率把对手震得惊厥发木。", DF_TYPE_THUNDER, 80, 90, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.25, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_STATUS_STUN, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_THUNDER_WHIP] = {"thunder_whip", "雷鞭甩尾", "超龙专属绝招。极长鞭尾突破音障抽裂空气，炸出雷鸣般冲击波。", DF_TYPE_THUNDER, 95, 95, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_SAND_PUFF] = {"sand_puff", "扬沙迷眼", "甩尾卷起干沙扑向对面眼眶，有概率压低对手准头。", DF_TYPE_SANDSTORM, 45, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.4, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_ACC, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_DUST_SQUALL] = {"dust_squall", "卷起风沙", "搅动内陆盆地干燥沙尘卷向对手，最克依赖轻盈翼膜与测距视觉的龙族。", DF_TYPE_SANDSTORM, 60, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_ECHO_GALE] = {"echo_gale", "峡谷旋风", "呼啸狂风贴着砂岩壁盘旋扑出，卷得对手站立不稳。", DF_TYPE_SANDSTORM, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_ASH_VORTEX] = {"ash_vortex", "灰沙风暴", "混着火山灰的浓烈风暴吞没半个场地，威力十足且扰乱视线。", DF_TYPE_SANDSTORM, 85, 90, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.35, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_ACC, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_SONAR_CREST] = {"sonar_crest", "乘风突进", "乘风舒展长羽或翼膜借力突进，有概率顺势拉高自身脚程。", DF_TYPE_SANDSTORM, 85, 95, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.3, 0.0, {1, {{DF_STAT_SPD, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_EMBER_SPIT] = {"ember_spit", "飞溅火星", "擦石溅起一串干燥火星子扑向对面，顺手烧掉身上挂着的棘刺。", DF_TYPE_WILDFIRE, 45, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_MARK_LEAK, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BRUSH_FIRE] = {"brush_fire", "野草着火", "借高氧旱风把干蕨火星滚过去，最伤披着蓬松绒羽的龙族。", DF_TYPE_WILDFIRE, 60, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_EMBER_BITE] = {"ember_bite", "火牙猛咬", "滚烫吐息裹着利齿狠咬上去，有概率在对方身上留下灼伤刺痛。", DF_TYPE_WILDFIRE, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.3, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_MARK_LEAK, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_ASH_BLAST] = {"ash_blast", "岩缝喷火", "踏裂赤红岩缝掀出热浪灰烟，重创对手并有概率吓得对方发木。", DF_TYPE_WILDFIRE, 80, 90, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.25, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_STATUS_STUN, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_FEATHER_BLAZE] = {"feather_blaze", "火羽扑击", "羽暴龙专属绝招。裹满暗红绒羽如烈焰般猛扑撕咬，越战越凶。", DF_TYPE_WILDFIRE, 95, 90, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {1, {{DF_STAT_ATK, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_MUD_SPLASH] = {"mud_splash", "溅泥水花", "在浅滩狠踩一脚溅起黑泥水花，糊住视线压低对手准头。", DF_TYPE_MUDSLIDE, 50, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.35, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_ACC, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_ALLUVIAL_RUSH] = {"alluvial_rush", "泥流冲撞", "借雨季浑浊泥流顺坡猛扑，沉重甲壳与柱腿一陷进去便难以脱身。", DF_TYPE_MUDSLIDE, 65, 100, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_TAR_TRAP] = {"tar_trap", "泥坑陷脚", "把对手诱进深泥坑踩个结实，有概率将对方一招缠住两回合。", DF_TYPE_MUDSLIDE, 55, 95, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.35, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 2, 0, 0, "脚爪陷进了黏稠泥潭", DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_FLOOD_SURGE] = {"flood_surge", "泥浪拍打", "掀动河湾泥沙浪潮扑砸下去，连重甲巨兽都站不稳脚跟。", DF_TYPE_MUDSLIDE, 75, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_MIRE_CRUSH] = {"mire_crush", "泥洪狂涛", "携泥沙洪流全力冲撞，威力惊人但自身也要承受反震。", DF_TYPE_MUDSLIDE, 90, 85, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.2, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_TIDE_ROAR] = {"tide_roar", "巨爪劈浪", "恐手龙专属绝招。一米长镰刀巨爪劈开水雾狂扫而下，撕裂护甲。", DF_TYPE_MUDSLIDE, 95, 95, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.4, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_DEF, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_PEBBLE_KICK] = {"pebble_kick", "后蹬碎石", "后肢猛蹬地面甩出尖锐砾石，专敲中空薄壁头冠与细脆翅骨。", DF_TYPE_ROCKFALL, 45, 95, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_GRAVEL_FLING] = {"gravel_fling", "甩尾飞石", "粗尾贴地一扫掀飞满地碎石，砸得对手无处躲闪。", DF_TYPE_ROCKFALL, 60, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_SHALE_RAIN] = {"shale_rain", "落石如雨", "削落岩壁上的尖锐薄页岩片如雨砸下，极易打中要害。", DF_TYPE_ROCKFALL, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.25, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BOULDER_TOSS] = {"boulder_toss", "山崖崩石", "猛震山崖滚下成块巨砾，砸中便叫对方筋骨剧痛。", DF_TYPE_ROCKFALL, 85, 85, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_NOON_GLARE] = {"noon_glare", "日头暴晒", "把对手逼到毫无荫蔽的正午烈日下耗着，磨掉对方 2 点元气。", DF_TYPE_SCORCH, 40, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 2, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_SAIL_HEAT] = {"sail_heat", "烈日热浪", "鼓动温室闷热气流扑向对手，背帆与实心厚颅最怕过热中暑。", DF_TYPE_SCORCH, 55, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_THERMAL_WAVE] = {"thermal_wave", "闷热焦风", "干热荒原风滚滚压过来，有概率晒得对手脚程变慢。", DF_TYPE_SCORCH, 65, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.4, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_SPD, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_GREENHOUSE_BAKE] = {"greenhouse_bake", "烤干地皮", "如三叠极热荒原般连炙带烤，有概率留下干裂伤痛印记。", DF_TYPE_SCORCH, 80, 85, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.3, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_MARK_LEAK, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_SOLAR_CREST] = {"solar_crest", "顶着烈日", "山东龙专属绝招。迎着烈日扬起巨型脊背踏步压境，顺势舒展筋骨回血。", DF_TYPE_SCORCH, 85, 100, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.2, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_HEAD_BUTT] = {"head_butt", "低头顶撞", "把脑袋一低稳稳顶上去，实打实的钝击力道。", DF_TYPE_CRASH, 50, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_HORN_CHARGE] = {"horn_charge", "角盾冲锋", "顶着颈盾和眉角全速迈步猛撞，轻骨脆羽的龙族根本吃不住。", DF_TYPE_CRASH, 65, 100, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_CLUB_SMASH] = {"club_smash", "尾锤重砸", "抡起沉甸甸的骨质尾锤横向猛击，有概率砸出骨刺伤势。", DF_TYPE_CRASH, 75, 90, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.3, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_MARK_LEAK, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_DOME_RAM] = {"dome_ram", "铁头猛撞", "助跑后拿二十五公分厚的实心颅顶骨穹狠狠轰过去。", DF_TYPE_CRASH, 85, 85, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_TITAN_STOMP] = {"titan_stomp", "跺地震山", "无畏巨龙专属绝招。几十吨巨躯抬足重踏，连整座峡谷都要抖三抖。", DF_TYPE_CRASH, 95, 95, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {1, {{DF_STAT_DEF, 1}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_JAW_CRUSHER] = {"jaw_crusher", "霸王咬", "霸王龙专属绝招。白垩纪最强咬合力瞬间倾泻，无人敢正面硬接。", DF_TYPE_CRASH, 100, 90, 5, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_BARK_SNAP] = {"bark_snap", "一声大吼", "放开喉咙发出一声短促爆喝，震得中空骨冠与敏锐吻部生疼。", DF_TYPE_ROAR, 45, 100, 1, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_CREST_HORN] = {"crest_horn", "头冠长号", "气流灌进管状鼻骨共鸣冠吹出苍凉长号，声波滚滚传开。", DF_TYPE_ROAR, 55, 100, 2, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_PACK_HOWL] = {"pack_howl", "连声低吼", "呼应远处风声发出连绵低吼，让擅长共鸣的角冠与棘帆龙浑身发颤。", DF_TYPE_ROAR, 70, 95, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, -1.0, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_INFRASOUND] = {"infrasound", "低频震吓", "闭口从胸腔送出极低频次声波，有概率直接把对手震得耳石失衡发木。", DF_TYPE_ROAR, 75, 90, 3, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.3, 0.0, {0, {{0, 0}}}, {0, {{0, 0}}}, DF_NONE, DF_NONE, DF_NONE, DF_STATUS_STUN, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
    [DF_MV_RIFT_BELLOW] = {"rift_bellow", "震天龙吟", "穿破岩层的震天龙吟，声浪冲击下连护甲架势都会跟着散掉。", DF_TYPE_ROAR, 85, 95, 4, 0, {0.0, 0.0, 0, 0, {0, {{0, 0}}}, {0, {{0, 0}}}}, 0.0, 0.0, 0.0, 0.35, 0.0, {0, {{0, 0}}}, {1, {{DF_STAT_DEF, -1}}}, DF_NONE, DF_NONE, DF_NONE, DF_NONE, 0, 0, 0, NULL, DF_NONE, DF_NONE, 0, DF_NONE, NULL},
};

const df_named DF_TYPES[DF_NTYPES] = {{"strike", "搏击"}, {"care", "调息"}, {"thunder", "落雷"}, {"sandstorm", "沙暴"}, {"wildfire", "野火"}, {"mudslide", "泥洪"}, {"rockfall", "飞石"}, {"scorch", "酷暑"}, {"crash", "重撞"}, {"roar", "震吼"}};
const df_named DF_LINES[DF_NLINES] = {{"horn", "角冠龙族"}, {"sail", "棘帆龙族"}, {"wing", "翼龙族"}, {"armor", "甲龙族"}, {"feather_herb", "羽草龙族"}, {"longneck", "巨颈龙族"}, {"raptor", "驰龙族"}, {"dome", "厚颅龙族"}};
const double DF_TYPE_CHART[DF_NTYPES][DF_NLINES] = {
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0},
    {1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0},
    {1.0, 1.0, 1.0, 2.0, 1.0, 2.0, 1.0, 0.5},
    {0.5, 1.0, 2.0, 1.0, 1.0, 1.0, 1.0, 2.0},
    {1.0, 0.5, 1.0, 1.0, 2.0, 1.0, 2.0, 1.0},
    {1.0, 1.0, 0.5, 2.0, 1.0, 2.0, 1.0, 1.0},
    {2.0, 1.0, 2.0, 1.0, 1.0, 1.0, 0.5, 1.0},
    {1.0, 2.0, 1.0, 1.0, 1.0, 0.5, 1.0, 2.0},
    {1.0, 1.0, 1.0, 0.5, 2.0, 1.0, 2.0, 1.0},
    {2.0, 2.0, 1.0, 1.0, 0.5, 1.0, 1.0, 1.0},
};
const df_named DF_STATUS_NAMES[DF_NSTATUS] = {{"stun", "惊厥"}, {"drowse", "蛰眠"}};
const df_field DF_FIELDS[DF_NFIELDS] = {
    {"storm_marsh", "卡尼期雷暴泽", "三叠纪强雷暴气压乱流，伙伴出招有三成概率被惊得打偏。使出「闭眼放电」可平息。", 0},
    {"tar_pit", "莫里森沥青潭", "黏稠沥青与流沙每回合末缠住我方一招两回合。提前裹上「泥壳护身」可防粘。", 0},
    {"echo_canyon", "回音共鸣峡谷", "岩壁低频回响震荡耳石，挨打时有三成概率陷入「惊厥」。喂「苏铁醒神果」可解。", 0},
    {"gastrolith_flat", "南洋杉胃石滩", "粗硬针叶与苏铁难消化，回血招式要吞胃石磨两回合才生效。", 0},
    {"volcanic_rift", "暗色岩火山裂谷", "地裂热浪蒸腾体液，每回合末场上伙伴扣减十六分之一最大体力。", 0},
    {"high_o2_fern", "高氧蕨林", "中生代高氧密林，暴击与野火势头更猛。", 1},
    {"polar_frost", "极地雪林", "高纬度寒风雪林，每回合考验恒温耐力。", 1},
    {"epoch_vortex", "叠层风暴眼", "三纪元地貌交错翻涌，考验全队临场应变。", 1},
};
const df_mark DF_MARKS[DF_NMARKS] = {
    {"stock", "裹泥护身", "泥", "裹着干泥壳：五回合内全队招式不会被沥青或藤蔓缠住。", 5},
    {"leak", "骨刺挂伤", "刺", "被碎石棘刺擦伤：每回合末掉最大体力的十二分之一，用调息洗清可抖落。", 4},
    {"lowpower", "匀气省力", "省", "放慢呼吸节奏：五回合内全队招式少耗 1 点元气（最少耗 1 点）。", 5},
    {"heartbeat", "林间喘息", "息", "踏稳步频喘气：四回合内每回合末场上伙伴多回 1 点元气。", 4},
};
const df_value DF_VALUES[DF_NVALUES] = {
    {"predator", "捕猎本能", "盯上羽草和奔跑的驰龙，扑起来格外凶狠。", "对驰龙族、羽草龙族造成的伤害提高一成。"},
    {"endotherm", "温血恒定", "呼吸体温稳稳当当，刮沙也不眯眼，天冷也不犯困。", "命中不会被降低，也不会陷入蛰眠。"},
    {"herd", "结阵护幼", "自己退下来歇息前，总不忘回头护着接替上场的同伴。", "主动换下场时，接替上场的伙伴回复一成体力。"},
    {"ambush", "应激突袭", "神经绷得像拉满的弓弦，一照面就先蹿出去了。", "面对擂台主或荒野首领时，第一回合必定先出手。"},
    {"glutton", "骨线暴长", "胃口好得惊人，刚吃饱没多久个头又窜一截。", "打赢对局后多拿一成经验。"},
    {"cornered", "困兽锁瞳", "越是退到悬崖边上，两只眼睛盯得越死。", "体力低于三分之一时，使出的招式绝不落空。"},
};
const df_arch DF_ARCHS[DF_NARCH] = {
    {"free_range", "荒野散牧", "放归山野撒欢，借荒原风火之势。野火、泥洪招式伤害高一成；招式被缠住时多缠一回合。"},
    {"paddock", "牧栏精饲", "在牧栏细心补钙料、养得骨板厚实。护甲高一成；习惯指令，招式被缠住时少缠一回合。"},
};
const df_spirit DF_SPIRITS[DF_NSPIRITS] = {
    {"brave", "绝境反扑", "身边就剩这一只伙伴了，拼尽气力豁出去一搏！伤害翻倍！"},
    {"innov", "奇招破局", ""},
    {"together", "群龙齐心", "全队每只伙伴都上场顶过一阵，这一仗大伙齐心拿下！经验多两成！"},
};
const df_card DF_CARDS[DF_NCARDS] = {
    {"wind", "疾风掠影", "风", "亮出后，这一场全队脚程提高一级。", 2, {1, {{DF_STAT_SPD, 1}}}, 0},
    {"forest", "密林潜行", "林", "亮出后，这一场全队护甲提高一级。", 4, {1, {{DF_STAT_DEF, 1}}}, 0},
    {"blaze", "荒火突袭", "火", "亮出后，这一场全队扑击力提高一级。", 6, {1, {{DF_STAT_ATK, 1}}}, 0},
    {"hill", "巨岩不动", "山", "亮出后三回合内，全队不受惊厥与蛰眠影响。", 8, {0, {{0, 0}}}, 3},
};
const df_form_meta DF_FORMS[4] = {{"破壳", "破壳期", 1.0, 0, 1}, {"亚成体", "亚成期", 1.25, 2, 8}, {"成体", "成体期", 1.45, 5, 14}, {"古王", "古王期", 1.65, 8, 22}};
const uint8_t DF_FOE_FORM_LEVELS[4] = {0, 12, 32, 42};
const uint8_t DF_FOE_EXP[DF_NLINES] = {80, 75, 75, 90, 90, 90, 85, 85};
const uint8_t DF_FOE_CATCH[DF_NLINES] = {150, 160, 150, 110, 110, 100, 120, 120};
const uint8_t DF_PREDATOR_LINES[DF_NLINES] = {0, 0, 0, 0, 1, 0, 1, 0};
const uint8_t DF_FREE_RANGE_TYPES[DF_NTYPES] = {0, 0, 0, 0, 1, 1, 0, 0, 0, 0};
const uint32_t DF_EXP_FOR_LEVEL[DF_MAX_LEVEL + 2] = {0, 0, 9, 57, 96, 135, 179, 236, 314, 419, 560, 742, 973, 1261, 1612, 2035, 2535, 3120, 3798, 4575, 5460, 6458, 7577, 8825, 10208, 11735, 13411, 15244, 17242, 19411, 21760, 24294, 27021, 29949, 33084, 36435, 40007, 43808, 47846, 52127, 56660, 61450, 66505, 71833, 77440, 83335, 89523, 96012, 102810, 109923, 117360, 125126};

const df_item DF_ITEMS[DF_NITEMS] = {
    {"coffee", "热黑咖啡", "铁壶煮出来的热黑咖，喂伙伴喝一口，立刻回复 20 点体力。", DF_USE_HEAL, 20, 1.0, 300},
    {"espresso", "浓煎苦咖", "熬得发黑的一小杯浓汁，苦得直咧嘴，回复 60 点体力。", DF_USE_HEAL, 60, 1.0, 700},
    {"reboot", "苏铁醒神果", "嚼着清凉刺鼻的干果子，惊厥、蛰眠这些迷糊劲当场就好。", DF_USE_CURE, 0, 1.0, 250},
    {"retro", "麻绳套索", "在荒野甩向野生恐龙，套稳了就能结交成伙伴。对手越累越好套。", DF_USE_CATCH, 0, 1.0, 200},
    {"sz_bank", "风干牛肉干", "一大块风干咸牛肉，嚼劲十足，能帮伙伴回满 100 点体力。", DF_USE_HEAL, 100, 1.0, 1800},
    {"sz_ball", "牛皮硬套索", "老牛皮拧成的结实绳索，甩得远、扣得稳，比麻绳套索好套得多。", DF_USE_CATCH, 0, 1.6, 900},
};

const df_trainer DF_TRAINERS[DF_NTRAINERS] = {
    [DF_TR_QA1] = {"qa1", "巡牧人阿木", "ranger_a", "刚领到幼龙伙伴吧？在红砂牧道跑之前先跟我切磋两手！", "身法真利索！往红砂坡里面走可还得防着风沙呢！", {{DF_SP_ANUROGNATHUS, 3}, {DF_SP_TAPEJARA, 4}}, 2, 240, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_PM1] = {"pm1", "牵骡子的老余", "ranger_b", "草料车正歇脚呢，闲着也是闲着，搭个手切磋一场！", "成，我认输。骡子喂完我就让出大路。", {{DF_SP_BARYONYX, 5}}, 1, 300, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_ADMIN1] = {"admin1", "采草药的阿青", "ranger_c", "这片苏铁林草药肥得很，我的小龙可精干了！", "不错不错，下回顺路给你留两把驱蚊干草。", {{DF_SP_EDAPHOSAURUS, 4}, {DF_SP_MAIASAURA, 4}}, 2, 260, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_GYM1A] = {"gym1a", "听雷弟子阿岩", "acolyte_a", "卡尼期雷云一聚起来，普通小龙可站不稳腿脚！", "连雷声都没吓到你？往里面进吧。", {{DF_SP_ANUROGNATHUS, 8}}, 1, 480, DF_FIELD_STORM_MARSH, 0, 0, DF_NONE},
    [DF_TR_GYM1B] = {"gym1b", "守塔弟子阿沉", "acolyte_b", "惊雷谷雨点打石板响成一片，你的伙伴听得清口令吗？", "步点真稳！你有资格去见老灯师父了。", {{DF_SP_EUOPLOCEPHALUS, 8}, {DF_SP_MAIASAURA, 8}}, 2, 520, DF_FIELD_STORM_MARSH, 0, 0, DF_NONE},
    [DF_TR_GYM1BOSS] = {"gym1boss", "擂主老灯", "duck:8", "提着矿灯守了几十年岩层，卡尼期的雷声老夫听惯了。\n你的伙伴，顶得住几声炸雷？", "……半步都没退。\n这枚惊雷星章，老夫心服口服交给你。", {{DF_SP_SPINO, 10}, {DF_SP_MINMI, 10}, {DF_SP_BARYONYX, 11}}, 3, 1200, DF_FIELD_STORM_MARSH, 1, 1, DF_BADGE_NET},
    [DF_TR_PM2] = {"pm2", "修轨工小周", "worker_a", "前头正在钉枕木呢，先过我这一手再进白骨旱溪！", "真有一套！工道让开，你先请过。", {{DF_SP_AMARGASAURUS, 12}, {DF_SP_BRACHIOSAURUS, 13}}, 2, 660, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_QA2] = {"qa2", "采石工阿石", "worker_b", "这块白垩岩壁敲半天不开窍，跟你搭一架换换手气！", "哈，一交手手气顺了，岩缝真裂开一道！", {{DF_SP_MINMI, 13}, {DF_SP_EUOPLOCEPHALUS, 13}}, 2, 660, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_PMC] = {"pmc", "巡道木匠老吴", "worker_c", "过旱溪前套索和干粮都点齐没？可别半路求救！", "准备挺足啊，去红岩套龙坪见见石头那倔小子吧。", {{DF_SP_PARASAUR, 14}}, 1, 720, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_GYM2A] = {"gym2a", "套龙帮工阿壮", "cowboy_a", "莫里森沥青潭脚底黏得紧，看你的伙伴能不能挣得脱！", "好身手，动作滑溜得套索都沾不上去！", {{DF_SP_PARASAUR, 15}}, 1, 780, DF_FIELD_TAR_PIT, 0, 0, DF_NONE},
    [DF_TR_GYM2B] = {"gym2b", "看栏帮工阿林", "cowboy_b", "栏里长绳全让石头拿去练死结了，先过了我这关再说话！", "算我服了！快进去劝劝石头别再钻牛角尖。", {{DF_SP_TAPEJARA, 15}, {DF_SP_MAIASAURA, 15}}, 2, 780, DF_FIELD_TAR_PIT, 0, 0, DF_NONE},
    [DF_TR_GYM2BOSS] = {"gym2boss", "擂主石头", "duck:7", "别拿俺娘棚里那一套软绵绵说辞压我！\n先赢过红岩套龙坪再讲你的共生道理！", "……绳结让你卸力全甩开了。\n套索星章给你，先别跟俺娘说我输惨了。", {{DF_SP_SPINO, 15}, {DF_SP_MAIASAURA, 15}, {DF_SP_PARASAUR, 16}, {DF_SP_PACHYCEPHALOSAURUS, 16}}, 4, 1500, DF_FIELD_TAR_PIT, 1, 1, DF_BADGE_SHORT},
    [DF_TR_HK_B1] = {"hk_b1", "赶海镖客阿浪", "sailor_a", "白盐海风刮得眼皮疼，跟我的涉水龙过两招暖暖身！", "好家伙，这潮水风头里站得比老礁石还稳！", {{DF_SP_PTERODAUSTRO, 15}, {DF_SP_EDAPHOSAURUS, 15}}, 2, 840, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_HK_B2] = {"hk_b2", "盐滩猎手阿沙", "sailor_b", "小心别被我的微肿头龙顺着盐坡撞翻进海洼里！", "真能跟得上厚颅龙跑沙的速度……行家啊！", {{DF_SP_MICROPACHY, 16}, {DF_SP_STEGOCERAS, 16}}, 2, 880, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_HK_B3] = {"hk_b3", "巡崖游侠阿风", "sailor_c", "悬崖风口不是外乡观光客溜达的地界，亮招吧！", "算你过关，前方风洞湾就是白砚先生守着的擂台。", {{DF_SP_BOREALOPELTA, 17}, {DF_SP_PROTOCERATOPS, 17}}, 2, 920, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_HK_DEMO] = {"hk_demo", "失控商队护卫", "worker_a", "铁轨商队惊动了大帐外的野生龙群，拦住它们别冲垮篷布！", "呼……多亏你及时顺毛稳住阵势，没伤着人和龙！", {{DF_SP_VELOCIRAPTOR, 17}, {DF_SP_BARYONYX, 18}}, 2, 1100, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_HKG_A] = {"hkg_a", "观风学徒阿澄", "scholar_a", "风洞湾回音一声叠一声，小心耳膜被震发懵！", "在乱响里头竟还抓得准节奏，佩服。", {{DF_SP_ANUROGNATHUS, 17}, {DF_SP_TAPEJARA, 18}}, 2, 950, DF_FIELD_ECHO_CANYON, 0, 0, DF_NONE},
    [DF_TR_HKG_B] = {"hkg_b", "测潮助手阿汐", "scholar_b", "潮汐涨落都有节律，你的伙伴能合得上拍吗？", "拍子分毫不差！请上风蚀高台见白砚老师吧。", {{DF_SP_PTERODAUSTRO, 18}, {DF_SP_BARYONYX, 18}}, 2, 980, DF_FIELD_ECHO_CANYON, 0, 0, DF_NONE},
    [DF_TR_HKG_C] = {"hkg_c", "岩壁测绘员阿岚", "scholar_c", "离擂主只差这最后一道回音壁，接招吧！", "痛快！白砚老师早就支起画架在台上等着呢。", {{DF_SP_DIMORPHODON, 18}, {DF_SP_STEGOCERAS, 19}}, 2, 1020, DF_FIELD_ECHO_CANYON, 0, 0, DF_NONE},
    [DF_TR_HKGBOSS] = {"hkgboss", "擂主白砚", "duck_ext:2", "风速东南偏四度，白垩潮汐马上扑上礁盘。\n让我看看小满信里吹上天的搭档，有几分实打实的本事！", "……笔下无虚墨，战场上亦无虚招。\n这枚海风星章交给你——回头替我向落日镇问好。", {{DF_SP_TAPEJARA, 19}, {DF_SP_ANUROGNATHUS, 19}, {DF_SP_PTERODAUSTRO, 20}}, 3, 1800, DF_FIELD_ECHO_CANYON, 1, 1, DF_BADGE_SIGNAL},
    [DF_TR_SZ_M1] = {"sz_m1", "琥珀采掘工老齐", "worker_a", "巨蕨迷谷深处暗坑多着呢，先试试你伙伴的爪子硬不硬！", "不错！前头琥珀帐篷买得到顶好的牛皮硬套索。", {{DF_SP_BEIPIAOSAURUS, 20}, {DF_SP_PSITTACOSAURUS, 21}}, 2, 1100, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_SZ_M2] = {"sz_m2", "密林探路客阿野", "ranger_a", "这片高氧巨蕨林里全是穴居和滑翔好手，可别被绕晕了！", "眼光真毒！连掘奔龙缩进土洞都被你抓准了节奏。", {{DF_SP_ORYCTODROMEUS, 21}, {DF_SP_MICRORAPTOR, 22}}, 2, 1160, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_SZ_M3] = {"sz_m3", "峡谷护林人老森", "ranger_c", "没有稳住重装甲龙和巨颈龙的能耐，别轻易去闯三叠熔岩窑！", "稳当！去见铁桂工长和苍苇长老吧，他们都在等一个服众的拍板人。", {{DF_SP_BRACHIOSAURUS, 22}, {DF_SP_EUOPLOCEPHALUS, 22}}, 2, 1220, DF_NONE, 0, 0, DF_NONE},
    [DF_TR_SZM_A] = {"szm_a", "铁轨测绘员阿钢", "worker_b", "在南洋杉胃石滩讲究的是硬度和耐久，急功近利只会自毁胃口！", "好耐性，居然硬扛着胃石慢消化跟我们耗到底。", {{DF_SP_EUOPLOCEPHALUS, 22}}, 1, 1200, DF_FIELD_GASTROLITH_FLAT, 0, 0, DF_NONE},
    [DF_TR_SZM_B] = {"szm_b", "架桥工头老铁", "worker_c", "没有钢筋铁骨一样的抗压底气，哪敢在千层峡修大桥！", "佩服佩服，怪不得铁桂工长愿意听你的话看重图纸。", {{DF_SP_BOREALOPELTA, 22}, {DF_SP_PLATEOSAURUS, 23}}, 2, 1260, DF_FIELD_GASTROLITH_FLAT, 0, 0, DF_NONE},
    [DF_TR_SZM_C] = {"szm_c", "爆破监督阿雷", "worker_a", "接住这波高温胃石反扑，再往前就是总工长！", "成了，工棚里最硬那块骨头归你去啃吧！", {{DF_SP_PACHYCEPHALOSAURUS, 23}, {DF_SP_MINMI, 23}}, 2, 1320, DF_FIELD_GASTROLITH_FLAT, 0, 0, DF_NONE},
    [DF_TR_SZMBOSS] = {"szmboss", "总工长铁桂", "duck_ext:0", "三叠熔岩窑温度高得能化铁！\n想劝工程队改走耗时费钢的高架桥？先让我的重装护甲群服你再说！", "……你的伙伴没套笼头，照样顶住了熔岩窑。\n这枚熔岩星章给你！高架避让桥，老娘改定了！", {{DF_SP_EUOPLOCEPHALUS, 23}, {DF_SP_BOREALOPELTA, 24}, {DF_SP_MINMI, 25}}, 3, 2200, DF_FIELD_GASTROLITH_FLAT, 1, 1, DF_BADGE_MOLD},
    [DF_TR_SZR_A] = {"szr_a", "守山弟子阿竹", "acolyte_a", "暗色岩火山裂谷热浪滚滚，连羽草龙都躲进岩阴喘气！", "你竟没逼急自己伙伴透支体力……请过吧。", {{DF_SP_ORYCTODROMEUS, 23}, {DF_SP_BEIPIAOSAURUS, 23}}, 2, 1300, DF_FIELD_VOLCANIC_RIFT, 0, 0, DF_NONE},
    [DF_TR_SZR_B] = {"szr_b", "吹笛弟子阿松", "acolyte_b", "山谷地火喘息不停，急躁的猎手撑不过五个回合！", "节奏沉稳，有几分老镖客和长老的风度。", {{DF_SP_VELOCIRAPTOR, 24}, {DF_SP_COELOPHYSIS, 24}}, 2, 1360, DF_FIELD_VOLCANIC_RIFT, 0, 0, DF_NONE},
    [DF_TR_SZR_C] = {"szr_c", "护巢守望者阿风", "ranger_b", "跨过最后一道火山岩岗，前面就是长老守着的陨石坑边界！", "愿骨笛与高风护佑你走好终局这一程。", {{DF_SP_BRACHIOSAURUS, 24}, {DF_SP_PSITTACOSAURUS, 25}}, 2, 1420, DF_FIELD_VOLCANIC_RIFT, 0, 0, DF_NONE},
    [DF_TR_SZRBOSS] = {"szrboss", "大长老苍苇", "duck_ext:1", "三十年前外乡人带来的血账还刻在这块白垩陨石壁上。\n亮出你的伙伴吧——让山灵看看你到底值不值得再信一回！", "……你的龙群眼中没有被驯服的惊恐，只有并肩站立的底气。\n这枚陨坑星章交予你，千层古道今夜起重开。", {{DF_SP_BEIPIAOSAURUS, 24}, {DF_SP_BRACHIOSAURUS, 25}, {DF_SP_AMARGASAURUS, 26}}, 3, 2400, DF_FIELD_VOLCANIC_RIFT, 1, 1, DF_BADGE_REL},
    [DF_TR_SZ_L1] = {"sz_l1", "铁轨派终局试炼 · 矿道开拓阵", "duck_ext:0", "铁桂压上全工程队信赖的最后一道试炼——唯有扛住古王威压与热浪，高架桥图才算真正立柱！", "桥墩图纸正式落印！从此钢轨腾空跨过龙巢，不再惊扰半只破壳幼雏！", {{DF_SP_EUOPLOCEPHALUS, 26}, {DF_SP_MINMI, 27}, {DF_SP_YUTYRANNUS, 28}}, 3, 3000, DF_FIELD_VOLCANIC_RIFT, 1, 1, DF_NONE},
    [DF_TR_SZ_L2] = {"sz_l2", "骨笛派终局试炼 · 古荒共鸣阵", "duck_ext:1", "苍苇吹响祖传骨笛唤来共鸣坛古老守护者——若能顺应其心声过招，三十年的封山执念便将彻底散去！", "骨笛与远古巨龙齐鸣三声！高架铁道与三纪元龙群正式签下共存盟约！", {{DF_SP_AMARGASAURUS, 26}, {DF_SP_BRACHIOSAURUS, 27}, {DF_SP_DREADNOUGHTUS, 28}}, 3, 3000, DF_FIELD_ECHO_CANYON, 1, 1, DF_NONE},
};

const df_badge DF_BADGES[DF_NBADGES] = {
    {"net", "惊雷星章", "断塔惊雷谷", "卡尼期雷雨再响也没吓退你，老灯把这枚星章放在你掌心。"},
    {"short", "套索星章", "红岩套龙坪", "石头收起了硬拽的绳结，顺着龙性把整群龙安稳套回了栏。"},
    {"signal", "海风星章", "呼啸风洞湾", "白盐海风卷着湿雾扑面，你和伙伴像礁石一样站住了。"},
    {"mold", "熔岩星章", "三叠熔岩窑", "铁桂收起铜卡尺，第一次认真记下你顺毛解局的路子。"},
    {"rel", "陨坑星章", "白垩陨石坑", "苍苇吹完最后一节骨笛，终于承认你没有惊扰山灵。"},
    {"cert", "琥珀星章", "黄金谷西口", NULL},
    {"ptest", "化石星章", "赤岩矿脉", NULL},
    {"yield", "落日星章", "大荒原尽头", NULL},
};

static const df_enc_row ENC_WILD1[] = {{DF_SP_SPINO, 25, 3, 5}, {DF_SP_PARASAUR, 20, 3, 6}, {DF_SP_TAPEJARA, 20, 3, 5}, {DF_SP_ANUROGNATHUS, 15, 3, 6}, {DF_SP_BARYONYX, 10, 4, 6}, {DF_SP_VELOCIRAPTOR, 10, 3, 6}};
static const df_enc_row ENC_WILD1_SEASON[] = {{DF_SP_EDAPHOSAURUS, 12, 0, 0}, {DF_SP_PROTOCERATOPS, 12, 0, 0}, {DF_SP_MICRORAPTOR, 12, 0, 0}, {DF_SP_COELOPHYSIS, 12, 0, 0}};
static const df_enc_row ENC_ROUTE2[] = {{DF_SP_PLATEOSAURUS, 20, 10, 13}, {DF_SP_AMARGASAURUS, 15, 10, 13}, {DF_SP_MAIASAURA, 15, 10, 12}, {DF_SP_MINMI, 15, 10, 13}, {DF_SP_MICRORAPTOR, 15, 10, 13}, {DF_SP_ORYCTODROMEUS, 10, 11, 13}, {DF_SP_PSITTACOSAURUS, 10, 11, 13}};
static const df_enc_row ENC_HK_BEACH[] = {{DF_SP_MICROPACHY, 20, 14, 17}, {DF_SP_EDAPHOSAURUS, 20, 14, 17}, {DF_SP_PTERODAUSTRO, 15, 15, 18}, {DF_SP_PACHYCEPHALOSAURUS, 15, 14, 17}, {DF_SP_BOREALOPELTA, 10, 15, 18}, {DF_SP_STEGOCERAS, 10, 15, 18}, {DF_SP_PROTOCERATOPS, 10, 16, 18}};
static const df_enc_row ENC_SZ_MARKET[] = {{DF_SP_BRACHIOSAURUS, 20, 20, 23}, {DF_SP_EUOPLOCEPHALUS, 15, 20, 23}, {DF_SP_DIMORPHODON, 15, 21, 24}, {DF_SP_BEIPIAOSAURUS, 15, 21, 24}, {DF_SP_COELOPHYSIS, 15, 20, 23}, {DF_SP_MICRORAPTOR, 10, 22, 24}, {DF_SP_ORYCTODROMEUS, 10, 22, 24}};
const df_enc DF_ENCS[DF_NENC] = {
    {"wild1", 0.1, ENC_WILD1, 6, ENC_WILD1_SEASON, 4, {DF_SP_PTERODAUSTRO, 10, 0, 0}, 1},
    {"route2", 0.1, ENC_ROUTE2, 7, NULL, 0, {0, 0, 0, 0}, 0},
    {"hk_beach", 0.1, ENC_HK_BEACH, 7, NULL, 0, {0, 0, 0, 0}, 0},
    {"sz_market", 0.1, ENC_SZ_MARKET, 7, NULL, 0, {0, 0, 0, 0}, 0},
};

const char *const DF_TXT[DF_NTX] = {
    [DF_TX_NAME_OF] = "{form}{name}",
    [DF_TX_WHO] = "{owner}的{name}",
    [DF_TX_SIDE_PLAYER] = "我方",
    [DF_TX_SIDE_FOE] = "对方",
    [DF_TX_WILD_APPEAR] = "草丛沙沙一响，野生的{name}窜了出来！",
    [DF_TX_TRAINER_SEND] = "{title}挥手唤出了{name}！",
    [DF_TX_TRAINER_CHALLENGE] = "{title}拦住了去路！",
    [DF_TX_PLAYER_SEND] = "上吧，{name}！",
    [DF_TX_FIELD_INTRO] = "生态场地：{name} —— {desc}",
    [DF_TX_CANT_RUN_BOSS] = "擂台主还在对面盯着，可不能临阵抽身！",
    [DF_TX_CANT_RUN_TRAINER] = "比试已经拉开架势，分出高下再说！",
    [DF_TX_RUN_OK] = "吹一声口哨，顺利带着伙伴退开了。",
    [DF_TX_RUN_FAIL] = "脚下砂石打滑，没能立刻脱身！",
    [DF_TX_CMD_PROMPT] = "{name}接下来怎么做？",
    [DF_TX_CMDS_0] = "出招",
    [DF_TX_CMDS_1] = "道具",
    [DF_TX_CMDS_2] = "换龙",
    [DF_TX_CMDS_3] = "逃跑",
    [DF_TX_KINDS_ATK] = "强攻",
    [DF_TX_KINDS_DEF] = "守御",
    [DF_TX_KINDS_STA] = "习性",
    [DF_TX_WHY_EN] = "元气不足",
    [DF_TX_WHY_LOCK] = "被缠住",
    [DF_TX_WHY_COOLDOWN] = "刚防过",
    [DF_TX_WHY_SAY_LOCK] = "这一招刚被绳结和泥浆缠住了，换别招试试！",
    [DF_TX_WHY_SAY_EN] = "元气不够使这一招了，先「喘口气」攒一攒吧。",
    [DF_TX_WHY_SAY_COOLDOWN] = "连续硬防站不住脚，这回合换别招！",
    [DF_TX_EN_LABEL] = "气",
    [DF_TX_MOVE_USE] = "{name}使出了「{move}」！",
    [DF_TX_MOVE_MISS] = "{name}这一扑落了空！",
    [DF_TX_FOE_MISS] = "{name}的动作偏了一寸，没擦着边！",
    [DF_TX_CRIT] = "正好打在要害上！",
    [DF_TX_SUPER_HIT] = "效果拔群！",
    [DF_TX_RESIST_HIT] = "效果不太好……",
    [DF_TX_COUNTER_STA] = "对方正想调息换气，被这一击结结实实抓个正着！",
    [DF_TX_COUNTER_GUARD] = "稳稳架住了这记猛扑，劲道化去大半！",
    [DF_TX_REFUND_STA] = "对面空防扑了个寂寞，{name}顺手省回这股元气！",
    [DF_TX_GUARD_OK] = "{name}架稳重心，挡下了正面冲击！",
    [DF_TX_GUARD_FAIL] = "{name}绷紧架势防了一手，不过对面并没猛扑过来。",
    [DF_TX_GUARD_HURT] = "{name}被反震磕得倒退两步！",
    [DF_TX_GUARD_EN] = "{name}借着卸力稳住呼吸，回了一口元气（+{n}）！",
    [DF_TX_GATHER_OK] = "{name}收步喘息，攒回了 {n} 点元气！",
    [DF_TX_GATHER_FULL] = "{name}气息本就饱满，眼下劲头十足！",
    [DF_TX_FRIGHT_MISS] = "雷声炸响，{name}被惊得动作一歪，没使出来！",
    [DF_TX_FIELD_CLEARED] = "伙伴顺着天性闭眼放电，场地里的乱流平息下来了！",
    [DF_TX_REMOLD_DELAY] = "荒原粗草难化，{name}吞下胃石得过两回合才缓上这口体力！",
    [DF_TX_REMOLD_HEAL] = "砂囊里的胃石慢慢化开，{name}缓回了一截体力！",
    [DF_TX_AGING_TICK] = "火山热浪蒸人，{name}被灼得掉了一点体力！",
    [DF_TX_HEAL_OK] = "{name}舒展筋骨，回复了不少体力！",
    [DF_TX_HEAL_FULL] = "体力已经满满当当了。",
    [DF_TX_RECOIL] = "{name}发力太猛，自己也震得生疼！",
    [DF_TX_STUN_TRY] = "{name}耳石震荡还没缓过神，一时间站不稳！",
    [DF_TX_STUN_END] = "{name}甩甩脑袋，醒过神来了！",
    [DF_TX_DROWSE_TURN] = "{name}犯起蛰眠困意，趴在地上呼呼打盹！",
    [DF_TX_DROWSE_END] = "{name}猛地睁开眼，彻底清醒了！",
    [DF_TX_STUN_INFLICT] = "{name}被震得一阵惊厥发木！",
    [DF_TX_DROWSE_INFLICT] = "{name}眼皮打架，陷入了蛰眠！",
    [DF_TX_ALREADY_STATUS] = "对方已经在状态里了，再叠也没用。",
    [DF_TX_CARD_GUARD_BLOCK] = "「巨岩不动」护住了全队，这阵异常没能沾身！",
    [DF_TX_MARK_PUT] = "{side}全队记上了「{name}」！",
    [DF_TX_MARK_END] = "{side}身上的「{name}」散去了。",
    [DF_TX_MARK_LEAK_TICK] = "骨刺隐隐作痛，{name}掉了一截体力！",
    [DF_TX_MARK_CLEAR] = "{side}身上的「{name}」顺势抖落干净！",
    [DF_TX_STOCK_PROTECT] = "裹着干泥壳一滑，绳索套不上去！",
    [DF_TX_MOVE_LOCKED] = "{why}，{name}的「{move}」被暂时缠住了！",
    [DF_TX_MOVE_UNLOCKED] = "{name}挣开了「{move}」的束缚！",
    [DF_TX_BOOST_UP] = "{name}的{stat}往上涨了！",
    [DF_TX_BOOST_DOWN] = "{name}的{stat}往下降了！",
    [DF_TX_BOOST_CAP] = "{name}的{stat}已经再难变动了。",
    [DF_TX_CLEAR_BOOSTS] = "{name}身上的亢奋劲儿全被拍散了！",
    [DF_TX_DRAIN_EN] = "{name}被磨掉了 {n} 点元气！",
    [DF_TX_DRAIN_ZERO] = "对方元气本就见底，再磨不出多少了。",
    [DF_TX_STAT_NAMES_ATK] = "扑击力",
    [DF_TX_STAT_NAMES_DEF] = "护甲",
    [DF_TX_STAT_NAMES_SPD] = "脚程",
    [DF_TX_STAT_NAMES_ACC] = "准头",
    [DF_TX_STAT_NAMES_EVA] = "身法",
    [DF_TX_FAINT_FOE] = "野外的{name}累趴下了！",
    [DF_TX_FAINT_PLAYER] = "{name}撑不住喘着粗气退下了！",
    [DF_TX_ALL_FAINT] = "身边的伙伴全累趴下了，赶紧退回牧场歇脚……",
    [DF_TX_TRAINER_WIN] = "赢下了{title}的试炼！",
    [DF_TX_TRAINER_MONEY] = "收下了切磋彩头 {money} 银元！",
    [DF_TX_TRAINER_SEND_NEXT] = "{title}接着唤出了{name}！",
    [DF_TX_SWITCH_OUT] = "回来歇会儿，{name}！",
    [DF_TX_SWITCH_IN] = "轮到你顶上，{name}！",
    [DF_TX_SWITCH_TEAM_HEAL] = "{name}临退前蹭了蹭{next}，帮它缓回了一口气！",
    [DF_TX_EXP_GAIN] = "{name}历练长进，获得了 {n} 点经验！",
    [DF_TX_LEGEND_CAPPED] = "{name}还认生着呢，攒够更多星章才会继续长个子！",
    [DF_TX_LEVEL_UP] = "{name}升到了 {level} 级！",
    [DF_TX_LEARN_ALREADY] = "{name}早就熟记「{move}」了。",
    [DF_TX_LEARN_NEW] = "{name}领悟了新招式「{move}」！",
    [DF_TX_LEARN_ASK] = "{name}想学「{move}」，要替掉哪一招？",
    [DF_TX_LEARN_GIVE_UP] = "{name}记在心里先留着，没换掉旧招。",
    [DF_TX_LEARN_SWAP] = "{name}收起「{old}」，换上了「{move}」！",
    [DF_TX_FORGET_OPT] = "先不换了",
    [DF_TX_CATCH_NO_TRAINER] = "这是别人悉心照料的伙伴，可不能乱抛套索！",
    [DF_TX_CATCH_NO_LEGEND] = "这头远古巨兽性子太烈，得先凭本事让它彻底服气！",
    [DF_TX_CATCH_THROW] = "甩出了套索！",
    [DF_TX_CATCH_SUCCESS] = "套稳了！{name}抖抖脖子，认下了你这位搭档！",
    [DF_TX_CATCH_FAIL_0] = "刚绕上脖子就让它甩开了！",
    [DF_TX_CATCH_FAIL_1] = "晃了两圈又给挣脱了！",
    [DF_TX_CATCH_FAIL_2] = "就差半扣绳结，真险！",
    [DF_TX_HEAL_ITEM_OK] = "给{name}喂了{item}，精神一下子提起来！",
    [DF_TX_HEAL_ITEM_AMT] = "{name}回复了 {n} 点体力。",
    [DF_TX_CURE_OK] = "{name}嚼完清醒过来，一点也不发懵了！",
    [DF_TX_NO_ITEM] = "这会儿派不上用场。",
    [DF_TX_BAG_EMPTY] = "没有对战用得上的道具。",
    [DF_TX_CARDS_ENTRY] = "战术口诀卡（剩 {n} 张）",
    [DF_TX_CARD_USED] = "亮出「{name}」！全队士气大振！",
    [DF_TX_CARD_BOOST] = "全队{stat}提了一截！",
    [DF_TX_CARD_GUARD] = "{n} 回合内不受惊厥和蛰眠影响！",
    [DF_TX_CARD_ALREADY] = "这一张本场已经亮过啦。",
    [DF_TX_CARD_CONFIRM] = "亮出「{name}」？（{desc}）",
    [DF_TX_CARD_PICK_PROMPT] = "要亮出哪张口诀卡？",
    [DF_TX_SWITCH_PROMPT] = "派哪只伙伴上场？",
    [DF_TX_SWITCH_FAINT_PROMPT] = "选一只还能战的伙伴顶上！",
    [DF_TX_SWITCH_ONLY_ONE] = "身边就这一只伙伴能上场了！",
    [DF_TX_SWITCH_SAME] = "它已经在场上了！",
    [DF_TX_SWITCH_DOWN] = "它已经累趴下了，没法再上！",
    [DF_TX_VALUE_PREDATOR] = "骨子里的猎性上来了，扑向这只格外凶！",
    [DF_TX_VALUE_ENDOTHERM] = "体温稳稳当当，这点风沙和困意影响不到它！",
    [DF_TX_VALUE_CORNERED] = "退无可退，眼珠死死锁住对面，这一招绝不落空！",
    [DF_TX_VALUE_AMBUSH] = "神经敏锐，一照面就抢先扑了出去！",
    [DF_TX_VALUE_GLUTTON] = "胃口好长个快，多吃下一份历练！",
    [DF_TX_X_VALUE_SAY] = "「{value}」{text}",
    [DF_TX_X_SPIRIT_SAY] = "「{spirit}」{text}",
    [DF_TX_X_INNOV] = "头一回以「{type}」打中「{line}」，伤害提升两成！",
    [DF_TX_X_HERD] = "{name}蹭了蹭{next}，帮它缓回一口体力！",
    [DF_TX_X_GUARD_GONE] = "「巨岩不动」的护佑散去了。",
    [DF_TX_X_LOCK_DEFAULT] = "被缠住了",
    [DF_TX_X_LOCK_TAR] = "沥青泥潭缠爪",
    [DF_TX_X_FOE_SIDE] = "对方",
    [DF_TX_X_RIVAL] = "对手",
};
