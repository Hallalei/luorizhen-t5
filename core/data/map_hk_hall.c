/* 地图 hk_hall「巨骨帆布大帐 · 白盐边疆会场」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[13][23] = {
    "WWWWWWWWWWWWWWWWWWWWWW",
    "wwwwiiiiwwEwwiiiiwwwww",
    "P....................P",
    "......................",
    ".....Dd........Dd.....",
    ".....h..........h.....",
    "......................",
    "......................",
    "......................",
    ".....Dd........Dd.....",
    ".....h..........h.....",
    "P....................P",
    "WWWWWWWWWW==WWWWWWWWWW",
};

static const uint8_t SOLID[13][22] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

#define TREES NULL

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"hk_host", 5, 0, {
        {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}, {8, 10, 0, NULL}},
        "集会司仪", "hk.host", NULL, 0, NULL},
    {"hk_demo", 1, 0, {
        {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}, {4, 6, 2, NULL}},
        "商队护卫", "hk.demo", NULL, 0, NULL},
    {"hk_door", 6, 0, {
        {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {10, 2, 0, NULL}},
        "风洞守卫", "hk.door", NULL, 0, "hk_full"},
    {"hk_mc", 7, 0, {
        {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}, {16, 5, 1, NULL}},
        "风筝老匠", "hk.mc", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {10, 12, "hk_street", 24, 2, 0},
    {11, 12, "hk_street", 24, 2, 0},
    {10, 1, "hk_gym", 5, 12, 3},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {4, 0, 1, 96, 0, 32, 32},
    {4, 2, 2, 128, 0, 32, 48},
    {16, 0, 1, 96, 0, 32, 32},
    {16, 2, 2, 128, 0, 32, 48},
    {1, 3, 0, 64, 96, 32, 32},
    {19, 3, 0, 96, 96, 32, 32},
    {2, 10, 0, 0, 136, 16, 24},
    {19, 10, 0, 0, 136, 16, 24},
};

static const df_light LIGHTS[] = {
    {4, 2, 0, 44},
    {17, 2, 0, 44},
    {11, 7, 1, 46},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_HK_HALL = {
    "hk_hall", "巨骨帆布大帐 · 白盐边疆会场", 22, 13,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 3, ZONES, 0,
    1, 32, 64, FURN, 8, LIGHTS, 3,
    DF_BIO_HALL, DF_BORDER_INTERIOR, DF_PAL_STAGE, 0, DF_RGB(0x1c, 0x18, 0x24), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
