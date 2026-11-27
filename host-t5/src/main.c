/* T5AI-Board 平台层：拿屏和触摸，每帧跑一次游戏核心，放大旋转后刷屏。
 * 接法照 TuyaOpen examples/peripherals/camera/output_display（刷帧缓冲）
 * 和 boards/T5AI/TUYA_T5AI_BOARD（屏和触摸都登记在 DISPLAY_NAME 名下）。
 *
 * 上板子要确认的三件事，都在下面的宏里调：
 *   DF_ROT       画面怎么转（90 或 270），看鸭子是不是头朝上
 *   DF_TP_FLIP_X / DF_TP_FLIP_Y  点哪走哪对不上时，翻转触点
 */
#include "tuya_cloud_types.h"
#include "tal_api.h"
#include "tkl_output.h"
#include "board_com_api.h"
#include "tdl_display_manage.h"
#include "tdl_tp_manage.h"
#include "tal_kv.h"
#include <string.h>

#include "df_core.h"
#include "df_present.h"
#include "df_bscene.h"

#ifndef DF_ROT
#define DF_ROT 90
#endif
#ifndef DF_TP_FLIP_X
#define DF_TP_FLIP_X 0
#endif
#ifndef DF_TP_FLIP_Y
#define DF_TP_FLIP_Y 0
#endif
#define FB_NUM 2

static TDL_DISP_HANDLE_T sg_disp;
static TDL_DISP_DEV_INFO_T sg_info;
static TDL_FB_MANAGE_HANDLE_T sg_fbm;
static TDL_TP_HANDLE_T sg_tp;
static df_screen sg_scr;
static uint16_t sg_game[DF_W * DF_H]; /* 75 KB，放 SRAM */

static void df_log_cb(const char *m) { PR_NOTICE("%s", m); }

/* 存档：放进 TuyaOpen 的键值存储（底下是 littlefs，自带磨损均衡），两份各一个键 */
static const char *const SAVE_KEY[2] = {"dfsave0", "dfsave1"};
static int save_write_kv(int slot, const void *buf, uint32_t n)
{
    if (slot < 0 || slot > 1) return -1;
    return tal_kv_set(SAVE_KEY[slot], (const uint8_t *)buf, n) == 0 ? (int)n : -1;
}
static int save_read_kv(int slot, void *buf, uint32_t cap)
{
    if (slot < 0 || slot > 1) return -1;
    uint8_t *v = NULL;
    size_t len = 0;
    if (tal_kv_get(SAVE_KEY[slot], &v, &len) != 0 || !v) return -1;
    size_t n = len < cap ? len : cap;
    memcpy(buf, v, n);
    tal_kv_free(v);
    return (int)n;
}
static void *big_alloc_psram(uint32_t n) { return tal_psram_malloc(n); } /* 对战 3D 恐龙的体素，放 PSRAM */
static const df_platform PF = {df_log_cb, save_write_kv, save_read_kv, big_alloc_psram};

static OPERATE_RET display_init(void)
{
    OPERATE_RET rt = OPRT_OK;
    sg_disp = tdl_disp_find_dev(DISPLAY_NAME);
    if (!sg_disp) { PR_ERR("display %s not found", DISPLAY_NAME); return OPRT_NOT_FOUND; }
    TUYA_CALL_ERR_RETURN(tdl_disp_dev_get_info(sg_disp, &sg_info));
    if (sg_info.fmt != TUYA_PIXEL_FMT_RGB565) { PR_ERR("fmt %d not rgb565", sg_info.fmt); return OPRT_NOT_SUPPORTED; }
    TUYA_CALL_ERR_RETURN(tdl_disp_dev_open(sg_disp));
    tdl_disp_set_brightness(sg_disp, 100);
    TUYA_CALL_ERR_RETURN(tdl_disp_fb_manage_init(&sg_fbm));
    for (int i = 0; i < FB_NUM; i++)
        TUYA_CALL_ERR_RETURN(tdl_disp_fb_manage_add(sg_fbm, sg_info.fmt, sg_info.width, sg_info.height));

    sg_scr.scr_w = sg_info.width;
    sg_scr.scr_h = sg_info.height;
    sg_scr.swap = sg_info.is_swap ? 1 : 0;
    /* 屏是横的就不转，竖的按 DF_ROT 转 */
    sg_scr.rot = sg_info.width >= sg_info.height ? 0 : DF_ROT;
    PR_NOTICE("display %ux%u swap=%d rot=%d", sg_info.width, sg_info.height, sg_scr.swap, sg_scr.rot);
    return OPRT_OK;
}

static void touch_init(void)
{
    sg_tp = tdl_tp_find_dev(DISPLAY_NAME);
    if (!sg_tp || tdl_tp_dev_open(sg_tp) != OPRT_OK) {
        PR_ERR("touch %s not available", DISPLAY_NAME);
        sg_tp = NULL;
    }
}

static int last_tx, last_ty, last_down;
static uint32_t n_taps;

static void touch_read(df_touch *t)
{
    TDL_TP_POS_T pos;
    uint8_t n = 0;
    t->down = 0;
    if (!sg_tp || tdl_tp_dev_read(sg_tp, 1, &pos, &n) != OPRT_OK || n == 0) return;
    int x = pos.x, y = pos.y;
    if (DF_TP_FLIP_X) x = sg_scr.scr_w - 1 - x;
    if (DF_TP_FLIP_Y) y = sg_scr.scr_h - 1 - y;
    if (df_touch_map(&sg_scr, x, y, &t->x, &t->y)) t->down = 1;
}

__attribute__((unused)) static void show(void) /* 只有截屏版用 */
{
    TDL_DISP_FRAME_BUFF_T *fb;
    while (!(fb = tdl_disp_get_free_fb(sg_fbm))) tal_system_sleep(1);
    df_present(&sg_scr, sg_game, (uint16_t *)fb->frame);
    tdl_disp_dev_flush(sg_disp, fb);
}

#ifdef DF_BOARD_SHOTS
/* 调试固件：开机把每张图走一遍，游戏画面（240×160 RGB565）用十六进制从串口吐出来，
 * 跟桌面版同一位置的截图逐像素比，分清是游戏核心画错了还是放大刷屏出了岔子。 */
static void dump_shot(const char *name)
{
    static const char HEX[] = "0123456789abcdef";
    static char line[DF_W / 2 * 4 + 12];
    tkl_log_output("SHOT %s %d %d\r\n", name, DF_W, DF_H);
    for (int y = 0; y < DF_H; y++)
        for (int half = 0; half < 2; half++) {
            char *p = line;
            *p++ = 'R';
            *p++ = HEX[y >> 4]; *p++ = HEX[y & 15]; *p++ = (char)('0' + half); /* 第几行、哪一半，丢了能看出来 */
            for (int x = half * DF_W / 2; x < (half + 1) * DF_W / 2; x++) {
                uint16_t v = sg_game[y * DF_W + x];
                *p++ = HEX[v >> 12]; *p++ = HEX[(v >> 8) & 15]; *p++ = HEX[(v >> 4) & 15]; *p++ = HEX[v & 15];
            }
            *p++ = '\r'; *p++ = '\n'; *p = 0;
            tkl_log_output("%s", line);
            tal_system_sleep(4); /* 慢点吐，串口缓冲会丢 */
        }
    tkl_log_output("ENDSHOT\r\n");
}

static void shot_tour(void)
{
    df_touch none = {0, 0, 0};
    tal_system_sleep(3000); /* 等串口那头准备好 */
    for (int i = 0; i < df_debug_map_count(); i++) {
        int x, y;
        const char *id = df_debug_map_at(i, &x, &y);
        df_debug_warp(id, x, y);
        for (int f = 0; f < 90; f++) { df_frame(16, &none, sg_game); show(); }
        dump_shot(id);
    }
}
#endif

static void game_loop(void)
{
    uint32_t last = tal_system_get_millisecond();
    uint32_t stat_t = last, stat_n = 0, stat_game = 0, stat_present = 0, stat_flush = 0;
    df_init(&PF);
#ifdef DF_BOARD_SHOTS
    shot_tour();
    last = tal_system_get_millisecond();
#endif
#ifdef DF_BENCH_3D /* 量 3D 对战的帧率：跳过标题，自动跟霸王龙打，打完再开一场 */
    df_debug_party(30);
    bs_debug_auto(1);
#endif
    for (;;) {
#ifdef DF_BENCH_3D
        if (!bs_active()) df_debug_fight(1, 27, 34);
#endif
        df_touch t;
        touch_read(&t);
        if (t.down && !last_down) { last_tx = t.x; last_ty = t.y; n_taps++; } /* 串口报最后一次点在哪 */
        last_down = t.down;
        uint32_t now = tal_system_get_millisecond();
        df_frame(now - last, &t, sg_game);
        last = now;
        uint32_t t1 = tal_system_get_millisecond();

        TDL_DISP_FRAME_BUFF_T *fb = tdl_disp_get_free_fb(sg_fbm);
        if (!fb) { tal_system_sleep(1); continue; }
        df_present(&sg_scr, sg_game, (uint16_t *)fb->frame);
        uint32_t t2 = tal_system_get_millisecond();
        tdl_disp_dev_flush(sg_disp, fb);
        uint32_t t3 = tal_system_get_millisecond();

        /* 每 5 秒在串口报一次各段耗时，量帧率用 */
        stat_n++;
        stat_game += t1 - now;
        stat_present += t2 - t1;
        stat_flush += t3 - t2;
        if (t3 - stat_t >= 5000) {
            PR_NOTICE("fps=%u game=%ums present=%ums flush=%ums heap=%d",
                      (unsigned)(stat_n * 1000 / (t3 - stat_t)), (unsigned)(stat_game / stat_n),
                      (unsigned)(stat_present / stat_n), (unsigned)(stat_flush / stat_n),
                      tal_system_get_free_heap_size());
            char st[200];
            df_debug_status(st, sizeof st);
            PR_NOTICE("status %s taps=%u last_tap=%d,%d", st, (unsigned)n_taps, last_tx, last_ty);
            stat_t = t3;
            stat_n = stat_game = stat_present = stat_flush = 0;
        }
        tal_system_sleep(1); /* 让一下别的任务 */
    }
}

static void user_main(void)
{
    tal_log_init(TAL_LOG_LEVEL_DEBUG, 4096, (TAL_LOG_OUTPUT_CB)tkl_log_output);
    tal_kv_init(&(tal_kv_cfg_t){.seed = "sunsetduckfront1", .key = "dinoranchsave026"}); /* 存档用 */
    board_register_hardware();
    if (display_init() != OPRT_OK) {
        PR_ERR("display init failed");
        return;
    }
    touch_init();
    game_loop();
}

static THREAD_HANDLE sg_thread;

static void app_thread(void *arg)
{
    (void)arg;
    user_main();
    tal_thread_delete(sg_thread);
    sg_thread = NULL;
}

void tuya_app_main(void)
{
    THREAD_CFG_T cfg = {0};
    cfg.stackDepth = 1024 * 16;
    cfg.priority = THREAD_PRIO_1;
    cfg.thrdname = "duck_frontier";
    tal_thread_create_and_start(&sg_thread, NULL, NULL, app_thread, NULL, &cfg);
}
