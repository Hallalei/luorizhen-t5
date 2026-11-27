/* 地图 route2「白骨旱溪 · 风化石林」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[11][27] = {
    "YYYYYYYYYYYYYYYYYYYYYYYYYY",
    "YYY,YYYYYYY,YYYYYYYY,YYYYY",
    "mmmmmmmZoooooommmmmmmZoooo",
    "mmmmmmmZoooooommmmmmmZoooo",
    "mmmmmmmooooooommmmmmmooooo",
    "=oooooooooooooooooooooooo=",
    "=oooooooooooooooooooooooo=",
    "ZZZZoZZZZZZZZZZoZZZZZZZZZZ",
    "mmmmmmmmoooooommmmmmmmoooo",
    "mmmmmmmmoooooommmmmmmmoooo",
    "YYYYYYYYYYYYYYYYYYYYYYYYYY",
};

static const uint8_t SOLID[11][26] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,0,1,1,1,1,1},
    {0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0},
    {0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

static const df_tree TREES[] = {
    {3, 4, 2},
    {13, 4, 2},
    {19, 9, 2},
};

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"pm2", 1, 0, {
        {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}, {8, 5, 1, NULL}},
        NULL, NULL, "pm2", 2, NULL},
    {"qa2", 2, 0, {
        {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}, {15, 6, 3, NULL}},
        NULL, NULL, "qa2", 3, NULL},
    {"pmc", 3, 0, {
        {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}, {21, 5, 1, NULL}},
        NULL, NULL, "pmc", 2, NULL},
    {"route2_trainer", 4, 0, {
        {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}, {11, 8, 0, NULL}},
        "游方驯手", "route2.arch_helper", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {0, 5, "wild1", 27, 18, 0},
    {0, 6, "wild1", 27, 18, 0},
    {25, 5, "gym2", 5, 12, 3},
    {25, 6, "gym2", 5, 12, 3},
};

#define ZONES NULL

#define FURN NULL

static const df_light LIGHTS[] = {
    {2, 5, 1, 36},
    {23, 5, 1, 36},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_ROUTE2 = {
    "route2", "白骨旱溪 · 风化石林", 26, 11,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 3, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 4, ZONES, 0,
    0, 0, 0, FURN, 0, LIGHTS, 2,
    DF_BIO_CANYON, DF_BORDER_CANYON, DF_PAL_LAWN, 0, DF_RGB(0x48, 0x34, 0x24), 1,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
