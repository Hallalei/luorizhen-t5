/* 地图 sz_mold「三叠熔岩窑 · 第 4 擂台」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][13] = {
    "X>>>>>>>>>>X",
    ">4444444444>",
    ">4444444444>",
    ">uuuu44uuuu>",
    ">4444444444>",
    ">4444444444>",
    ">444uuuuuuu>",
    ">4444444444>",
    ">4444444444>",
    ">uuuuuuu444>",
    ">4444444444>",
    ">4444444444>",
    ">4444444444>",
    "X>>>>==>>>>X",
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
    {"tiegui", 10, 2, {
        {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}},
        NULL, "szm.boss", NULL, 0, NULL},
    {"szm_a", 2, 0, {
        {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}},
        NULL, NULL, "szm_a", 4, NULL},
    {"szm_b", 3, 0, {
        {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}},
        NULL, NULL, "szm_b", 4, NULL},
    {"szm_c", 1, 0, {
        {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}},
        NULL, NULL, "szm_c", 4, NULL},
    {"sz_mtutor", 2, 0, {
        {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}},
        "熔岩工匠", "szm.tutor", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {5, 13, "sz_street", 23, 2, 0},
    {6, 13, "sz_street", 23, 2, 0},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {4, 0, 1, 160, 16, 32, 16},
    {8, 1, 0, 32, 136, 24, 24},
};

static const df_light LIGHTS[] = {
    {2, 2, 1, 44},
    {9, 2, 1, 44},
    {5, 7, 3, 46},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_SZ_MOLD = {
    "sz_mold", "三叠熔岩窑 · 第 4 擂台", 12, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 5, PORTALS, 2, ZONES, 0,
    0, 0, 0, FURN, 2, LIGHTS, 3,
    DF_BIO_LAVA, DF_BORDER_RIFT, DF_PAL_FACTORY, 1, DF_RGB(0x24, 0x14, 0x10), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
