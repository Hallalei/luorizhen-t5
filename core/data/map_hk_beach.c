/* 地图 hk_beach「白垩浅海滩 · 翼龙风崖」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][33] = {
    ";;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;",
    ";aaaaaaauuuuuuaaaaaaaaauuuuuuaa;",
    ";aaaaaaauuuuuuaaaa;aaaauuuuuuaa;",
    ";aaa;aaauuuuuuaaaaaaaaauuuuuuaa;",
    ";aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa;",
    "aaaaaaaaaaaaaaaauuuuuuaaaaaaaaa;",
    "aaaaaaaaaaaaaaaauuuuuuaaaa;aaaa;",
    "aaaaaaaaaaaaaaaauuuuuuaaaaaaaaa;",
    ";aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa;",
    ";aaaaaaaaaaaaaaaaaaaaaaaaaa~~aa;",
    ";~aaaaaaaaaaaaaaaaaaaaaaa~~~~~~;",
    "~~~~aaaaaaaaaa==aaaaaaaaa~~~~~~~",
    "~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~==~~~~~~~~~~~~~~~~",
};

static const uint8_t SOLID[14][32] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1},
    {1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

static const df_tree TREES[] = {
    {4, 4, 2},
    {28, 4, 2},
};

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"hk_b1", 2, 0, {
        {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}, {9, 6, 1, NULL}},
        NULL, NULL, "hk_b1", 3, NULL},
    {"hk_b2", 3, 0, {
        {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}, {19, 8, 0, NULL}},
        NULL, NULL, "hk_b2", 3, NULL},
    {"hk_b3", 4, 0, {
        {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}, {26, 5, 1, NULL}},
        NULL, NULL, "hk_b3", 3, NULL},
    {"hk_spino_watch", 2, 0, {
        {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}, {14, 10, 0, NULL}},
        "惊涛渔人", "hk.spino_sight", NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {0, 6, "hk_street", 28, 5, 1},
};

#define ZONES NULL

#define FURN NULL

static const df_light LIGHTS[] = {
    {13, 10, 0, 38},
    {16, 10, 0, 38},
};

#define CLIFFS NULL

static const df_bridge BRIDGES[] = {
    {14, 11, 2, 3, 1},
};

#define SPOTS NULL

const df_map MAP_HK_BEACH = {
    "hk_beach", "白垩浅海滩 · 翼龙风崖", 32, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 2, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 1, ZONES, 0,
    0, 0, 0, FURN, 0, LIGHTS, 2,
    DF_BIO_BEACH, DF_BORDER_OCEAN, DF_PAL_BEACH, 0, DF_RGB(0x2a, 0x6a, 0x98), 1,
    CLIFFS, 0, BRIDGES, 1, SPOTS, 0, {255, 255},
};
