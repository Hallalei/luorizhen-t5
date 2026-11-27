/* 剧情脚本全跑一遍：每段脚本都从头跑，选项全挑第一个，看会不会卡住。
 * strong 为 1 时带一只 60 级的伙伴（仗都打赢），为 0 时带一只 2 级的（仗多半打输）。
 * 用法：build/storytest [0|1] */
#include "df_core.h"
#include "df_story.h"
#include "df_game.h"
#include "df_dialog.h"
#include "df_reward.h"
#include "df_menu.h"
#include "df_bscene.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int quiet = 1;
static void logf_(const char *m) { if (!quiet) printf("  %s\n", m); }
static uint16_t fb[DF_W * DF_H];

int main(int argc, char **argv)
{
    int strong = argc > 1 ? atoi(argv[1]) : 1;
    if (argc > 2) quiet = 0;
    df_platform pf = {logf_, NULL, NULL, NULL};
    df_init(&pf);
    bs_debug_auto(1);
    int stuck = 0, frames_max = 0;
    /* 标记位会解锁后面的段落：整串反复跑，直到标记位和星章不再变 */
    for (int pass = 0; pass < 8; pass++) {
    uint8_t before[sizeof G.flags + 1];
    memcpy(before, G.flags, sizeof G.flags); before[sizeof G.flags] = G.badges;
    for (int e = 0; e < DF_NENTRIES; e++) {
        df_debug_warp("route1", 6, 9);
        G.nparty = 0;
        game_add_dino(DF_SP_PARASAUR, strong ? 60 : 2);
        if (!quiet) { printf("== %s\n", DF_ENTRIES[e].key); fflush(stdout); }
        story_run(DF_ENTRIES[e].pc);
        int f = 0, down = 0, menus = 0, was_menu = 0;
        df_touch t = {0, 0, 0};
        for (; f < 20000; f++) {
            /* 世界帧要跑一帧才会去接着跑剧情 */
            int busy = story_active() || dlg_active() || menu_active() || bs_active() || reward_active();
            if (!busy && f > 2) break;
            if (down) { t.down = 0; down = 0; }
            else if (menu_active()) {
                /* 挑第一个；同一段里开了好几回选项框（开店这类会一直问的），改挑最后一个离开 */
                if (!was_menu) menus++;
                if (menus > 4) { menu_debug_pick(menu_debug_count() - 1); df_frame(16, &t, fb); continue; }
                int x, y;
                if (menu_debug_xy(0, &x, &y)) { t.down = 1; t.x = x; t.y = y; down = 1; }
            }
            else if (dlg_active() || reward_active()) { t.down = 1; t.x = 120; t.y = 140; down = 1; }
            was_menu = menu_active();
            df_frame(16, &t, fb);
        }
        if (f > frames_max) frames_max = f;
        if (f >= 20000) { printf("卡住：%s\n", DF_ENTRIES[e].key); stuck++; }
    }
    printf("第 %d 遍：星章 %02x（%d 枚），白盐湾 %d，千层峡口 %d，金沙 %d，第一章 %d 第二章 %d 第三章 %d\n", pass + 1,
           G.badges, game_nbadges(), game_flag(DF_FLAG_TRIP_SALTBAY), game_flag(DF_FLAG_TRIP_RIFT),
           game_flag(DF_FLAG_TRIP_GOLDEN), game_flag(DF_FLAG_CH1_DONE), game_flag(DF_FLAG_CH2_DONE), game_flag(DF_FLAG_CH3_DONE));
    if (!memcmp(before, G.flags, sizeof G.flags) && before[sizeof G.flags] == G.badges) break;
    }
    /* 对战本身：三只低级的打擂台主（会累趴换人），再连打野生的（会升级、学招问句） */
    int fights = 0, fight_stuck = 0;
    for (int k = 0; k < 41; k++) {
        df_debug_party(k == 0 ? 6 : 5 + k / 3);
        if (k == 0) df_debug_fight(0, DF_TR_GYM1BOSS, 0);
        else df_debug_fight(1, (k * 7) % DF_NSPECIES, 3 + k % 5);
        df_touch t = {0, 0, 0};
        int f = 0;
        for (; f < 20000 && (bs_active() || dlg_active() || reward_active()); f++) {
            t.down = (dlg_active() || reward_active()) && !t.down;
            t.x = 120; t.y = 140;
            df_frame(16, &t, fb);
        }
        fights++;
        if (f >= 20000) { printf("对战卡住：第 %d 场\n", k); fight_stuck++; }
    }
    int nsw, nlearn;
    bs_debug_counts(&nsw, &nlearn);
    printf("对战 %d 场，卡住 %d 场；其中被逼换人 %d 次，学招问句 %d 次\n", fights, fight_stuck, nsw, nlearn);
    stuck += fight_stuck;
    printf("%s：%d 段脚本，卡住 %d 段，最多跑了 %d 帧；星章 %02x，银元 %lu，队伍 %d 只\n",
           strong ? "强队" : "弱队", DF_NENTRIES, stuck, frames_max, G.badges, (unsigned long)G.money, G.nparty);
    return stuck != 0;
}
