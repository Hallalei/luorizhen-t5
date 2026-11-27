/* 地图 hk_street「白盐湾 · 断轨老街」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[10][31] = {
    "CCCCCCCC####CCCCCCCCCCCCCCCCCC",
    "IIIIIIII####IIIIIIIIIIIIEIIIII",
    "OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO",
    "OlOOOOOOOOOOOOOlOOOOOOOOOOOlOO",
    "OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO",
    "OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO",
    "OOOOOOOOOOOOOOOOOOOOOOOOOOOOOO",
    "OlOOOOOOOOOOOOOlOOOOOOOOOOOlOO",
    "IIIIIIIIIIIIIIIIIIIIIIIIIIIIII",
    "CCCCCCCCCCCCCCCCCCCCCCCCCCCCCC",
};

static const uint8_t SOLID[10][30] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

static const df_tree TREES[] = {
    {2, 4, 2},
    {26, 4, 2},
};

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"hk_shopkeep", 2, 0, {
        {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}, {9, 2, 0, NULL}},
        "熬汤老伯", NULL, NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {24, 1, "hk_hall", 10, 11, 3},
    {29, 5, "hk_beach", 1, 6, 2},
    {29, 6, "hk_beach", 1, 6, 2},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {14, 2, 0, 32, 136, 24, 24},
};

static const df_light LIGHTS[] = {
    {9, 2, 0, 42},
    {24, 2, 0, 42},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_HK_STREET = {
    "hk_street", "白盐湾 · 断轨老街", 30, 10,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 2, PROP_TREES, 0,
    LAMPS, 0, NPCS, 1, PORTALS, 3, ZONES, 0,
    0, 0, 0, FURN, 1, LIGHTS, 2,
    DF_BIO_HARBOR, DF_BORDER_OCEAN, DF_PAL_BEACH, 0, DF_RGB(0x3a, 0x2e, 0x24), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
