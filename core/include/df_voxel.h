/* 对战里的 3D 恐龙：用代码按身形把恐龙搭成体素（一格一格的小方块），再一层层叠着画（sprite stacking）。
 * 体素放在平台给的大块内存里（板子上是 PSRAM），一边一只：0 我方、1 对方。平台不给大块内存就画不了，
 * 对战照旧画 2D 图。
 *
 * 画法照 SpriteCook「Sprite stacking」那篇：每层是俯视的一片，转同一个角度、往上错开一点叠起来；
 * 镜头压低时把每片压扁（这里压到 0.45）。比那篇多两样：带深度缓冲（照 sprite-stack-engine 的
 * hidden-surface 思路，近的盖远的，不怕腿挡肚子画反）和一圈深色描边，像素画的味道才出得来。 */
#pragma once
#include <stdint.h>
#include "df_core.h"

#define VOX_X 48 /* 身长：尾巴在 0，头朝 +x */
#define VOX_Y 24 /* 身宽 */
#define VOX_Z 40 /* 身高 */

/* 摆的姿势：都是相对站好的样子 */
typedef struct {
    int16_t yaw;     /* 朝向（度）：0 头朝屏幕右，90 朝镜头，180 朝左 */
    int16_t lean;    /* 前倾：越往上的层往头的方向错得越多（每 32 层错 lean 个像素，负的是往后仰） */
    int16_t lift;    /* 离地多高（像素） */
    int16_t stretch; /* 高矮：256 不变，小于 256 蹲下去 */
    uint8_t flash;   /* 往 tint 色里混多少，0..255 */
    uint8_t alpha;   /* 透明（抖动着漏点），255 不透明 */
    uint16_t tint;   /* 闪什么颜色 */
    uint16_t zoom;   /* 放大：256 是一格一像素；离镜头近的我方放大些 */
} vox_pose;

/* 拿平台的大块内存（只拿一次）；拿不到返回 0 */
int vox_init(const df_platform *pf);
/* 在 slot 搭一只：sp 物种，shiny 异色，deco 装饰（0 没有），seed 定这只自己的花纹（素、横纹、斑点）。搭好返回 1 */
int vox_build(int slot, int sp, int shiny, int deco, uint32_t seed);
int vox_ready(int slot);
/* 画：(cx, base) 是脚底中心的屏幕位置 */
void vox_draw(int slot, int cx, int base, const vox_pose *p);
