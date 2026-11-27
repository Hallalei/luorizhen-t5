/* 地图 hk_gym「呼啸风洞湾 · 第 3 擂台」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][13] = {
    "ppppiiiipppp",
    "peeeeeeeeeep",
    "peeeeeeeeeep",
    "pzzzzeezzzzp",
    "peeeeeeeeeep",
    "peeeeeeeeeep",
    "peeezzzzzzzp",
    "peeeeeeeeeep",
    "peeeeeeeeeep",
    "pzzzzzzzeeep",
    "peeeeeeeeeep",
    "peeeeeeeeeep",
    "peeeeeeeeeep",
    "ppppp==ppppp",
};

static const uint8_t SOLID[14][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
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
    {"baiyan", 12, 2, {
        {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}},
        NULL, "hkg.boss", NULL, 0, NULL},
    {"hkg_a", 5, 0, {
        {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}},
        NULL, NULL, "hkg_a", 4, NULL},
    {"hkg_b", 6, 0, {
        {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}},
        NULL, NULL, "hkg_b", 4, NULL},
    {"hkg_c", 7, 0, {
        {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}},
        NULL, NULL, "hkg_c", 4, NULL},
    {"hk_tutor", 5, 0, {
        {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}},
        "观风向导", "hkg.tutor", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {5, 13, "hk_hall", 10, 2, 0},
    {6, 13, "hk_hall", 10, 2, 0},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {4, 0, 1, 160, 16, 32, 16},
    {8, 1, 0, 64, 96, 32, 32},
};

static const df_light LIGHTS[] = {
    {2, 2, 0, 42},
    {9, 2, 0, 42},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_HK_GYM = {
    "hk_gym", "呼啸风洞湾 · 第 3 擂台", 12, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 5, PORTALS, 2, ZONES, 0,
    0, 32, 64, FURN, 2, LIGHTS, 2,
    DF_BIO_GYM_WIND, DF_BORDER_OCEAN, DF_PAL_STAGE, 0, DF_RGB(0x14, 0x1c, 0x24), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
