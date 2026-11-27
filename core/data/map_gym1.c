/* 地图 gym1「断塔惊雷谷 · 第 1 擂台」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][13] = {
    "ZZZZZZZZZZZZ",
    "ZggggggggggZ",
    "ZggggggggggZ",
    "ZZZZZgggZZZZ",
    "ZggggggggggZ",
    "ZggggggggggZ",
    "ZZZZZZZZgggZ",
    "ZggggggggggZ",
    "ZggggggggggZ",
    "ZgggZZZZZZZZ",
    "ZggggggggggZ",
    "ZggggggggggZ",
    "ZggggggggggZ",
    "ZZZZZ==ZZZZZ",
};

static const uint8_t SOLID[14][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,0,1,1,1,1,1},
};

#define HOUSES NULL

#define TREES NULL

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    /* gym1a 原版站在 (8,9) 的墙里、朝左看全是墙；挪到下面一排的过道 (9,10)，看 6 格 */
    {"laodeng", 8, 2, {
        {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}},
        NULL, "gym1.boss", NULL, 0, NULL},
    {"gym1a", 8, 0, {
        {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}, {9, 10, 1, NULL}},
        NULL, NULL, "gym1a", 6, NULL},
    {"gym1b", 3, 0, {
        {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}},
        NULL, NULL, "gym1b", 3, NULL},
    {"gym1_guide", 8, 0, {
        {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}},
        "听风弟子", "gym1.guide", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {5, 13, "wild1", 16, 4, 0},
    {6, 13, "wild1", 16, 4, 0},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {4, 0, 1, 160, 16, 32, 16},
    {8, 1, 0, 64, 96, 32, 32},
};

static const df_light LIGHTS[] = {
    {2, 2, 1, 42},
    {9, 2, 1, 42},
    {2, 11, 1, 40},
    {9, 11, 1, 40},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_GYM1 = {
    "gym1", "断塔惊雷谷 · 第 1 擂台", 12, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 2, ZONES, 0,
    1, 32, 64, FURN, 2, LIGHTS, 4,
    DF_BIO_GYM_THUNDER, DF_BORDER_INTERIOR, DF_PAL_GYM1, 0, DF_RGB(0x16, 0x1c, 0x2c), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
