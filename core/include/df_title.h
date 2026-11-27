/* 开机动画和标题页。
 * 开机先放一段：天从黑亮起来，太阳往平顶山后面落，鸭子领着恐龙从山脊上走过，「落日镇」三个大字浮出来；
 * 点一下跳过。放完出两个按钮：有存档时「继续」（底下写第几天、在哪）和「新游戏」，
 * 有存档还点「新游戏」先问一句会不会盖掉。 */
#pragma once
#include <stdint.h>
#include "df_core.h"

enum { TITLE_NONE, TITLE_NEW, TITLE_CONTINUE };

/* save_line：继续按钮底下那行（「第 3 天 · 落日镇」），NULL 是没存档 */
void title_start(const char *save_line);
int title_active(void);
void title_close(void);
/* 返回 TITLE_NEW / TITLE_CONTINUE 时标题页已经关了 */
int title_update(uint32_t dt, const df_touch *t);
void title_draw(void);
