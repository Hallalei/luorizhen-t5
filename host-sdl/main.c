/* 电脑版：在 Mac 上用 SDL2 跑同一套游戏核心，鼠标当手指。
 *
 * 开窗口玩：  build/df            （--rot 90 模拟竖着装的板子屏）
 * 不开窗口截图（给自动检查用）：
 *   build/df --shot out.bmp --frames 120 --tap 10:200,40 --tap 60:30,150
 *   --tap 帧号:x,y 是在第几帧按一下屏幕坐标 (x,y)，下一帧松开；每帧按 16 毫秒算
 *   --time 20:30 开局把游戏钟拨到晚上 8 点半（凌晨的钟点写 1:00 这样）
 *   --at b1:3,2  开局把鸭子放到哪张图的哪一格
 *   --hold 起-止:x,y 是从第几帧按到第几帧（含），一直按在 (x,y)
 *   --fight w:恐龙编号:等级 / t:驯龙客编号:0  开局直接开打（没伙伴就先给一只）
 *   --party 等级  开局给一队这个等级的伙伴（看换龙、行囊用）
 *   --reward 种:号  一开始就演一段领奖展示（item:道具号 badge:星章号 dino:恐龙号 win:驯龙客号），看效果、录宣发片用
 *   --seq 起:隔  从第几帧起每隔几帧存一张，--shot 的名字里写 %03d（看走路快慢、镇民步态用）
 *   --save 目录  存档放哪儿。开窗口玩默认放 ~/.duck-frontier-t5/；不开窗口截图默认不存不读
 */
#include "df_core.h"
#include "df_bscene.h"
#include "df_present.h"
#include "df_reward.h"
#include "df_dinos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void log_stdout(const char *m) { printf("[df] %s\n", m); }

/* 存档：目录里 save0.bin、save1.bin 两份；没给目录就不存 */
static char g_save_dir[512];
static void save_path(int slot, char *out, size_t cap) { snprintf(out, cap, "%s/save%d.bin", g_save_dir, slot); }
static int save_write_file(int slot, const void *buf, uint32_t n)
{
    if (!g_save_dir[0]) return -1;
    char p[600], tmp[620];
    save_path(slot, p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    size_t w = fwrite(buf, 1, n, f);
    fclose(f);
    if (w != n || rename(tmp, p) != 0) return -1;
    return (int)n;
}
static int save_read_file(int slot, void *buf, uint32_t cap)
{
    if (!g_save_dir[0]) return -1;
    char p[600];
    save_path(slot, p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    size_t r = fread(buf, 1, cap, f);
    fclose(f);
    return (int)r;
}
static void *big_alloc(uint32_t n) { return malloc(n); }
static const df_platform PF = {log_stdout, save_write_file, save_read_file, big_alloc};

static uint16_t game[DF_W * DF_H];
static uint16_t screen[480 * 320];

static int write_bmp(const char *path, const uint16_t *px, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int row = w * 3, pad = (4 - row % 4) % 4, size = 54 + (row + pad) * h;
    unsigned char hd[54] = {'B', 'M'};
    #define P32(o, v) do { hd[o] = (v) & 255; hd[o+1] = ((v) >> 8) & 255; hd[o+2] = ((v) >> 16) & 255; hd[o+3] = ((v) >> 24) & 255; } while (0)
    P32(2, size); P32(10, 54); P32(14, 40); P32(18, w); P32(22, h);
    hd[26] = 1; hd[28] = 24;
    fwrite(hd, 1, 54, f);
    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            uint16_t p = px[y * w + x];
            unsigned char b[3] = {(unsigned char)((p & 31) << 3), (unsigned char)(((p >> 5) & 63) << 2),
                                  (unsigned char)((p >> 11) << 3)};
            fwrite(b, 1, 3, f);
        }
        static const unsigned char z[3] = {0};
        fwrite(z, 1, (size_t)pad, f);
    }
    fclose(f);
    return 1;
}

typedef struct { int frame, end, x, y; } tap;
static int g_clock = -1; /* --time 拨的钟，一天里第几分钟 */
static char g_at_map[16]; static int g_at_x, g_at_y; /* --at */
static char g_fight = 0; static int g_fight_who, g_fight_lv, g_party_lv = 0; /* --fight --party */
static char g_reward[8]; static int g_reward_n = -1; /* --reward */

/* --reward：星章先点亮前面几枚，恐龙先加进队伍，再演 */
static void debug_reward(void)
{
    if (g_reward_n < 0) return;
    if (!strcmp(g_reward, "item") && g_reward_n < DF_NITEMS) reward_item(g_reward_n, 5);
    else if (!strcmp(g_reward, "badge") && g_reward_n < DF_NBADGES) {
        G.badges |= (uint8_t)((2u << g_reward_n) - 1);
        reward_badge(g_reward_n);
    } else if (!strcmp(g_reward, "dino") && g_reward_n < DF_NSPECIES) {
        game_add_dino(g_reward_n, 8);
        reward_dino(&G.party[G.nparty - 1], 1, 0);
    } else if (!strcmp(g_reward, "win") && g_reward_n < DF_NTRAINERS) {
        reward_win(DF_TRAINERS[g_reward_n].title, 1200);
    }
}
static int g_stage = -1; /* --stage */
static int g_seq0 = -1, g_seqk = 1; /* --seq */

static int run_headless(const df_screen *scr, const char *shot, int frames, tap *taps, int ntap)
{
    df_init(&PF);
    if (g_clock >= 0) df_debug_set_clock(g_clock);
    if (g_at_map[0]) df_debug_warp(g_at_map, g_at_x, g_at_y);
    if (g_party_lv) df_debug_party(g_party_lv);
    if (g_stage >= 0) df_debug_stage(g_stage);
    if (g_fight) df_debug_fight(g_fight == 'w', g_fight_who, g_fight_lv);
    debug_reward();
    for (int f = 0; f < frames; f++) {
        df_touch t = {0};
        for (int i = 0; i < ntap; i++)
            if (f >= taps[i].frame && f <= taps[i].end && df_touch_map(scr, taps[i].x, taps[i].y, &t.x, &t.y)) t.down = 1;
        df_frame(16, &t, game);
        if (g_seq0 >= 0 && f >= g_seq0 && (f - g_seq0) % g_seqk == 0) {
            char nm[512];
            snprintf(nm, sizeof nm, shot, (f - g_seq0) / g_seqk);
            df_present(scr, game, screen);
            if (!write_bmp(nm, screen, scr->scr_w, scr->scr_h)) { fprintf(stderr, "写不了 %s\n", nm); return 1; }
        }
    }
    if (g_seq0 >= 0) return 0;
    df_present(scr, game, screen);
    if (!write_bmp(shot, screen, scr->scr_w, scr->scr_h)) { fprintf(stderr, "写不了 %s\n", shot); return 1; }
    printf("截图写到 %s（%dx%d）\n", shot, scr->scr_w, scr->scr_h);
    return 0;
}

#ifdef DF_HAVE_SDL
#include <SDL.h>
static int run_window(const df_screen *scr)
{
    if (!g_save_dir[0] && getenv("HOME")) { /* 开窗口玩默认存在家目录下 */
        snprintf(g_save_dir, sizeof g_save_dir, "%s/.duck-frontier-t5", getenv("HOME"));
        char cmd[600];
        snprintf(cmd, sizeof cmd, "mkdir -p '%s'", g_save_dir);
        if (system(cmd) != 0) g_save_dir[0] = 0;
    }
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "%s\n", SDL_GetError()); return 1; }
    SDL_Window *win = SDL_CreateWindow("duck-frontier-t5", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       scr->scr_w * 2, scr->scr_h * 2, SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, scr->scr_w, scr->scr_h);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                                         scr->scr_w, scr->scr_h);
    df_init(&PF);
    if (g_clock >= 0) df_debug_set_clock(g_clock);
    if (g_at_map[0]) df_debug_warp(g_at_map, g_at_x, g_at_y);
    if (g_party_lv) df_debug_party(g_party_lv);
    if (g_stage >= 0) df_debug_stage(g_stage);
    if (g_fight) df_debug_fight(g_fight == 'w', g_fight_who, g_fight_lv);
    debug_reward();
    uint32_t last = SDL_GetTicks();
    df_touch t = {0};
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) goto done;
            if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEMOTION || e.type == SDL_MOUSEBUTTONUP) {
                int mx = e.type == SDL_MOUSEMOTION ? e.motion.x : e.button.x;
                int my = e.type == SDL_MOUSEMOTION ? e.motion.y : e.button.y;
                if (e.type == SDL_MOUSEBUTTONDOWN) t.down = 1;
                if (e.type == SDL_MOUSEBUTTONUP) t.down = 0;
                if (!df_touch_map(scr, mx, my, &t.x, &t.y) && e.type == SDL_MOUSEBUTTONDOWN) t.down = 0;
            }
        }
        uint32_t now = SDL_GetTicks();
        df_frame(now - last, &t, game);
        last = now;
        df_present(scr, game, screen);
        SDL_UpdateTexture(tex, NULL, screen, scr->scr_w * 2);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }
done:
    SDL_Quit();
    return 0;
}
#endif

int main(int argc, char **argv)
{
    df_screen scr = {0, 0, 480, 320};
    const char *shot = NULL;
    int frames = 60, ntap = 0;
    tap taps[512];
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rot") && i + 1 < argc) scr.rot = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--at") && i + 1 < argc) {
            if (sscanf(argv[++i], "%15[^:]:%d,%d", g_at_map, &g_at_x, &g_at_y) != 3) { fprintf(stderr, "--at 图:x,y\n"); return 2; }
        }
        else if (!strcmp(argv[i], "--time") && i + 1 < argc) {
            int h, m;
            if (sscanf(argv[++i], "%d:%d", &h, &m) != 2) { fprintf(stderr, "--time 时:分\n"); return 2; }
            if (h < 6) h += 24; /* 凌晨 1 点算前一天的 25 点 */
            g_clock = h * 60 + m;
        }
        else if (!strcmp(argv[i], "--fight") && i + 1 < argc) {
            if (sscanf(argv[++i], "%c:%d:%d", &g_fight, &g_fight_who, &g_fight_lv) != 3) { fprintf(stderr, "--fight w:恐龙:等级 或 t:驯龙客:0\n"); return 2; }
        }
        else if (!strcmp(argv[i], "--party") && i + 1 < argc) g_party_lv = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--reward") && i + 1 < argc) {
            if (sscanf(argv[++i], "%7[a-z]:%d", g_reward, &g_reward_n) != 2) { fprintf(stderr, "--reward item:号 / badge:号 / dino:号 / win:驯龙客号\n"); return 2; }
        }
        else if (!strcmp(argv[i], "--stage") && i + 1 < argc) g_stage = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seq") && i + 1 < argc) {
            if (sscanf(argv[++i], "%d:%d", &g_seq0, &g_seqk) != 2 || g_seqk < 1) { fprintf(stderr, "--seq 起:隔\n"); return 2; }
        }
        else if (!strcmp(argv[i], "--auto")) bs_debug_auto(1); /* 对战自动出招，测试用 */
        else if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot = argv[++i];
        else if (!strcmp(argv[i], "--save") && i + 1 < argc) snprintf(g_save_dir, sizeof g_save_dir, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--tap") && i + 1 < argc && ntap < 512) {
            tap *t = &taps[ntap++];
            if (sscanf(argv[++i], "%d:%d,%d", &t->frame, &t->x, &t->y) != 3) { fprintf(stderr, "--tap 帧号:x,y\n"); return 2; }
            t->end = t->frame;
        } else if (!strcmp(argv[i], "--hold") && i + 1 < argc && ntap < 512) {
            tap *t = &taps[ntap++];
            if (sscanf(argv[++i], "%d-%d:%d,%d", &t->frame, &t->end, &t->x, &t->y) != 4) { fprintf(stderr, "--hold 起-止:x,y\n"); return 2; }
        } else { fprintf(stderr, "不认得参数 %s\n", argv[i]); return 2; }
    }
    if (scr.rot) { scr.scr_w = 320; scr.scr_h = 480; }
    if (shot) return run_headless(&scr, shot, frames, taps, ntap);
#ifdef DF_HAVE_SDL
    return run_window(&scr);
#else
    fprintf(stderr, "这一版编译时没找到 SDL2，只能 --shot 截图\n");
    return 1;
#endif
}
