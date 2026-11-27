/* 地图 gym2「红岩套龙坪 · 第 2 擂台」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][13] = {
    "QQQQQQQQQQQQ",
    "QooooooooooQ",
    "QooooooooooQ",
    "QrrrrooorrrQ",
    "QooooooooooQ",
    "QooooooooooQ",
    "QooorrrrrrrQ",
    "QooooooooooQ",
    "QooooooxxooQ",
    "QrrrrrrroooQ",
    "QooooooooooQ",
    "QooooooooooQ",
    "QooooooooooQ",
    "QQQQQ==QQQQQ",
};

static const uint8_t SOLID[14][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,0,0,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,0,0,1},
    {1,1,1,1,1,1,1,1,0,0,0,1},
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
    {"shitou", 7, 2, {
        {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}},
        NULL, "gym2.boss", NULL, 0, NULL},
    {"gym2a", 6, 0, {
        {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}},
        NULL, NULL, "gym2a", 4, NULL},
    {"gym2b", 5, 0, {
        {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}},
        NULL, NULL, "gym2b", 4, NULL},
    {"gym2_guide", 6, 0, {
        {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}},
        "套索老汉", "gym2.guide", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {5, 13, "route2", 24, 5, 1},
    {6, 13, "route2", 24, 5, 1},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {4, 0, 1, 160, 16, 32, 16},
    {8, 1, 0, 32, 136, 24, 24},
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

const df_map MAP_GYM2 = {
    "gym2", "红岩套龙坪 · 第 2 擂台", 12, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 2, ZONES, 0,
    0, 0, 0, FURN, 2, LIGHTS, 4,
    DF_BIO_GYM_REDROCK, DF_BORDER_CANYON, DF_PAL_GYM2, 0, DF_RGB(0x3c, 0x26, 0x18), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
