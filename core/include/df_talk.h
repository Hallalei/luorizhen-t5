/* 台词数据的格式。数据在 core/data/talk.c，最早由 tools/export-talk.mjs 从 duck-frontier 导出。 */
#pragma once
#include <stdint.h>
#include <stddef.h>

/* 一句话：who 是说话的镇民 id，NULL 是旁白 */
typedef struct { const char *who; const char *text; } df_line;
/* 一段话：几句连着说 */
typedef struct { const df_line *lines; uint8_t n; } df_say;

/* 镇民：prow 是 portraits 头像的第几行。
 * 每天第一次搭话：hello 里挑一句，再接当天的 days；之后轮着说 chat，说完了说 any。 */
typedef struct {
    const char *id, *name;
    uint8_t prow;
    const char *const *hello; uint8_t nhello;
    const char *const *any; uint8_t nany;
    const char *const *chat; uint8_t nchat;
    const df_say *days; uint8_t ndays;
} df_folk;

extern const df_folk DF_FOLK[];
extern const int DF_NFOLK;

/* 地图上能点的东西：路牌、门廊、出货箱、小龙围栏……
 * act：看完以后做什么，0 没有，DF_ACT_SLEEP 上床睡到第二天 */
#define DF_ACT_SLEEP 1
typedef struct { uint8_t x, y; df_say say; uint8_t act; } df_sign;
typedef struct { const char *map; const df_sign *signs; uint8_t n; } df_signs;

extern const df_signs DF_SIGNS[];
extern const int DF_NSIGNS;
