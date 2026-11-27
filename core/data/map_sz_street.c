/* 地图 sz_street「千层峡口 · 断层前哨站」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[11][33] = {
    "WWWWWWWW####WWWWWWWWWWWWWWWWWWWW",
    "GGGGGGGw####ww<<E<<<w>>E>>w[[E[[",
    "00000000000000000000000000000000",
    "00000000000000000000000000000000",
    "________________________________",
    "________________________________",
    "00000000000000000000000000000000",
    "00000000000000000000000000000000",
    "000$00000$00000000000000$0000$00",
    "wwwwwwwwww]]]]]]E]]]]]]wwwwwwwww",
    "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
};

static const uint8_t SOLID[11][32] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,0,1,1,1,1,1,0,1,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

static const df_tree TREES[] = {
    {3, 7, 0},
    {27, 7, 2},
};

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"sz_greet", 1, 0, {
        {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}, {4, 3, 0, NULL}},
        "前哨巡山员", NULL, NULL, 0, NULL},
    {"sz_labdoor", 8, 0, {
        {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}, {29, 2, 0, NULL}},
        "护山守卫", "sz.labdoor", NULL, 0, "badge_mold"},
    {"sz_halldoor", 3, 0, {
        {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}, {16, 8, 3, NULL}},
        "回音坛司祭", "sz.halldoor", NULL, 0, "badge_rel"},
};

static const df_portal PORTALS[] = {
    {16, 1, "sz_market", 11, 12, 3},
    {23, 1, "sz_mold", 5, 12, 3},
    {29, 1, "sz_lab", 5, 12, 3},
    {16, 9, "sz_hall", 10, 11, 3},
};

#define ZONES NULL

static const df_furn FURN[] = {
    {20, 6, 3, 144, 96, 48, 36},
    {12, 6, 0, 32, 136, 24, 24},
};

static const df_light LIGHTS[] = {
    {10, 2, 1, 42},
    {16, 2, 0, 40},
    {23, 2, 1, 40},
};

#define CLIFFS NULL

#define BRIDGES NULL

#define SPOTS NULL

const df_map MAP_SZ_STREET = {
    "sz_street", "千层峡口 · 断层前哨站", 32, 11,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 2, PROP_TREES, 0,
    LAMPS, 0, NPCS, 3, PORTALS, 4, ZONES, 0,
    0, 0, 0, FURN, 2, LIGHTS, 3,
    DF_BIO_RIFT, DF_BORDER_RIFT, DF_PAL_LAWN, 0, DF_RGB(0x2a, 0x24, 0x20), 0,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 0, {255, 255},
};
