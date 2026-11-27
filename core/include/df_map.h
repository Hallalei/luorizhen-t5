/* 地图数据的格式。数据在 core/data/map_*.c，最早由 tools/export-maps.mjs 从 duck-frontier 导出。 */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "df_gfx.h"

#define DF_TS 16 /* 一格 16 像素 */

enum { DIR_DOWN, DIR_LEFT, DIR_RIGHT, DIR_UP };

typedef struct { uint8_t x, y; } df_xy;

/* 房子：图贴在 (x,y,w,h) 这块地的底边、左右居中 */
typedef struct { uint8_t x, y, w, h; const df_img *img; } df_house;

/* 树：kind 0 松 1 橡 2 苏铁，图在 cliffs_cave_sheet */
typedef struct { uint8_t x, y, kind; } df_tree;

/* 一天里的钟点：DF_SCHED_H0 点起，每个整点一格 */
#define DF_SCHED_H0 6
#define DF_SCHED_N 20
typedef struct { uint8_t x, y, dir; const char *away; } df_sched;

/* 镇民：row 是造型行（0–9 ducks_sheet，10 起 townsfolk_ext），patrol 是在站点周围踱步的格数。
 * 只在这张图上的人（训练家、向导）：name 是名字（镇民用档案里的名字，这里 NULL），
 * talk 是点他时跑的剧情脚本，trainer 是训练家 id、sight 是他看多远，hide 是这个标记位立起来就不出现 */
typedef struct {
    const char *id; uint8_t row, patrol; df_sched plan[DF_SCHED_N];
    const char *name, *talk, *trainer; uint8_t sight; const char *hide;
} df_npc;

/* 出入口：踩上去去别的地图 */
typedef struct { uint8_t x, y; const char *to; uint8_t tx, ty, dir; } df_portal;

typedef struct { uint8_t x0, y0, x1, y1; const char *name; } df_zone;

/* 悬崖：从 (x,y) 往右 w 格、3 格高；kind 0 松林石崖 1 红砂峡谷；stair 是台阶所在列，255 没有 */
typedef struct { uint8_t x, y, w, kind, stair; } df_cliff;
/* 木桥：vert 1 是竖着的 */
typedef struct { uint8_t x, y, w, h, vert; } df_bridge;
/* 地上的点：矿石、化石、石碑、神龛、线索、篝火、温泉、桥头、码头 */
enum { SPOT_ORE, SPOT_FOSSIL, SPOT_TABLET, SPOT_SHRINE, SPOT_CLUE, SPOT_CAMPFIRE, SPOT_HOTSPRING, SPOT_BRIDGE, SPOT_PIER };
typedef struct { uint8_t x, y, kind; } df_spot;

/* 地形：决定地面、水、地边怎么画（原版 BIOME_PRESETS） */
enum { DF_BIO_TOWN, DF_BIO_COURTYARD, DF_BIO_CELLAR, DF_BIO_HOTSPRING, DF_BIO_MINE, DF_BIO_FOREST, DF_BIO_LAKE,
       DF_BIO_CANYON, DF_BIO_GYM_THUNDER, DF_BIO_GYM_REDROCK, DF_BIO_HARBOR, DF_BIO_BEACH, DF_BIO_HALL,
       DF_BIO_GYM_WIND, DF_BIO_RIFT, DF_BIO_LAVA, DF_BIO_CRATER, DF_BIO_ECHO };
enum { DF_BORDER_FOREST, DF_BORDER_CANYON, DF_BORDER_OCEAN, DF_BORDER_RIFT, DF_BORDER_INTERIOR };
/* 没有图可贴时的地面色板（原版 BG_PAL） */
enum { DF_PAL_LAWN, DF_PAL_OFFICE, DF_PAL_GYM1, DF_PAL_GYM2, DF_PAL_BEACH, DF_PAL_STAGE, DF_PAL_FACTORY, DF_PAL_LAB, DF_PAL_EXPO };

/* 摆设：layer 0 落地家具（跟鸭子一起按脚底排序），1 挂墙上，2 窗口透进来的光，
 * 这三种的 (sx,sy,sw,sh) 是 interior_sheet 上的位置；
 * 3 帐篷、4 空心木、5 矿洞拱门，图在 cliffs_cave_sheet */
typedef struct { uint8_t x, y, layer, sx, sy, sw, sh; } df_furn;

/* 光源：kind 0 灯 1 火把 2 壁炉 3 琥珀，r 是光晕半径（像素） */
typedef struct { uint8_t x, y, kind, r; } df_light;

typedef struct {
    const char *id, *name;
    uint8_t w, h;
    const char *rows;      /* h 行，每行 w 个字 + 结尾 0，按 (w+1) 跨行 */
    const uint8_t *solid;  /* w*h，1 挡路 */
    const df_img *bg;      /* 整张烘好的地面，没有就是 NULL */
    const df_house *houses; uint8_t nhouses;
    const df_tree *trees; uint8_t ntrees;
    const df_xy *prop_trees; uint8_t nprop_trees; /* props_sheet 的小树 */
    const df_xy *lamps; uint8_t nlamps;
    const df_npc *npcs; uint8_t nnpcs;
    const df_portal *portals; uint8_t nportals;
    const df_zone *zones; uint8_t nzones;
    /* 以下只有室内图有，室外图留空（0） */
    uint8_t interior;
    uint8_t floor_x, wall_x;  /* 地板、北墙在 interior_sheet 的哪一列 */
    const df_furn *furn; uint8_t nfurn;
    const df_light *lights; uint8_t nlights;
    uint8_t biome, border, pal, mine; /* mine：矿洞的画法 */
    uint16_t void_c;                  /* 地图外面的底色 */
    uint8_t encounters;               /* 有野生恐龙出没（草丛里遇敌） */
    const df_cliff *cliffs; uint8_t ncliffs;
    const df_bridge *bridges; uint8_t nbridges;
    const df_spot *spots; uint8_t nspots;
    df_xy gate;                       /* 矿洞大门，x 255 没有 */
} df_map;

extern const df_map MAP_ROUTE1, MAP_B1, MAP_TOWER, MAP_BACKHILL, MAP_MINE1, MAP_WESTWOOD, MAP_REEDLAKE,
    MAP_WILD1, MAP_GYM1, MAP_ROUTE2, MAP_GYM2, MAP_HK_STREET, MAP_HK_BEACH, MAP_HK_HALL, MAP_HK_GYM,
    MAP_SZ_STREET, MAP_SZ_MARKET, MAP_SZ_MOLD, MAP_SZ_LAB, MAP_SZ_HALL;
