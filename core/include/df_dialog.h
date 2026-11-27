/* 对话框：屏幕下方一块纸面板，三行字，逐字打出来；镇民说话时右上角加一张木牌头像卡。
 * 版式照原版 engine/ui.js 窄屏（宽不到 260）的那套。 */
#pragma once
#include <stdint.h>

/* 排一句话进去；who 是镇民 id，NULL 是旁白。text 要一直有效（用常量字符串） */
void dlg_add(const char *who, const char *text);
int dlg_active(void);
/* 点一下：字还没打完就一下打完，打完了翻下一页，最后一页点完关掉 */
void dlg_tap(void);
void dlg_update(uint32_t dt);
void dlg_draw(void);
