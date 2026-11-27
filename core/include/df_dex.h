/* 恐龙图鉴的文字（core/data/dex.c）和图鉴界面（core/src/dexview.c）。
 * 界面从右上角「图鉴」按钮打开，游戏停住；两页：「伙伴」看身边的恐龙，「图鉴」看全部 31 种。 */
#pragma once
#include <stdint.h>
#include "df_core.h"
#include "df_dinos.h"

typedef struct {
    const char *era, *diet, *habit;  /* 时代、吃什么、习性（「白天活动、成群迁徙」） */
    const char *persona, *dex;       /* 一句性格、一段图鉴说明 */
    const char *forms[4];            /* 四个形态各一句，NULL 用 dex */
    const char *br[2][2];            /* 分化以后成体、古王的说明，NULL 用 forms */
} df_dex;
extern const df_dex DF_DEX[DF_NSPECIES];

/* 装饰：给伙伴戴上，3D 对战里看得见。拿到几枚星章就解锁到哪一样；编号 0 是没戴 */
#define DF_NDECOS 7
typedef struct { const char *name; uint8_t badges; } df_deco;
extern const df_deco DF_DECOS[DF_NDECOS];

/* 这只恐龙眼下这个样子的说明 */
const char *dex_text_of(int sp, int form, int br);

void dex_open(void);
int dex_active(void);
void dex_update(uint32_t dt, const df_touch *t);
void dex_draw(uint32_t anim_ms);
/* 地图按钮底下的图鉴按钮，大小跟地图按钮一样 */
void dex_button_draw(int x, int y);
