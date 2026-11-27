/* 地图 mine1「叠层古矿坑 · 琥珀层」：由 tools/export-maps.mjs 从 duck-frontier 8d91b70 导出，之后直接改这里。 */
#include "df_map.h"
#include "assets.h"

static const char ROWS[26][31] = {
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
    "XXXXXXXXXXWWWWWWWWWWXXXXXXXXXX",
    "XXXXXXXXXXooooooooooXXXXXXXXXX",
    "XXXXXXXooooooo..oooooooXXXXXXX",
    "XXXXXXooooo..uuuu..oooooXXXXXX",
    "XXXXXoooo..________..ooooXXXXX",
    "XXXXooo...oooXXXXooo...oooXXXX",
    "XXXooo..uuuooXXXXoouuu..oooXXX",
    "XXXoo..uuuu.oXXXXo.uuuu..ooXXX",
    "XXXooo..ooooXXXXXXoooo..oooXXX",
    "XXXXooo..ooooXXXXoooo..oooXXXX",
    "XXXXXoooo..oooooooo..ooooXXXXX",
    "XXXXXXoooo...____...ooooXXXXXX",
    "XXXXXoooo..oooooooo..ooooXXXXX",
    "XXXXoooo..uuuoXXouuu..ooooXXXX",
    "XXXXooo..uuuuoXXouuuu..oooXXXX",
    "XXXXooo...oooXXXXooo...oooXXXX",
    "XXXXXoooo..ooXXXXoo..ooooXXXXX",
    "XXXXXXoooo..oooooo..ooooXXXXXX",
    "XXXXXXXXooo..oooo..oooXXXXXXXX",
    "XXXXXXXXXXooooooooooXXXXXXXXXX",
    "XXXXXXXXXXXXWWEEWWXXXXXXXXXXXX",
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
};

static const uint8_t SOLID[26][30] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
    {1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,1,1,1,1,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,1,1,1,1,1},
    {1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
};

#define HOUSES NULL

#define TREES NULL

#define PROP_TREES NULL

#define LAMPS NULL

/* 镇民一天的去处：6 点起每个整点一格；away 不是 NULL 就是出门了，值是从这张图出去先到的地图 */
#define NPCS NULL

static const df_portal PORTALS[] = {
    {14, 22, "backhill", 17, 3, 0},
    {15, 22, "backhill", 17, 3, 0},
};

static const df_zone ZONES[] = {
    {4, 3, 25, 11, "北深琥珀圣殿与百年石碑"},
    {4, 12, 25, 22, "叠层晶簇矿道"},
};

static const df_furn FURN[] = {
    {13, 2, 1, 160, 16, 32, 16},
    {9, 13, 0, 32, 136, 24, 24},
    {20, 13, 0, 32, 136, 24, 24},
};

static const df_light LIGHTS[] = {
    {11, 3, 1, 44},
    {18, 3, 1, 44},
    {5, 9, 3, 38},
    {24, 9, 3, 38},
    {14, 13, 1, 48},
    {6, 16, 3, 38},
    {23, 16, 3, 38},
    {14, 21, 1, 42},
};

#define CLIFFS NULL

#define BRIDGES NULL

static const df_spot SPOTS[] = {
    {6, 7, 0},
    {23, 7, 1},
    {14, 4, 2},
};

const df_map MAP_MINE1 = {
    "mine1", "叠层古矿坑 · 琥珀层", 30, 26,
    &ROWS[0][0], &SOLID[0][0], NULL,
    HOUSES, 0, TREES, 0, PROP_TREES, 0,
    LAMPS, 0, NPCS, 0, PORTALS, 2, ZONES, 2,
    0, 0, 0, FURN, 3, LIGHTS, 8,
    DF_BIO_MINE, DF_BORDER_RIFT, DF_PAL_FACTORY, 1, DF_RGB(0x10, 0x0c, 0x14), 1,
    CLIFFS, 0, BRIDGES, 0, SPOTS, 3, {255, 255},
};
