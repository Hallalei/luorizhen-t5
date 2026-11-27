/* 地图 sz_lab「白垩陨石坑 · 第 5 擂台」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][13] = {
    "[[[[[[[[[[[[",
    "[7777777777[",
    "[7777777777[",
    "[8888778888[",
    "[7777777777[",
    "[7777777777[",
    "[7779988888[",
    "[7777777777[",
    "[7777777777[",
    "[8888888777[",
    "[7777777777[",
    "[7777777777[",
    "[7777777777[",
    "[[[[[==[[[[[",
};

static const uint8_t SOLID[14][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,0,0,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1},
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
    {"cangwei", 11, 2, {
        {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}, {5, 2, 0, NULL}},
        NULL, "szr.boss", NULL, 0, NULL},
    {"szr_a", 8, 0, {
        {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}, {8, 9, 1, NULL}},
        NULL, NULL, "szr_a", 4, NULL},
    {"szr_b", 3, 0, {
        {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}, {3, 5, 2, NULL}},
        NULL, NULL, "szr_b", 4, NULL},
    {"szr_c", 9, 0, {
        {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}, {8, 4, 1, NULL}},
        NULL, NULL, "szr_c", 4, NULL},
    {"sz_rtutor", 8, 0, {
        {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}, {3, 11, 2, NULL}},
        "守山弟子", "szr.tutor", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {5, 13, "sz_street", 29, 2, 0},
    {6, 13, "sz_street", 29, 2, 0},
};

#define ZONES NULL

/* 离线版：照亚利桑那陨石坑画成露天的坑（terrain.c 的地图风格），不摆屋里的窗户、鱼缸、书架 */
#define FURN NULL

#define LIGHTS NULL

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_SZ_LAB = {
    "sz_lab", "白垩陨石坑 · 第 5 擂台", 12, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 5, PORTALS, 2, ZONES, 0,
    1, 64, 64, FURN, 0, LIGHTS, 0,
    DF_BIO_CRATER, DF_BORDER_INTERIOR, DF_PAL_LAB, 0, DF_RGB(0x1a, 0x1c, 0x24), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
