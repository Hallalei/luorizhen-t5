/* 地图 b1「老银矿酒窖 · 地下热汤夜市街」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[14][25] = {
    "XWWWWWWWWWWWWWWWWWWXXXXX",
    "XwwEwwwwwwwwwwwwwwEXXXXX", /* (18,1) 上酒馆的楼梯：从车站前街酒馆下来的，原路回去 */
    "XooooooooooooooooooXXXXX",
    "XooottttooytoootvtoXXXXX",
    "XooooooooooooooooooooWXX",
    "XooJooo======ooooooooWXX",
    "Xootoot======tootootoWXX",
    "Xoooooo======ooooooooWXX",
    "Xootoot======tootootoWXX",
    "XooooooooooooooooooooWXX",
    "XXooooooooooooooWWWWWWXX",
    "XXoo===oooo===ooXXXXXXXX",
    "XXWWWWWWWWWWWWWWXXXXXXXX",
    "XXXXXXXXXXXXXXXXXXXXXXXX",
};

/* 挡路：原版只挡墙；这里吧台柜台（t v y J）、牌桌右半、木桶、盆栽、壁炉也挡 */
static const uint8_t SOLID[14][24] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
    {1,0,0,0,1,1,1,1,0,0,1,1,0,0,0,1,1,1,0,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1,1,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,0,0,1,0,0,1,1,0,0,0,0,0,1,1,0,1,0,0,1,0,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,0,0,1,0,0,1,0,0,0,0,0,0,1,0,0,1,0,1,1,0,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,1,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

#define TREES NULL

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
static const df_npc NPCS[] = {
    {"maisui", 1, 0, {
        {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}, {4, 2, 0, NULL}},
        NULL, NULL, NULL, 0, NULL},
    {"xiaoman", 5, 0, {
        {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {10, 2, 0, NULL}, {10, 2, 0, NULL}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}},
        NULL, NULL, NULL, 0, NULL},
    {"jiutong", 2, 0, {
        {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {15, 2, 0, NULL}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}},
        NULL, NULL, NULL, 0, NULL},
    {"atuo", 4, 3, {
        {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {0, 0, 0, "tower"}, {8, 6, 1, NULL}, {8, 6, 1, NULL}, {8, 6, 1, NULL}, {8, 6, 1, NULL}, {8, 6, 1, NULL}, {8, 6, 1, NULL}},
        NULL, NULL, NULL, 0, NULL},
};

static const df_portal PORTALS[] = {
    {3, 1, "tower", 16, 15, 0},
    {18, 1, "route1", 27, 8, 0}, /* 原版只有去合院的梯子，从酒馆门下来的人回不到车站前街 */
};

#define ZONES NULL

static const df_furn FURN[] = {
    {6, 0, 1, 96, 0, 32, 32},
    {6, 2, 2, 128, 0, 32, 48},
    {13, 0, 1, 96, 0, 32, 32},
    {13, 2, 2, 128, 0, 32, 48},
    {8, 1, 1, 160, 0, 16, 16},
    {4, 3, 0, 96, 48, 48, 32}, /* 吧台：原版画在 x=3，跟柜台格（4..7）对不上、还挡着进门的路，挪一格 */
    {4, 1, 0, 144, 48, 48, 32},
    {15, 1, 0, 128, 96, 32, 32},
    {6, 6, 0, 0, 96, 32, 32},
    {13, 6, 0, 0, 96, 32, 32},
    {7, 10, 0, 32, 96, 32, 40},
    {18, 4, 0, 32, 136, 24, 24},
    {18, 8, 0, 0, 136, 16, 24},
    {5, 4, 0, 16, 136, 16, 24},
    {11, 4, 0, 16, 136, 16, 24},
};

static const df_light LIGHTS[] = {
    {2, 1, 1, 46}, /* 火把：原版在 (4,2)，正好烧在麦穗身上，挪到梯子旁的墙上 */
    {10, 2, 0, 40},
    {16, 2, 0, 40},
    {8, 10, 2, 58},
};

const df_map MAP_B1 = {
    "b1", "老银矿酒窖 · 地下热汤夜市街", 24, 14,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 4, PORTALS, 2, ZONES, 0,
    1, 0, 32, FURN, 15, LIGHTS, 4,
    DF_BIO_CELLAR, DF_BORDER_INTERIOR, DF_PAL_OFFICE, 0, DF_RGB(0x12, 0x0d, 0x0a), 0,
    NULL, 0, NULL, 0, NULL, 0, {255, 255},
};
