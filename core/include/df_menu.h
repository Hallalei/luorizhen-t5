/* 选项框：世界压暗，几块纸条按钮竖着排在屏幕中间，长的选项折成几行；点哪块选哪块。
 * 一屏放不下就分页，最后一块是「下一页……」（翻到底回第一页）。照原版 engine/ui.js 的 choiceMenu，改成点按。 */
#pragma once

#define MENU_MAX 12

/* title 可以是 NULL；选项文字要一直有效到选完 */
void menu_open(const char *title, const char *const *opts, int n);
int menu_active(void);
/* 选好了返回第几个并关掉，还没选返回 -1 */
int menu_take(void);
/* (x,y) 在哪个按钮上；关掉（只给能反悔的选项框用，比如镇民的「随便聊聊 / 有正事」） */
int menu_over(int x, int y);
void menu_close(void);
/* down：手指按着；tapped：这一帧刚松手（x、y 是松手的位置） */
void menu_touch(int down, int tapped, int x, int y);
void menu_draw(void);
/* 测试用：这一页第 i 块按钮的中心点，没有返回 0 */
int menu_debug_xy(int i, int *x, int *y);
/* 测试用：一共几个选项；直接选第 i 个（不管在第几页） */
int menu_debug_count(void);
void menu_debug_pick(int i);
