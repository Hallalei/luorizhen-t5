/* 对战特效和打击感：粒子、每个系各自的招式特效、打中时的顿帧和震屏、跳出来的伤害数字。
 * 照 pokeemerald 的做法每个系一套动画（雷从天上劈下来、火球飞过去、石头砸下来……），
 * 打中那一下学动作游戏的「顿帧」：画面停几十毫秒再震，越疼震得越凶、暴击停得更久。
 * 全部画在对战场地那一块，字和按钮不震。 */
#pragma once
#include <stdint.h>

void fx_reset(void);
/* 出招：side 是出招的一方，type 是招式的系（DF_TYPE_*），dur 是出招动作多长（毫秒），
 * 特效照这个时长排：飞过去的在动作结束时正好打到 */
void fx_attack(int side, int type, uint32_t dur);
/* 挨打：side 挨打的一方，crit 暴击，mult 倍率×100（克制 >100） */
void fx_hit(int side, int crit, int mult);
/* 体力变了：跳个数字（扣血红白、回血绿） */
void fx_hp(int side, int from, int to);
void fx_guard(int side, int blocked);
void fx_heal(int side);
void fx_gather(int side);
void fx_stat(int side, int up);
void fx_status(int side, int status);
void fx_faint(int side);
void fx_land(int side);           /* 放出来落地：一圈尘土 */
void fx_burst(int side, uint16_t c); /* 绝招、口诀卡：一圈放射的光 */

/* 每帧推进；返回 1 表示正在顿帧（动画先别往下走） */
int fx_update(uint32_t dt);
/* 画在恐龙后面（地上的尘土、影子）和前面（其余）；最后把场地那一块按震屏挪一下 */
void fx_draw_back(void);
void fx_draw_front(void);
void fx_shake_apply(int arena_h);
