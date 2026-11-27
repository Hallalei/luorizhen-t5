/* 开场里那几个能转、能推的立体沙盘：地面是会转的 Mode 7，房子、火车头、树、桩子是叠片（sprite stacking），
 * 恐龙和鸭子是立着的牌子。只画 [top, bot) 这几行；天空由调用方补在地平线以上。 */
#pragma once
#include <stdint.h>

#define DIO_HY 44 /* 地平线在第几行，跟开场的天空对齐 */

/* 几个沙盘 */
enum { DIO_NONE, DIO_STATION, DIO_TOWN, DIO_SPRING, DIO_GRASS };

/* 这一镜用哪个沙盘；alt 是裂缝里透出来的另一个年代（DIO_NONE 没有）；show 摆不摆牌子（车站前的鸭子、镇上的恐龙） */
void dio_scene(int scene, int alt, int show);
/* 镜头盯着地上 (tx,ty)，朝 deg 度看（0 朝北、90 朝东），离那点 dist 远、高 h */
void dio_camera(float tx, float ty, float deg, float dist, float h);
/* 哪几行哪一段是另一个年代：每行 [l[y], r[y])，l >= r 这行没有；传 NULL 关掉 */
void dio_alt_rows(const int16_t *l, const int16_t *r);
/* 先画地，再由调用方画天，最后画立着的东西（会高出地平线）。t 是这一镜放了多久（恐龙按它走） */
void dio_ground(int top, int bot);
void dio_objects(int top, int bot, uint32_t t);
