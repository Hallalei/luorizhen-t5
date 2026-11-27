/* 领奖展示：打赢擂台、套到恐龙、剧情里拿到道具和星章时，整屏压暗、东西掉下来亮个相。
 * 时间线照桌面 games 那个游戏的 ceremony.js（LZ.badgeScene）：压暗 → 落下 → 落地白闪、火花、光圈
 * → 一道高光扫过 → 名字弹出来 → 说明淡入 →（星章）缩小飞进上面那排槽 → 点一下继续。
 * 按出现得多不多分长短：赏金 1 秒、道具 1 秒多、恐龙 1.3 秒、星章 3 秒。没走完点一下直接跳到走完。
 *
 * 东西在推进来之前就已经进了背包、队伍（调用的人先改好 G），这里只管演，退出也不丢东西。
 * 连着推几样排队演，中间不撤暗幕，看着是一整段。 */
#pragma once
#include <stdint.h>
#include "df_game.h"

void reward_item(int item, int n);                 /* DF_ITEMS 里的道具，n 个 */
void reward_badge(int badge);                      /* 刚拿到的星章（G.badges 已经点亮） */
void reward_dino(const df_dino *d, int caught, int boxed); /* caught：套到的 / 别人给的；boxed：队伍满了送回牧场 */
void reward_win(const char *foe, uint32_t money);  /* 打赢驯龙客：名字和赏金 */

int reward_active(void);
/* down：手指按着没有。松手算一下点击 */
void reward_update(uint32_t dt, int down);
void reward_draw(void);
