/* 野外和镇上：20 张图。镜头跟着鸭子走，点地面寻路，按住朝手指方向走，
 * 点人走过去说话，点路牌、门廊走过去看，点房子走到门口进门。
 * 镇民照钟点表在各处走动、出门、回来，在站点附近踱步，偶尔冒个小表情。
 * 说话、看东西走剧情脚本（df_story.h）；驯龙客看见你就上来打，草丛里会窜出野生恐龙（df_bscene.h）。
 * 画法照 port-src/scenes/overworld.js：地面 → 地面小物件 → 按脚底排序的房子/树干/路灯/家具/鸭子
 * → 树冠 → 天色和灯光 → 飘叶 → 钟 → 对话框 → 选项框。
 */
#include "df_core.h"
#include "df_gfx.h"
#include "df_map.h"
#include "df_talk.h"
#include "df_dialog.h"
#include "df_reward.h"
#include "df_terrain.h"
#include "df_story.h"
#include "df_game.h"
#include "df_menu.h"
#include "df_bscene.h"
#include "df_text.h"
#include "df_dinos.h"
#include "df_diorama.h"
#include "df_mapview.h"
#include "df_dex.h"
#include "df_save.h"
#include "df_title.h"
#include "df_voxel.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TS DF_TS
#define MAXW 64
#define MAXH 64
#define WALK_PX_PER_S 80    /* 原版每帧 2 像素（宝可梦跑步的速度）太冲；宝可梦走路每秒 60，星露谷大约 80，取 80 */
#define STEP_FRAME_MS (67 * 120 / WALK_PX_PER_S) /* 走路动画一帧多久：跟着速度变，一个四帧循环还是走两格，脚不打滑 */
#define NPC_PX_PER_S 39     /* 原版每帧 0.65 像素 */
#define HOLD_MS 220         /* 按住超过这么久算「按住走」 */
#define HOLD_MOVE 10        /* 按下后手指挪动超过这么多像素也算 */
#define MAX_NPC 12
#define NPC_PATH 128

/* 游戏钟：早上 6:30 开始，到半夜 2 点（26:00）这一天结束；现实 7 秒走 10 分钟（原版 dayClock） */
#define CLOCK_START (6 * 60 + 30)
#define CLOCK_END (26 * 60)
#define MS_PER_MIN 700

typedef struct { int16_t x, y; } pt;

/* 走路时看的列：下 左 右 上 */
static const uint8_t IDLE_COL[4] = {0, 1, 2, 3};
static const uint8_t WALK_COL[4] = {4, 8, 12, 16};
static const int8_t DX[4] = {0, -1, 1, 0}, DY[4] = {1, 0, 0, -1};

/* hud_icons 里的格子 */
enum { ICON_SUN = 12, ICON_NOTE = 19, ICON_DOTS = 20, ICON_HEART = 21, ICON_ALERT = 22 };

/* 三只等人挑的小恐龙，在棉婶牧场的围栏里（dinos_early 第一行前三格） */
static const struct { uint8_t x, y, col; } STARTERS[3] = {{25, 19, 0}, {27, 19, 1}, {29, 19, 2}};

typedef struct {
    int px, py;
    pt at;                  /* 正在走向（或站着）的格子 */
    uint8_t dir, present, moving, leaving, hidden;
    uint32_t walk_ms, move_acc;
    pt anchor;              /* 钟点表里该待的格子，在它周围踱步 */
    uint8_t anchor_dir;
    int applied;            /* 已经照钟点表第几格安排过，-1 还没有 */
    pt path[NPC_PATH];
    int plen, pidx;
    int32_t wander_ms, bubble_cd, hold_ms;
    int32_t turn_ms;        /* 转过身先站一下再迈步（宝可梦随意走动的镇民也这样），>0 正在等 */
    uint8_t glance;         /* 玩家走近，正扭头看着玩家 */
    uint16_t spd;           /* 走多快（像素/秒），每人略有不同 */
    int bubble_icon;        /* -1 没有 */
    uint32_t bubble_ms;
} actor;

static const df_map *M;
static actor A[MAX_NPC];
static int NA;

static struct {
    int px, py;            /* 鸭子左上角，世界像素 */
    pt at;                 /* 正在走向（或站着）的格子 */
    pt from;               /* 上一格，出入口退回用 */
    int dir;
    int moving;
    uint32_t step_ms, move_acc;
    pt path[MAXW * MAXH];
    int plen, pidx;
    pt dest;               /* 点地面时要去的格子 */
    int talk;              /* 走到后要面对的镇民，-1 没有 */
    const df_obj *sign;    /* 走到后要看的路牌、门廊这类东西 */
    pt goal;               /* 走到它旁边就算到的格子（sign 或挡路的门） */
    int goal_portal;       /* goal 是个出入口：走到旁边就进 */
    int retry;             /* 镇民挪了窝，重新找路的次数 */

    /* 触摸 */
    uint8_t was_down, holding;
    int16_t down_x, down_y, cur_x, cur_y;
    uint32_t down_ms;

    int cam_x, cam_y;
    int mark_x, mark_y;
    uint32_t mark_ms;
    uint32_t fade_ms;      /* 非 0：正在黑屏过场 */
    int fade_back;         /* 过场里退回上一格 */
    const char *after_fade;/* 过场完了说一句（旁白） */
    int fade_newday;       /* 这次过场是一天结束 */
    uint32_t anim_ms;

    int minute;            /* 一天里的第几分钟 */
    int day;               /* 第几天，从 0 数 */
    uint8_t talks[32];     /* 今天跟每个镇民说过几回，按 DF_FOLK 的顺序 */
    uint8_t days_seen[32]; /* 每个镇民的 days 说到第几段了 */
    int sleep_after;       /* 对话框关了就睡觉 */
    int bed_after;         /* 床边的话说完了，晚上就睡 */
    int busy;              /* 上一帧对话框、选项框、剧情还开着 */
    int folk_menu;         /* 正在问「随便聊聊 / 有正事找你」的镇民，-1 没有 */
    int pending_portal;    /* 踩到的格子先跑了剧情，跑完还站在这儿就进这个口，-1 没有 */
    int pending_fight;     /* 驯龙客喊完话就开打：DF_TR_*，-1 没有 */
    int fight_from;        /* 这场是谁开的：0 剧情 1 驯龙客 2 草丛 */
    int fight_who;         /* 跟哪位驯龙客打（DF_TRAINERS 下标），野生的 -1 */
    int fight_no_lose;
    int bubble_icon;       /* 鸭子头上的表情，-1 没有 */
    uint32_t bubble_ms;
    const df_map *next_map;/* 过场中间要换的图 */
    pt next_at;
    int next_dir;
    uint32_t minute_acc;

    struct { int16_t x, y, vx, vy, life; } leaf[16]; /* 飘叶，坐标乘 16 */
    uint32_t leaf_acc;
    const char *goal_shown; /* 上回亮出来的目标 */
    uint32_t goal_ms;       /* 目标条还亮多久 */
    int intro_pending;      /* 新开局：第一帧跑开场 */
    uint32_t place_ms;      /* 进图时地名牌还亮多久 */
    uint32_t recap_ms;      /* 读档后「上回说到」还亮多久 */
    int cine;               /* 开场电影第几个镜头（从 1 数），0 没在放 */
    int save_dirty;         /* 换了图、过了一天：手头没事时存一下档 */
    uint32_t saved_ms;      /* 「已存档」还亮多久 */
    uint32_t cine_ms;       /* 这个镜头放了多久 */
} S;

static uint32_t rng = 0x2545F491;
static uint32_t rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}
static int rnd_range(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }

static void log_null(const char *m) { (void)m; }
static const df_platform *PF;

/* ---------- 地图格子 ---------- */

static char tile(int x, int y) { return M->rows[y * (M->w + 1) + x]; }

static int solid(int x, int y)
{
    if (x < 0 || y < 0 || x >= M->w || y >= M->h) return 1;
    return M->solid[y * M->w + x];
}

/* 镇民不踩菜地 */
static int solid_npc(int x, int y)
{
    return solid(x, y) || tile(x, y) == '%';
}

/* 这格有没有镇民（站着的，或正走过去的） */
static int actor_at(int x, int y, int skip)
{
    for (int i = 0; i < NA; i++) {
        if (i == skip || !A[i].present) continue;
        if (A[i].at.x == x && A[i].at.y == y) return i;
        if (A[i].moving && A[i].px / TS == x && A[i].py / TS == y) return i;
        if (A[i].moving && (A[i].px + TS - 1) / TS == x && (A[i].py + TS - 1) / TS == y) return i;
    }
    return -1;
}

static int player_on(int x, int y)
{
    if (S.at.x == x && S.at.y == y) return 1;
    if (S.px / TS == x && S.py / TS == y) return 1;
    return (S.px + TS - 1) / TS == x && (S.py + TS - 1) / TS == y;
}

static int blocked(int x, int y)
{
    return solid(x, y) || actor_at(x, y, -1) >= 0;
}

static int portal_at(int x, int y)
{
    for (int i = 0; i < M->nportals; i++)
        if (M->portals[i].x == x && M->portals[i].y == y) return i;
    return -1;
}

static int dir_to(pt a, pt b)
{
    int dx = b.x - a.x, dy = b.y - a.y;
    if (abs(dx) >= abs(dy) && dx) return dx < 0 ? DIR_LEFT : DIR_RIGHT;
    return dy < 0 ? DIR_UP : DIR_DOWN;
}

static int adjacent(pt a, pt b) { return abs(a.x - b.x) + abs(a.y - b.y) == 1; }

/* 柜台、吧台（室内图里挡路的桌子格） */
static int counter(int x, int y)
{
    if (x < 0 || y < 0 || x >= M->w || y >= M->h || !M->interior) return 0;
    char c = tile(x, y);
    return c == 't' || c == 'v' || c == 'y';
}

/* 能跟 b 说上话：挨着，或者隔着一格柜台 */
static int in_reach(pt a, pt b)
{
    if (adjacent(a, b)) return 1;
    if (a.x == b.x && abs(a.y - b.y) == 2) return counter(a.x, (a.y + b.y) / 2);
    if (a.y == b.y && abs(a.x - b.x) == 2) return counter((a.x + b.x) / 2, a.y);
    return 0;
}

/* ---------- 寻路 ---------- */

/* 四方向 BFS。mode 0 玩家（镇民也挡路），1 镇民（只看地形，终点挡着也算到）。
 * near >= 0 时走到这个镇民旁边任意一格；-2 时走到 S.goal 旁边（或就在上面）。结果写进 out，返回步数，找不到返回 -1。 */
static int bfs(pt start, pt to, int near, int mode, pt *out, int cap)
{
    static int16_t prev[MAXW * MAXH];
    static pt q[MAXW * MAXH];
    int W = M->w;
    for (int i = 0; i < W * M->h; i++) prev[i] = -1;
    int head = 0, tail = 0, hit = -1;
    q[tail++] = start;
    prev[start.y * W + start.x] = (int16_t)(start.y * W + start.x);
    while (head < tail) {
        pt c = q[head++];
        if (near >= 0 ? in_reach(c, A[near].at) : near == -2 ? adjacent(c, S.goal) || (c.x == S.goal.x && c.y == S.goal.y)
                                                  : (c.x == to.x && c.y == to.y)) {
            hit = c.y * W + c.x;
            break;
        }
        for (int k = 0; k < 4; k++) {
            int nx = c.x + DX[k], ny = c.y + DY[k];
            if (nx < 0 || ny < 0 || nx >= W || ny >= M->h || prev[ny * W + nx] >= 0) continue;
            int goal = near < 0 && nx == to.x && ny == to.y;
            if (mode == 0 ? blocked(nx, ny) : (solid_npc(nx, ny) && !goal)) continue;
            prev[ny * W + nx] = (int16_t)(c.y * W + c.x);
            q[tail++] = (pt){(int16_t)nx, (int16_t)ny};
        }
    }
    if (hit < 0) return -1;
    int n = 0;
    for (int cur = hit; cur != start.y * W + start.x; cur = prev[cur]) n++;
    if (n > cap) return -1;
    int i = n;
    for (int cur = hit; cur != start.y * W + start.x; cur = prev[cur])
        out[--i] = (pt){(int16_t)(cur % W), (int16_t)(cur / W)};
    return n;
}

static int player_path(pt to, int near)
{
    int n = bfs(S.at, to, near, 0, S.path, MAXW * MAXH);
    if (n < 0) return 0;
    S.plen = n;
    S.pidx = 0;
    return 1;
}

/* ---------- 镇民 ---------- */

static int sched_index(void)
{
    int i = S.minute / 60 - DF_SCHED_H0;
    return i < 0 ? 0 : i >= DF_SCHED_N ? DF_SCHED_N - 1 : i;
}

static int npc_route(actor *a, pt to)
{
    int n = bfs(a->at, to, -1, 1, a->path, NPC_PATH);
    a->plen = n < 0 ? 0 : n;
    a->pidx = 0;
    return n >= 0;
}

/* 离 (x,y) 最近、通往 map 的出入口；map 为 NULL 时任意一个 */
static int nearest_portal(int x, int y, const char *map)
{
    int best = -1, bd = 1 << 30;
    for (int i = 0; i < M->nportals; i++) {
        const df_portal *p = &M->portals[i];
        if (map && strcmp(p->to, map)) continue;
        int d = abs(p->x - x) + abs(p->y - y);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static void npc_place(actor *a, int x, int y, int dir)
{
    a->at = (pt){(int16_t)x, (int16_t)y};
    a->px = x * TS;
    a->py = y * TS;
    a->dir = (uint8_t)dir;
    a->moving = 0;
    a->plen = a->pidx = 0;
    a->turn_ms = 0;
    a->glance = 0;
}

/* 钟点到了，照表安排。initial 是开局：直接放到位，不走过去。返回 0 表示这回办不成，下一帧再试 */
static int npc_apply(int i, int idx, int initial)
{
    actor *a = &A[i];
    const df_sched *e = &M->npcs[i].plan[idx];
    if (!e->away) {
        a->anchor = (pt){e->x, e->y};
        a->anchor_dir = e->dir;
        a->leaving = 0;
        if (initial) {
            npc_place(a, e->x, e->y, e->dir);
            a->present = 1;
        } else if (!a->present) {
            /* 从出入口走进来：从上一格出门去的那张图回来，没有就挑离站点最近的口 */
            const char *from = a->applied >= 0 ? M->npcs[i].plan[a->applied].away : NULL;
            int p = nearest_portal(e->x, e->y, from);
            if (p < 0) p = nearest_portal(e->x, e->y, NULL);
            if (p < 0) return 1;
            const df_portal *pp = &M->portals[p];
            if (player_on(pp->x, pp->y) || actor_at(pp->x, pp->y, i) >= 0) return 0;
            npc_place(a, pp->x, pp->y, dir_to((pt){pp->x, pp->y}, a->anchor));
            a->present = 1;
            npc_route(a, a->anchor);
        } else {
            npc_route(a, a->anchor);
        }
    } else if (initial) {
        a->present = 0;
    } else if (a->present) {
        int p = nearest_portal(a->at.x, a->at.y, e->away);
        if (p < 0) p = nearest_portal(a->at.x, a->at.y, NULL);
        if (p < 0 || !npc_route(a, (pt){M->portals[p].x, M->portals[p].y})) a->present = 0;
        else a->leaving = 1;
    }
    return 1;
}

static void npc_bubble(actor *a, int icon, uint32_t ms)
{
    a->bubble_icon = icon;
    a->bubble_ms = ms;
}

/* 照路往下走一格。前面有人、或者玩家贴着站，就不走，返回 0 */
static int npc_step(int i)
{
    actor *a = &A[i];
    if (a->pidx >= a->plen) return 0;
    if (!a->leaving && in_reach(S.at, a->at) && !S.moving) return 0; /* 停下来看玩家 */
    pt n = a->path[a->pidx];
    if (player_on(n.x, n.y) || actor_at(n.x, n.y, i) >= 0) return 0;
    a->pidx++;
    a->dir = (uint8_t)dir_to(a->at, n);
    a->at = n;
    a->moving = 1;
    a->turn_ms = 0;
    return 1;
}

/* 一段路走完：走回自己的站点就朝钟点表里的方向站好 */
static void npc_arrived(int i)
{
    actor *a = &A[i];
    if (a->pidx < a->plen || a->leaving) return;
    if (a->at.x == a->anchor.x && a->at.y == a->anchor.y) a->dir = a->anchor_dir;
    if (a->wander_ms < 1500) a->wander_ms = rnd_range(1500, 4500);
}

/* 随便挑个面前不是墙的方向 */
static int npc_open_dir(const actor *a)
{
    int d0 = (int)(rnd() % 4);
    for (int k = 0; k < 4; k++) {
        int d = (d0 + k) % 4;
        if (!solid_npc(a->at.x + DX[d], a->at.y + DY[d])) return d;
    }
    return a->dir;
}

static void npc_update(int i, uint32_t dt)
{
    actor *a = &A[i];
    if (a->hidden) { a->present = 0; return; }
    int idx = sched_index();
    if (a->applied != idx && npc_apply(i, idx, 0)) a->applied = idx;
    if (!a->present) return;

    /* 头上的小表情 */
    if (a->bubble_icon >= 0) {
        if (a->bubble_ms > dt) a->bubble_ms -= dt;
        else a->bubble_icon = -1;
    } else if (M->npcs[i].patrol > 0 && (a->bubble_cd -= (int32_t)dt) <= 0) {
        a->bubble_cd = rnd_range(4300, 9700);
        static const int IDLE_ICONS[3] = {ICON_NOTE, ICON_DOTS, ICON_HEART};
        npc_bubble(a, IDLE_ICONS[rnd() % 3], 1400);
    }

    if (a->moving) {
        a->walk_ms += dt;
        a->move_acc += dt * a->spd;
        int budget = (int)(a->move_acc / 1000);
        a->move_acc %= 1000;
        while (budget > 0) {
            int tx = a->at.x * TS, ty = a->at.y * TS;
            if (a->px == tx && a->py == ty) {
                /* 到格子了：路还没走完就接着走下一格，不停下（停一帧会露出站姿，看着一顿一顿） */
                if (npc_step(i)) continue;
                break;
            }
            if (tx < a->px) a->px--;
            else if (tx > a->px) a->px++;
            else if (ty < a->py) a->py--;
            else a->py++;
            budget--;
        }
        if (a->px == a->at.x * TS && a->py == a->at.y * TS && !npc_step(i)) {
            a->moving = 0;
            npc_arrived(i);
        }
        return;
    }
    if (a->leaving && a->pidx >= a->plen) {
        a->present = 0; /* 进了出入口 */
        a->leaving = 0;
        return;
    }
    if (a->hold_ms > 0) {
        a->hold_ms -= (int32_t)dt;
        return;
    }
    /* 玩家贴着站（或隔着柜台），就停下来看着玩家 */
    if (in_reach(S.at, a->at) && !S.moving) {
        a->dir = (uint8_t)dir_to(a->at, S.at);
        return;
    }
    if (a->turn_ms > 0) { /* 已经转过身了，站一下再走 */
        if ((a->turn_ms -= (int32_t)dt) <= 0) npc_step(i);
        return;
    }
    if (a->pidx < a->plen) {
        if (!npc_step(i)) a->hold_ms = 500; /* 让一让，等会儿再走 */
        return;
    }
    /* 玩家走到两格以内，扭头看一眼；走开了过一会儿再转回去。驯龙客不扭头（转身会改他看守的方向） */
    int trainer = M->npcs[i].trainer != NULL;
    int dx = abs(S.at.x - a->at.x), dy = abs(S.at.y - a->at.y);
    if (!trainer && dx + dy <= 2 && !story_active()) {
        a->dir = (uint8_t)dir_to(a->at, S.at);
        a->glance = 1;
        return;
    }
    if (a->glance) {
        a->glance = 0;
        if (a->wander_ms < 900) a->wander_ms = rnd_range(900, 1600);
    }
    if ((a->wander_ms -= (int32_t)dt) > 0) return;
    int patrol = M->npcs[i].patrol;
    a->wander_ms = rnd_range(1800, 5200);
    if (trainer && patrol <= 0) return;
    /* 身边挨着另一个站着的镇民：有时转过去跟他说两句 */
    for (int j = 0; j < NA; j++) {
        actor *b = &A[j];
        if (j == i || !b->present || b->moving || !adjacent(a->at, b->at) || rnd() % 2) continue;
        a->dir = (uint8_t)dir_to(a->at, b->at);
        if (a->bubble_icon < 0 && rnd() % 3 == 0) npc_bubble(a, ICON_DOTS, 1200);
        return;
    }
    if (patrol <= 0 || rnd() % 3 == 0) {
        /* 不走动：左右看看，或者转回原来的方向。不脸朝墙 */
        int d = rnd() % 3 ? npc_open_dir(a) : a->anchor_dir;
        if (patrol <= 0 && d != a->anchor_dir) a->wander_ms = rnd_range(1200, 2600); /* 看一会儿就转回来 */
        a->dir = (uint8_t)d;
        return;
    }
    /* 在站点附近挑一格走过去（可能好几格），先转身站一下再迈步 */
    for (int tries = 0; tries < 8; tries++) {
        int nx = a->anchor.x + rnd_range(-patrol, patrol), ny = a->anchor.y + rnd_range(-patrol, patrol);
        if ((nx == a->at.x && ny == a->at.y) || nx < 1 || ny < 1 || nx >= M->w - 1 || ny >= M->h - 1) continue;
        if (solid_npc(nx, ny) || portal_at(nx, ny) >= 0 || player_on(nx, ny) || actor_at(nx, ny, i) >= 0) continue;
        if (!npc_route(a, (pt){(int16_t)nx, (int16_t)ny})) continue;
        if (a->plen > patrol * 2 + 2) { a->plen = a->pidx = 0; continue; }
        int nd = dir_to(a->at, a->path[0]);
        a->turn_ms = nd == a->dir ? 1 : rnd_range(180, 380);
        a->dir = (uint8_t)nd;
        return;
    }
}

/* ---------- 玩家 ---------- */

static void place(int x, int y, int dir)
{
    S.at = S.from = (pt){(int16_t)x, (int16_t)y};
    S.px = x * TS;
    S.py = y * TS;
    S.dir = dir;
    S.plen = S.pidx = 0;
    S.talk = -1;
    S.sign = NULL;
    S.goal_portal = -1;
}

/* 全部地图 */
static const df_map *const MAPS[] = {
    &MAP_ROUTE1, &MAP_B1, &MAP_TOWER, &MAP_BACKHILL, &MAP_MINE1, &MAP_WESTWOOD, &MAP_REEDLAKE,
    &MAP_WILD1, &MAP_GYM1, &MAP_ROUTE2, &MAP_GYM2, &MAP_HK_STREET, &MAP_HK_BEACH, &MAP_HK_HALL, &MAP_HK_GYM,
    &MAP_SZ_STREET, &MAP_SZ_MARKET, &MAP_SZ_MOLD, &MAP_SZ_LAB, &MAP_SZ_HALL,
};

static const df_map *find_map(const char *id)
{
    for (unsigned i = 0; i < sizeof MAPS / sizeof MAPS[0]; i++)
        if (!strcmp(MAPS[i]->id, id)) return MAPS[i];
    return NULL;
}

/* 换图：镇民按这张图的钟点表重新站好，鸭子放到 (x,y) */
static void enter_map(const df_map *m, int x, int y, int dir)
{
    M = m;
    S.save_dirty = 1;
    NA = M->nnpcs < MAX_NPC ? M->nnpcs : MAX_NPC;
    memset(A, 0, sizeof A);
    for (int i = 0; i < NA; i++) {
        A[i].hidden = (uint8_t)game_flag_named(M->npcs[i].hide);
        A[i].wander_ms = 300 + (M->npcs[i].id[0] * 29) % 70 * 16;
        A[i].bubble_cd = 700 + (M->npcs[i].id[0] * 41) % 110 * 16;
        A[i].bubble_icon = -1;
        A[i].applied = -1;
        A[i].spd = (uint16_t)(NPC_PX_PER_S * (90 + (M->npcs[i].id[0] * 7 + M->npcs[i].id[1] * 13) % 23) / 100);
    }
    place(x, y, dir);
    S.pending_portal = -1;
    S.mark_x = -1;
    S.holding = 0;
    memset(S.leaf, 0, sizeof S.leaf);
    for (int i = 0; i < NA; i++) {
        npc_apply(i, sched_index(), 1);
        A[i].applied = sched_index();
    }
    S.place_ms = 2600;
    char buf[64];
    snprintf(buf, sizeof buf, "enter %s", M->id);
    PF->log(buf);
}

static void start_day(void)
{
    S.save_dirty = 1;
    S.minute = CLOCK_START;
    memset(S.talks, 0, sizeof S.talks);
    S.minute_acc = 0;
    for (int i = 0; i < NA; i++) {
        A[i].applied = -1;
        A[i].leaving = 0;
        A[i].hold_ms = 0;
        A[i].bubble_icon = -1;
        npc_apply(i, sched_index(), 1);
        A[i].applied = sched_index();
    }
}

static void start_fight(int wild, int who, int level, int gym, int no_lose, int from);
static void goal_update(uint32_t dt);
static int has_badge(int b) { return (G.badges >> b) & 1; }
static void cine_shot(int i);

/* ---------- 剧情要外面做的事 ---------- */

static void host_warp(const char *map, int x, int y, int dir)
{
    const df_map *m = find_map(map);
    if (!m) return;
    S.next_map = m;
    S.next_at = (pt){(int16_t)x, (int16_t)y};
    S.next_dir = dir;
    S.fade_ms = 1;
}

static void host_walk(int dir)
{
    int x = S.at.x + DX[dir], y = S.at.y + DY[dir];
    if (!blocked(x, y)) place(x, y, S.dir);
}

static void host_emote(const char *who, int icon)
{
    if (!who) { S.bubble_icon = icon; S.bubble_ms = 1400; return; }
    for (int i = 0; i < NA; i++)
        if (A[i].present && !strcmp(M->npcs[i].id, who)) { A[i].bubble_icon = icon; A[i].bubble_ms = 1400; }
}

static void host_battle(int wild, int who, int level, int gym, int no_lose)
{
    start_fight(wild, who, level, gym, no_lose, 0);
}

static const df_story_host HOST = {host_warp, host_walk, host_emote, host_battle};

/* 标记位变了：该出现的人出现，该走的人走 */
static void refresh_hidden(void)
{
    for (int i = 0; i < NA; i++) {
        int h = game_flag_named(M->npcs[i].hide);
        if (h == A[i].hidden) continue;
        A[i].hidden = (uint8_t)h;
        if (!h) { npc_apply(i, sched_index(), 1); A[i].applied = sched_index(); }
    }
}

/* 新开一局：车站月台前，先放开场电影 */
static void new_game(void)
{
    game_new();
    memset(S.days_seen, 0, sizeof S.days_seen);
    S.day = 0;
    enter_map(&MAP_ROUTE1, 6, 9, DIR_DOWN); /* 车站月台前 */
    start_day();
    S.save_dirty = 0; /* 开场电影放完、剧情跑完再存 */
    cine_shot(1); /* 先放开场电影，放完再跑下火车的开场 */
}

static void set_clock(int minute)
{
    S.minute = minute < CLOCK_START ? CLOCK_START : minute;
    for (int i = 0; i < NA; i++) {
        npc_apply(i, sched_index(), 1);
        A[i].applied = sched_index();
    }
}

/* 读档接着玩：回到存档时站的地方和钟点 */
static void continue_game(void)
{
    df_place p;
    if (!save_read(&p)) { new_game(); return; }
    p.map[sizeof p.map - 1] = 0;
    const df_map *m = find_map(p.map);
    if (!m) { m = &MAP_ROUTE1; p.x = 6; p.y = 9; }
    S.day = p.day;
    enter_map(m, p.x, p.y, p.dir);
    start_day();
    memcpy(S.talks, p.talks, sizeof S.talks);
    memcpy(S.days_seen, p.days_seen, sizeof S.days_seen);
    set_clock(p.minute);
    S.save_dirty = 0;
    S.recap_ms = 4500;
}

/* 存一下：只在手头没事的时候（剧情、对话、对战、过场都没开） */
static void autosave(void)
{
    if (!S.save_dirty || S.cine || S.fade_ms || story_active() || dlg_active() || menu_active() || bs_active() || reward_active()) return;
    S.save_dirty = 0;
    df_place p;
    memset(&p, 0, sizeof p);
    strncpy(p.map, M->id, sizeof p.map - 1);
    p.x = (int16_t)S.at.x;
    p.y = (int16_t)S.at.y;
    p.dir = (uint8_t)S.dir;
    p.minute = S.minute;
    p.day = S.day;
    memcpy(p.talks, S.talks, sizeof p.talks);
    memcpy(p.days_seen, S.days_seen, sizeof p.days_seen);
    if (save_write(&p)) S.saved_ms = 1500;
}

/* 调试、测试直接开局：跳过标题页 */
static void title_skip(void)
{
    if (!title_active()) return;
    title_close();
    new_game();
}

/* 串口上报一行现状：在哪张图哪一格、开着什么界面。远程看板子卡在哪用 */
void df_debug_status(char *buf, int n)
{
    if (title_active()) { snprintf(buf, (size_t)n, "title"); return; }
    snprintf(buf, (size_t)n, "map=%s at=%d,%d dir=%d ui=%s%s%s%s%s%s%s%s%s walk=%d/%d hold=%d party=%d intro=%d starter=%d",
             M ? M->id : "-", S.at.x, S.at.y, S.dir,
             S.cine ? "cine," : "", S.fade_ms ? "fade," : "", story_active() ? "story," : "", dlg_active() ? "dlg," : "",
             menu_active() ? "menu," : "", bs_active() ? "battle," : reward_active() ? "reward," : "", mv_active() ? "mapview," : "", dex_active() ? "dex," : "",
             S.intro_pending ? "intro_pending," : "",
             S.pidx, S.plen, S.holding, G.nparty, game_flag_named("intro_done"), game_flag_named("got_starter"));
}

void df_init(const df_platform *pf)
{
    static const df_platform none = {log_null, NULL, NULL, NULL};
    PF = pf ? pf : &none;
    memset(&S, 0, sizeof S);
    S.minute = CLOCK_START;
    S.folk_menu = S.pending_portal = S.pending_fight = -1;
    S.bubble_icon = -1;
    game_new();
    story_bind(&HOST);
    save_bind(PF);
    PF->log(vox_init(PF) ? "对战 3D 恐龙：开" : "对战 3D 恐龙：关（平台没给大块内存，画 2D 图）");
    df_place p;
    static char line[64];
    if (save_peek(&p)) {
        p.map[sizeof p.map - 1] = 0;
        const df_map *m = find_map(p.map);
        char nm[40] = "";
        if (m) { /* 地名只写「 · 」前面那截 */
            const char *d = strstr(m->name, " · ");
            int n = d ? (int)(d - m->name) : (int)strlen(m->name);
            if (n > (int)sizeof nm - 1) n = (int)sizeof nm - 1;
            memcpy(nm, m->name, (size_t)n);
            nm[n] = 0;
        }
        snprintf(line, sizeof line, "第 %d 天 · %s", (int)p.day + 1, nm);
        title_start(line);
    } else
        title_start(NULL);
}

void df_debug_set_clock(int minute_of_day)
{
    title_skip();
    set_clock(minute_of_day);
}

int df_debug_map_count(void) { return (int)(sizeof MAPS / sizeof MAPS[0]); }
const char *df_debug_map_at(int i, int *x, int *y)
{
    const df_map *m = MAPS[i];
    *x = m->nportals ? m->portals[0].x : m->w / 2;
    *y = m->nportals ? m->portals[0].y : m->h / 2;
    return m->id;
}

/* 检查每张图：镇民每个钟点站的格子是不是墙、是不是堵在出入口上；
 * 从别的图进来的落脚点出发，这张图的出入口和能点的东西走不走得到 */
void df_debug_check_maps(void (*out)(const char *))
{
    title_skip();
    char buf[160];
    static uint8_t seen[64 * 64];
    const df_map *keep = M;
    for (unsigned mi = 0; mi < sizeof MAPS / sizeof MAPS[0]; mi++) {
        M = MAPS[mi];
        for (int i = 0; i < M->nnpcs; i++)
            for (int h = 0; h < DF_SCHED_N; h++) {
                const df_sched *p = &M->npcs[i].plan[h];
                if (p->away) continue;
                if (solid_npc(p->x, p->y)) {
                    snprintf(buf, sizeof buf, "%s: %s %d点站在墙里 (%d,%d) 字符'%c'", M->id, M->npcs[i].id, DF_SCHED_H0 + h, p->x, p->y, tile(p->x, p->y));
                    out(buf);
                    break;
                }
                if (portal_at(p->x, p->y) >= 0) {
                    snprintf(buf, sizeof buf, "%s: %s %d点堵在出入口 (%d,%d)", M->id, M->npcs[i].id, DF_SCHED_H0 + h, p->x, p->y);
                    out(buf);
                    break;
                }
            }
        /* 两个镇民同一个钟点站同一格 */
        for (int i = 0; i < M->nnpcs; i++)
            for (int j = i + 1; j < M->nnpcs; j++)
                for (int h = 0; h < DF_SCHED_N; h++) {
                    const df_sched *a = &M->npcs[i].plan[h], *b = &M->npcs[j].plan[h];
                    if (a->away || b->away || a->x != b->x || a->y != b->y) continue;
                    snprintf(buf, sizeof buf, "%s: %s 和 %s %d点挤在同一格 (%d,%d)", M->id, M->npcs[i].id, M->npcs[j].id, DF_SCHED_H0 + h, a->x, a->y);
                    out(buf);
                    break;
                }
        /* 落脚点：别的图出入口通到这张图的 (tx,ty) */
        memset(seen, 0, sizeof seen);
        static int16_t qx[64 * 64], qy[64 * 64];
        int qh = 0, qt = 0;
        for (unsigned mj = 0; mj < sizeof MAPS / sizeof MAPS[0]; mj++)
            for (int k = 0; k < MAPS[mj]->nportals; k++) {
                const df_portal *pp = &MAPS[mj]->portals[k];
                if (strcmp(pp->to, M->id)) continue;
                if (solid(pp->tx, pp->ty)) {
                    snprintf(buf, sizeof buf, "%s: 从 %s 进来落在墙里 (%d,%d)", M->id, MAPS[mj]->id, pp->tx, pp->ty);
                    out(buf);
                    continue;
                }
                if (!seen[pp->ty * 64 + pp->tx]) { seen[pp->ty * 64 + pp->tx] = 1; qx[qt] = pp->tx; qy[qt++] = pp->ty; }
            }
        if (!qt) { snprintf(buf, sizeof buf, "%s: 没有别的图通到这里", M->id); out(buf); continue; }
        while (qh < qt) {
            int x = qx[qh], y = qy[qh++];
            if (portal_at(x, y) >= 0 && qh > 1) continue; /* 踩上出入口就走了，不往后连 */
            for (int d = 0; d < 4; d++) {
                int nx = x + DX[d], ny = y + DY[d];
                if (solid(nx, ny) || seen[ny * 64 + nx]) continue;
                seen[ny * 64 + nx] = 1;
                qx[qt] = (int16_t)nx; qy[qt++] = (int16_t)ny;
            }
        }
        for (int k = 0; k < M->nportals; k++)
            if (!seen[M->portals[k].y * 64 + M->portals[k].x]) {
                snprintf(buf, sizeof buf, "%s: 出入口 (%d,%d)→%s 走不到", M->id, M->portals[k].x, M->portals[k].y, M->portals[k].to);
                out(buf);
            }
        for (int k = 0; k < DF_NOBJS; k++) {
            const df_obj *o = &DF_OBJS[k];
            if (strcmp(o->map, M->id)) continue;
            int ok = seen[o->y * 64 + o->x];
            for (int d = 0; d < 4 && !ok; d++) {
                int nx = o->x + DX[d], ny = o->y + DY[d];
                if (nx >= 0 && ny >= 0 && nx < 64 && ny < 64) ok = seen[ny * 64 + nx];
            }
            if (!ok) { snprintf(buf, sizeof buf, "%s: 能点的东西 (%d,%d) 走不到跟前", M->id, o->x, o->y); out(buf); }
        }
    }
    M = keep;
}

/* 测试用：把主线进度拨到第 n 步（按标记位和星章的先后，0 是刚下火车；跟 stage() 不是一一对应） */
void df_debug_stage(int n)
{
    title_skip();
    static const int8_t FL[] = {DF_FLAG_INTRO_DONE, DF_FLAG_GOT_STARTER, DF_FLAG_GOT_RETRO, -1, -1, DF_FLAG_OD_DONE, -1, DF_FLAG_TRIP_RIFT, -1, -1, DF_FLAG_CH3_DONE};
    static const int8_t BD[] = {-1, -1, -1, DF_BADGE_NET, DF_BADGE_SHORT, -1, DF_BADGE_SIGNAL, -1, DF_BADGE_MOLD, DF_BADGE_REL, -1};
    for (int i = 0; i < n && i < (int)sizeof FL; i++) {
        if (FL[i] >= 0) game_set(FL[i]);
        if (BD[i] >= 0) G.badges |= (uint8_t)(1u << BD[i]);
    }
}

void df_debug_warp(const char *map, int x, int y)
{
    title_skip();
    const df_map *m = find_map(map);
    if (m) enter_map(m, x, y, DIR_DOWN);
    S.intro_pending = 0; /* 测试直接跳图，不跑开场 */
    S.cine = 0;
}

static void start_fight(int wild, int who, int level, int gym, int no_lose, int from);
void df_debug_party(int lv)
{
    title_skip();
    static const uint8_t SP[3] = {DF_SP_PARASAUR, 1, 2};
    G.nparty = 0;
    for (int i = 0; i < 3; i++) game_add_dino(SP[i], lv);
    G.bag[DF_ITEM_COFFEE] = 3;
    G.bag[DF_ITEM_RETRO] = 5;
}

void df_debug_fight(int wild, int who, int level)
{
    title_skip();
    if (!G.nparty) game_add_dino(DF_SP_PARASAUR, 8);
    start_fight(wild, who, level, 0, 0, 2);
}

/* 屏幕坐标 → 世界格子 */
static pt screen_tile(int sx, int sy)
{
    int wx = sx + S.cam_x, wy = sy + S.cam_y; /* 小图居中时镜头是负的，往下取整 */
    return (pt){(int16_t)(wx >= 0 ? wx / TS : -1), (int16_t)(wy >= 0 ? wy / TS : -1)};
}

/* 点到哪个镇民：身子 16×32，脚底那格往上一格都算 */
static int npc_hit(int sx, int sy)
{
    int wx = sx + S.cam_x, wy = sy + S.cam_y;
    for (int i = 0; i < NA; i++) {
        if (!A[i].present) continue;
        int x = A[i].px, y = A[i].py;
        if (wx >= x - 2 && wx < x + TS + 2 && wy >= y - TS && wy < y + TS) return i;
    }
    return -1;
}

static int folk_index(int n)
{
    for (int i = 0; i < DF_NFOLK && i < 32; i++)
        if (!strcmp(DF_FOLK[i].id, M->npcs[n].id)) return i;
    return -1;
}

/* 跟镇民说话，照原版 life.js 的 talkLife：
 * 今天头一回：还有没说过的 days 就说一段（几句连着），说完了就问好、再聊一句；
 * 之后再搭话：轮着闲聊，聊完了说句客套话。 */
static void life_talk(int fi)
{
    const df_folk *f = &DF_FOLK[fi];
    int k = S.talks[fi] < 255 ? S.talks[fi]++ : 255;
    if (k == 0 && S.days_seen[fi] < f->ndays) {
        const df_say *d = &f->days[S.days_seen[fi]++];
        for (int i = 0; i < d->n; i++) dlg_add(d->lines[i].who, d->lines[i].text);
    } else if (k == 0) {
        if (f->nhello) dlg_add(f->id, f->hello[S.day % f->nhello]);
        if (f->nchat) dlg_add(f->id, f->chat[S.day % f->nchat]);
    } else if (k < f->nchat) {
        dlg_add(f->id, f->chat[(S.day + k) % f->nchat]);
    } else if (f->nany) {
        dlg_add(f->id, f->any[k % f->nany]);
    }
}

static int trainer_idx(const char *id)
{
    if (!id) return -1;
    for (int t = 0; t < DF_NTRAINERS; t++)
        if (!strcmp(DF_TRAINERS[t].id, id)) return t;
    return -1;
}

/* 驯龙客喊一句，对话框关了就开打 */
static char shout[2][200];
static void challenge(int tr)
{
    const df_trainer *t = &DF_TRAINERS[tr];
    snprintf(shout[0], sizeof shout[0], "%s：%s", t->title, t->before ? t->before : "站住，来切磋一场！");
    dlg_add(NULL, shout[0]);
    S.pending_fight = tr;
    S.plen = S.pidx = 0;
    S.talk = -1;
    S.sign = NULL;
    S.goal_portal = -1;
}

/* 跟人说话，照原版 overworld.js 的 talkToActor：
 * 没打过的驯龙客先打；棉婶、阿拓有该先办的正经事先办；
 * 七位镇民有正经事的问一句「聊几句 / 正经事」，没有的照 life.js 聊天；其他人跑自己的脚本。 */
/* 镇民的说话脚本。出门在别的图上时这张图没登记，用她家那张图的（比如棉婶白天在镇上，脚本是 tower.mianshen） */
static int talk_pc(const df_npc *np)
{
    if (np->talk) return story_find(np->talk);
    for (int i = 0; i < DF_NENTRIES; i++) {
        const char *dot = strchr(DF_ENTRIES[i].key, '.');
        if (dot && !strcmp(dot + 1, np->id)) return DF_ENTRIES[i].pc;
    }
    return -1;
}

static void talk_now(int n)
{
    actor *a = &A[n];
    const df_npc *np = &M->npcs[n];
    S.dir = dir_to(S.at, a->at);
    a->dir = (uint8_t)dir_to(a->at, S.at);
    a->bubble_icon = -1;
    a->hold_ms = 1200; /* 说完再站一会儿 */
    S.talk = -1;
    int tr = trainer_idx(np->trainer);
    if (tr >= 0 && !game_beaten(tr)) { challenge(tr); return; }
    int fi = folk_index(n), pc = talk_pc(np);
    int must = (!strcmp(np->id, "mianshen") && (!game_flag(DF_FLAG_GOT_STARTER) || !game_flag(DF_FLAG_GOT_RETRO))) ||
               (!strcmp(np->id, "atuo") && game_flag(DF_FLAG_GOT_STARTER) && !game_flag(DF_FLAG_EGG_GIVEN));
    if (pc >= 0 && (must || fi < 0)) { story_run(pc); return; }
    if (pc >= 0) {
        static const char *const OPTS[2] = {"随便聊聊", "有正事找你"};
        menu_open(DF_FOLK[fi].name, OPTS, 2);
        S.folk_menu = n;
        return;
    }
    if (fi >= 0) { life_talk(fi); return; }
    if (tr >= 0) {
        const df_trainer *t = &DF_TRAINERS[tr];
        snprintf(shout[1], sizeof shout[1], "%s：%s", t->title, t->after ? t->after : "输给你了，这一手真叫人佩服！");
        dlg_add(NULL, shout[1]);
    }
}

static const df_obj *obj_in(const df_obj *t, int n, int x, int y)
{
    for (int i = 0; i < n; i++)
        if (t[i].x == x && t[i].y == y && !strcmp(t[i].map, M->id)) return &t[i];
    return NULL;
}
static const df_obj *sign_at(int x, int y) { return obj_in(DF_OBJS, DF_NOBJS, x, y); }

/* 看路牌、门廊、床……：跑它的脚本。床边的话说完，晚上就睡到第二天 */
static void read_sign(const df_obj *sg)
{
    pt p = {sg->x, sg->y};
    if (p.x != S.at.x || p.y != S.at.y) S.dir = dir_to(S.at, p);
    story_run(sg->pc);
    if (sg->bed) S.bed_after = 1;
    S.sign = NULL;
}

/* 点在房子上：换成这栋房子门口那排的门或门廊（离点的地方最近的那个） */
static int snap_house(pt *t)
{
    for (int i = 0; i < M->nhouses; i++) {
        const df_house *h = &M->houses[i];
        if (t->x < h->x || t->x >= h->x + h->w || t->y < h->y || t->y >= h->y + h->h) continue;
        int best = -1, bx = 0, by = 0;
        for (int y = h->y + h->h - 1; y <= h->y + h->h; y++)
            for (int x = h->x; x < h->x + h->w; x++) {
                if (portal_at(x, y) < 0 && !sign_at(x, y)) continue;
                int d = abs(x - t->x) + (y - (h->y + h->h - 1)) * 4; /* 门比门廊优先 */
                if (best < 0 || d < best) { best = d; bx = x; by = y; }
            }
        if (best < 0) return 0;
        t->x = (int16_t)bx;
        t->y = (int16_t)by;
        return 1;
    }
    return 0;
}

#define MAP_BTN_X (DF_W - MV_BTN_W - 2)
#define MAP_BTN_Y 19
#define DEX_BTN_Y (MAP_BTN_Y + MV_BTN_H + 3) /* 图鉴按钮在地图按钮底下 */
static void open_map(void);
static void on_tap(int sx, int sy)
{
    if (sx >= MAP_BTN_X - 2 && sy >= MAP_BTN_Y - 1 && sy < MAP_BTN_Y + MV_BTN_H + 1) { open_map(); return; } /* 钟底下的地图按钮 */
    if (sx >= MAP_BTN_X - 2 && sy >= DEX_BTN_Y - 1 && sy < DEX_BTN_Y + MV_BTN_H + 3) { dex_open(); return; } /* 再底下是图鉴 */
    if (sx >= DF_W - 44 && sy < 20) { S.goal_ms = 5000; return; } /* 点钟：再看一眼目标 */
    pt t = screen_tile(sx, sy);
    S.mark_x = t.x;
    S.mark_y = t.y;
    S.mark_ms = 0;
    S.retry = 0;
    S.talk = -1; /* 新点一下，之前要去的地方都不算了 */
    S.sign = NULL;
    S.goal_portal = -1;
    int n = npc_hit(sx, sy);
    if (n >= 0) {
        S.mark_x = -1;
        if (!A[n].leaving) A[n].hold_ms = 2500; /* 叫住了，等你过来 */
        if (in_reach(S.at, A[n].at) && !S.moving) {
            S.plen = S.pidx = 0;
            talk_now(n);
        } else if (player_path(t, n)) {
            S.talk = n;
        }
        return;
    }
    if (solid(t.x, t.y) && !sign_at(t.x, t.y) && portal_at(t.x, t.y) < 0) snap_house(&t);
    /* 点柜台，柜台后面有人：跟人说话 */
    if (counter(t.x, t.y)) {
        int who = actor_at(t.x, t.y - 1, -1);
        if (who >= 0 && !A[who].moving) {
            S.mark_x = -1;
            if (in_reach(S.at, A[who].at) && !S.moving) { S.plen = S.pidx = 0; talk_now(who); }
            else if (player_path(t, who)) S.talk = who;
            return;
        }
    }
    const df_obj *sg = sign_at(t.x, t.y);
    int pi = portal_at(t.x, t.y);
    if (sg && pi < 0) { /* 走到旁边去看 */
        S.mark_x = -1;
        S.goal = t;
        if ((adjacent(S.at, t) || (S.at.x == t.x && S.at.y == t.y)) && !S.moving) {
            S.plen = S.pidx = 0;
            read_sign(sg);
        } else if (player_path(t, -2)) {
            S.sign = sg;
        }
        return;
    }
    if (pi >= 0 && solid(t.x, t.y)) { /* 门在挡路的格子上：走到旁边就进 */
        S.goal = t;
        if (adjacent(S.at, t) && !S.moving) { S.plen = S.pidx = 0; S.dir = dir_to(S.at, t); S.goal_portal = pi; }
        else if (player_path(t, -2)) S.goal_portal = pi;
        return;
    }
    S.dest = t;
    if (blocked(t.x, t.y) || !player_path(t, -1)) S.plen = S.pidx = 0;
}

static void read_touch(uint32_t dt, const df_touch *t)
{
    int down = t && t->down;
    if (down && !S.was_down) {
        S.down_x = S.cur_x = t->x;
        S.down_y = S.cur_y = t->y;
        S.down_ms = 0;
        S.holding = 0;
    } else if (down) {
        S.cur_x = t->x;
        S.cur_y = t->y;
        S.down_ms += dt;
        if (!S.holding && (S.down_ms >= HOLD_MS || abs(S.cur_x - S.down_x) + abs(S.cur_y - S.down_y) > HOLD_MOVE)) {
            S.holding = 1;
            S.plen = S.pidx = 0; /* 按住就不按刚才的路线走了 */
            S.talk = -1;
            S.sign = NULL;
            S.goal_portal = -1;
            S.mark_x = -1;
        }
    } else if (S.was_down && !S.holding) {
        on_tap(S.down_x, S.down_y);
    }
    if (!down) S.holding = 0;
    S.was_down = (uint8_t)down;
}

/* 按住时：从鸭子朝手指方向，挑一格能走的 */
static int hold_next(pt *next)
{
    int dx = S.cur_x - (S.px - S.cam_x + TS / 2);
    int dy = S.cur_y - (S.py - S.cam_y + TS / 2 - 4);
    if (abs(dx) < 6 && abs(dy) < 6) return 0;
    int a = abs(dx) >= abs(dy) ? (dx < 0 ? DIR_LEFT : DIR_RIGHT) : (dy < 0 ? DIR_UP : DIR_DOWN);
    int b = abs(dx) >= abs(dy) ? (dy < 0 ? DIR_UP : DIR_DOWN) : (dx < 0 ? DIR_LEFT : DIR_RIGHT);
    int minor = abs(dx) >= abs(dy) ? abs(dy) : abs(dx);
    S.dir = a;
    if (!blocked(S.at.x + DX[a], S.at.y + DY[a])) { *next = (pt){(int16_t)(S.at.x + DX[a]), (int16_t)(S.at.y + DY[a])}; return 1; }
    /* 正前方挡住了，斜着按的话顺着另一个方向滑过去 */
    if (minor > 4 && !blocked(S.at.x + DX[b], S.at.y + DY[b])) {
        S.dir = b;
        *next = (pt){(int16_t)(S.at.x + DX[b]), (int16_t)(S.at.y + DY[b])};
        return 1;
    }
    return 0;
}

/* 进出入口。stepped：鸭子踩在口上（没搬的图要退回上一格） */
static void enter_portal(int pi, int stepped)
{
    const df_portal *p = &M->portals[pi];
    const df_map *to = find_map(p->to);
    if (to) {
        S.next_map = to;
        S.next_at = (pt){p->tx, p->ty};
        S.next_dir = p->dir;
        S.fade_ms = 1;
        S.plen = S.pidx = 0;
        S.talk = -1;
        S.sign = NULL;
        S.goal_portal = -1;
        return;
    }
    char buf[64];
    snprintf(buf, sizeof buf, "portal -> %s (not ported)", p->to);
    PF->log(buf);
    int edge = p->x == 0 || p->y == 0 || p->x == M->w - 1 || p->y == M->h - 1;
    S.after_fade = edge ? "再往前是荒野，路还没修通。先在镇上转转吧。" : "门从里面闩上了，敲了两下没人应。";
    S.fade_ms = 1; /* 黑一下 */
    S.fade_back = stepped;
    S.plen = S.pidx = 0;
    S.talk = -1;
    S.sign = NULL;
    S.goal_portal = -1;
}

/* ---------- 开战 ---------- */

static void start_fight(int wild, int who, int level, int gym, int no_lose, int from)
{
    df_fight f = {(uint8_t)wild, (uint8_t)who, (uint8_t)level, (uint8_t)gym, (uint8_t)no_lose, M->pal};
    S.plen = S.pidx = 0; /* 要去的地方都不算了 */
    S.talk = -1;
    S.sign = NULL;
    S.goal_portal = -1;
    S.mark_x = -1;
    S.holding = 0;
    S.fight_from = from;
    S.fight_who = wild ? -1 : who;
    S.fight_no_lose = no_lose;
    char buf[48];
    snprintf(buf, sizeof buf, "fight %s %d lv%d", wild ? "wild" : "trainer", who, level);
    PF->log(buf);
    bs_start(&f);
}

/* 打完了：输了回驿站歇一觉；赢了、套到了看看长没长形态。剧情开的仗再交回剧情。
 * 打赢驯龙客、套到恐龙先整屏亮个相（df_reward.h），擂主的后话、剧情接着的话都排在它后面 */
static void after_fight(void)
{
    int out = bs_outcome();
    char buf[48];
    snprintf(buf, sizeof buf, "fight done %d money %lu", out, (unsigned long)bs_money());
    PF->log(buf);
    if (out == DF_OUT_LOSE && !S.fight_no_lose) {
        game_heal();
        S.next_map = &MAP_TOWER; /* 驿站铺床旁 */
        S.next_at = (pt){34, 18};
        S.next_dir = DIR_UP;
        S.fade_ms = 1;
        S.after_fade = "伙伴们都累趴了……被人送回驿站睡了一觉，大家都缓过来了。";
    } else if (out == DF_OUT_LOSE) {
        game_heal();
        dlg_add(NULL, "这一仗没打赢。伙伴们喘口气，又缓过来了。");
    } else if (out == DF_OUT_WIN || out == DF_OUT_CAUGHT) {
        if (out == DF_OUT_WIN && S.fight_who >= 0) reward_win(DF_TRAINERS[S.fight_who].title, bs_money());
        if (bs_caught_sp() != DF_NONE) { /* 套到的那只刚加进队伍；队伍满了在牧场 */
            uint32_t uid = G.next_uid - 1;
            if (G.nparty && G.party[G.nparty - 1].uid == uid) reward_dino(&G.party[G.nparty - 1], 1, 0);
            else if (G.nbox && G.box[G.nbox - 1].uid == uid) reward_dino(&G.box[G.nbox - 1], 1, 1);
        }
        story_evolve_check();
    }
    if (S.fight_from == 0) story_battle_done(out);
    else if (S.fight_from == 1 && out == DF_OUT_WIN && S.pending_fight >= 0) {
        const df_trainer *t = &DF_TRAINERS[S.pending_fight];
        game_beat(S.pending_fight);
        if (t->after) {
            snprintf(shout[1], sizeof shout[1], "%s：%s", t->title, t->after);
            dlg_add(NULL, shout[1]);
        }
    }
    S.pending_fight = -1;
}

/* 驯龙客的视线：朝着的方向 sight 格内，没被墙挡住就看见了 */
static int sight_check(void)
{
    for (int i = 0; i < NA; i++) {
        actor *a = &A[i];
        int tr = trainer_idx(M->npcs[i].trainer);
        if (!a->present || a->moving || tr < 0 || game_beaten(tr)) continue;
        int sight = M->npcs[i].sight ? M->npcs[i].sight : 3;
        for (int d = 1; d <= sight; d++) {
            int x = a->at.x + DX[a->dir] * d, y = a->at.y + DY[a->dir] * d;
            if (solid(x, y)) break;
            if (x == S.at.x && y == S.at.y) {
                a->bubble_icon = ICON_ALERT;
                a->bubble_ms = 900;
                a->hold_ms = 3000;
                challenge(tr);
                return 1;
            }
        }
    }
    return 0;
}

/* 草丛里窜出野生恐龙：照原版 checkWildEncounter，按权重挑一种，等级在范围里随便 */
static int wild_check(void)
{
    char c = tile(S.at.x, S.at.y);
    if (!M->encounters || !(c == '"' || c == 'm' || c == 'u' || c == '1')) return 0;
    if (!G.nparty || !game_can_fight()) return 0;
    const df_enc *e = NULL;
    for (int i = 0; i < DF_NENC; i++)
        if (!strcmp(DF_ENCS[i].id, M->id)) e = &DF_ENCS[i];
    if (!e || rnd() % 1000 >= (uint32_t)(e->rate * 1000)) return 0;
    int total = 0;
    for (int i = 0; i < e->ntable; i++)
        if (!DF_SPECIES[e->table[i].sp].legend) total += e->table[i].weight;
    if (!total) return 0;
    int r = (int)(rnd() % (uint32_t)total);
    for (int i = 0; i < e->ntable; i++) {
        const df_enc_row *row = &e->table[i];
        if (DF_SPECIES[row->sp].legend) continue;
        if ((r -= row->weight) < 0) {
            start_fight(1, row->sp, rnd_range(row->lmin, row->lmax), 0, 0, 2);
            return 1;
        }
    }
    return 0;
}

/* 走到一格的正中：看要不要进出入口、面对镇民、看路牌 */
static int arrive(int landed)
{
    const df_obj *tg = landed ? obj_in(DF_TRIGS, DF_NTRIGS, S.at.x, S.at.y) : NULL;
    if (tg) {
        /* 踩上去先跑剧情（比如没领恐龙不让出门）；跑完还站在这儿再进出入口 */
        S.plen = S.pidx = 0;
        S.pending_portal = portal_at(S.at.x, S.at.y);
        story_run(tg->pc);
        return 1;
    }
    if (portal_at(S.at.x, S.at.y) >= 0) {
        enter_portal(portal_at(S.at.x, S.at.y), 1);
        return 1;
    }
    if (landed) {
        if (sight_check()) return 1;
        if (wild_check()) return 1;
    }
    if (S.pidx >= S.plen && (S.sign || S.goal_portal >= 0)) {
        /* 要走到 goal 旁边（或上面）才算到；没到就是路被挡了、没走完 */
        if (!adjacent(S.at, S.goal) && (S.at.x != S.goal.x || S.at.y != S.goal.y)) {
            S.sign = NULL;
            S.goal_portal = -1;
            return 0;
        }
        if (S.sign) {
            read_sign(S.sign);
        } else {
            S.dir = dir_to(S.at, S.goal);
            enter_portal(S.goal_portal, 0);
        }
        return 1;
    }
    if (S.talk >= 0 && S.pidx >= S.plen) {
        actor *a = &A[S.talk];
        if (!a->present) S.talk = -1;
        else if (in_reach(S.at, a->at) && !a->moving) talk_now(S.talk);
        else if (++S.retry > 4 || !player_path(a->at, S.talk)) S.talk = -1; /* 人挪了，再追过去 */
    }
    return 0;
}

static void walk(uint32_t dt)
{
    S.move_acc += dt * WALK_PX_PER_S;
    int budget = (int)(S.move_acc / 1000);
    S.move_acc %= 1000;
    S.moving = 0;
    while (budget > 0) {
        int tx = S.at.x * TS, ty = S.at.y * TS;
        if (S.px == tx && S.py == ty) {
            pt next;
            int ok = 0;
            if (S.holding) ok = hold_next(&next);
            else if (S.pidx < S.plen) {
                next = S.path[S.pidx];
                if (!blocked(next.x, next.y)) { S.pidx++; ok = 1; }
                /* 路上被镇民挡了：绕过去 */
                else if (S.talk >= 0 ? player_path(A[S.talk].at, S.talk)
                         : S.sign || S.goal_portal >= 0 ? player_path(S.goal, -2) : player_path(S.dest, -1)) {
                    if (S.plen && !blocked(S.path[0].x, S.path[0].y)) { next = S.path[0]; S.pidx = 1; ok = 1; }
                } else S.plen = S.pidx = 0, S.sign = NULL, S.goal_portal = -1;
            }
            if (!ok) break;
            S.dir = dir_to(S.at, next);
            S.from = S.at;
            S.at = next;
            continue;
        }
        S.moving = 1;
        if (tx < S.px) S.px--;
        else if (tx > S.px) S.px++;
        else if (ty < S.py) S.py--;
        else S.py++;
        budget--;
        if (S.px == tx && S.py == ty && arrive(1)) break;
    }
    if (S.px != S.at.x * TS || S.py != S.at.y * TS) S.moving = 1;
    if (S.moving) S.step_ms += dt;
    else if ((S.talk >= 0 || S.sign || S.goal_portal >= 0) && !S.holding && S.pidx >= S.plen) arrive(0); /* 原地转身说话 */
}

static void leaves(uint32_t dt)
{
    /* 每 200 毫秒在镜头里撒一片叶子，最多 16 片，往右下飘 */
    S.leaf_acc += dt;
    while (S.leaf_acc >= 200) {
        S.leaf_acc -= 200;
        for (int i = 0; i < 16; i++) {
            if (S.leaf[i].life > 0) continue;
            S.leaf[i].x = (int16_t)((S.cam_x + rnd_range(-40, DF_W)) * 16);
            S.leaf[i].y = (int16_t)((S.cam_y + rnd_range(-30, DF_H)) * 16);
            S.leaf[i].vx = (int16_t)rnd_range(3, 6);
            S.leaf[i].vy = (int16_t)rnd_range(2, 5);
            S.leaf[i].life = 160;
            break;
        }
    }
    int steps = (int)(dt / 16) ? (int)(dt / 16) : 1;
    for (int i = 0; i < 16; i++) {
        if (S.leaf[i].life <= 0) continue;
        S.leaf[i].x = (int16_t)(S.leaf[i].x + S.leaf[i].vx * steps);
        S.leaf[i].y = (int16_t)(S.leaf[i].y + S.leaf[i].vy * steps);
        S.leaf[i].life = (int16_t)(S.leaf[i].life - steps);
    }
}

/* 对话框、选项框、剧情：有一样开着就返回 1 */
static int ui_update(uint32_t dt, const df_touch *t)
{
    int down = t && t->down, tapped = !down && S.was_down;
    int x = t ? t->x : 0, y = t ? t->y : 0;
    if (down) { S.cur_x = (int16_t)x; S.cur_y = (int16_t)y; }
    if (tapped) { x = S.cur_x; y = S.cur_y; } /* 松手那帧没有坐标，用按着时最后的 */
    if (reward_active()) { reward_update(dt, down); return 1; } /* 领奖展示盖在最上面，点击先归它 */
    dlg_update(dt);
    if (S.folk_menu >= 0 && menu_active()) {
        if (tapped && !menu_over(x, y)) { menu_close(); S.folk_menu = -1; return 1; } /* 点框外面：不聊了 */
        menu_touch(down, tapped, x, y);
        int i = menu_take();
        if (i >= 0) {
            int n = S.folk_menu, fi = folk_index(n);
            const char *id = M->npcs[n].id;
            S.folk_menu = -1;
            if (i == 0 && fi >= 0) life_talk(fi);
            else if (!has_badge(DF_BADGE_NET) && game_flag(DF_FLAG_GOT_STARTER) && !game_flag(DF_FLAG_MYS_TURNIP_START) &&
                     (!strcmp(id, "laojiang") || !strcmp(id, "xiaoman"))) {
                /* 奇案往西走，跟主线反着；先把第 1 枚星章拿了再开 */
                dlg_add(id, !strcmp(id, "laojiang") ? "防风草那桩怪案回头再说。先去东边把老灯的星章拿下，回来我细细讲给你听！"
                                                    : "杂货铺门口出了桩怪事，我先盯着！你去东边拿了老灯的星章，回来咱俩一块儿查！");
            } else story_run(talk_pc(&M->npcs[n]));
        }
        return 1;
    }
    if (menu_active()) { story_update(dt, tapped, down, x, y); return 1; }
    if (dlg_active()) {
        if (tapped) { dlg_tap(); return 1; } /* 点掉一句话的这一下不再算到地图上 */
        return 1;
    }
    if (story_active()) story_update(dt, 0, 0, 0, 0);
    return story_active() || dlg_active() || menu_active() || bs_active() || reward_active() || S.fade_ms;
}

/* ---------- 开场电影 ----------
 * 新开局先放几个镜头：上下黑边，镜头在几张图上慢慢摇，底下一行行打字幕，交代这片山谷为什么在、你来干什么。
 * 讲法跟正文一致：百年前一场琥珀磁暴把三个纪元叠进山谷，恐龙和鸭子早就是邻居；铁路修进来才起了争执，你这时下车。
 * 画面上的裂缝只是把「几个年代叠在一起」画出来，不是说时间刚裂开，字幕别写成「要把时间缝回去」。
 * 设定根子在原版：手记说落日镇底下是「三纪元时光叠在一起」，镇上的人说岩层「像三本书叠扣在一起」。
 * 照 pokeemerald 新开局那段（main_menu.c 的 Task_NewGameBirchSpeech_*）的路数：一步一个小状态，等够时间、
 * 淡入淡出完了再走下一步；先讲这个世界、再亮出生物、最后才轮到「你」。
 * 点一下屏幕跳到下一个镜头，点右上角「跳过」直接进游戏。 */
typedef struct {
    const df_map *m;      /* NULL 是纯黑字卡 */
    int16_t x0, y0, x1, y1; /* 镜头从哪儿摇到哪儿（像素，左上角） */
    uint16_t ms;
    uint8_t duck;         /* 画不画鸭子（你下车了） */
    uint8_t dinos;        /* 镇上摆不摆恐龙（龙群走进镇里那一镜） */
    uint8_t glitch;       /* 画面错乱有多凶：0 不乱，1 偶尔一闪，2 常常，3 一直在裂 */
    const char *cap;
    uint8_t dio, dalt;    /* 立体沙盘 DIO_*（diorama.c），不画地图；dalt 是错乱时透出来的那个沙盘 */
    int16_t a0, a1, dist, ch; /* 沙盘镜头：x0,y0→x1,y1 是盯着的地面点，a0→a1 朝向（度，0 朝北），离多远、多高 */
} cine_cut;

static const cine_cut CUTS[] = {
    {&MAP_ROUTE1, 300, 120, 360, 120, 6000, 0, 0, 1, "西部荒原深处，\n有一座小小的落日镇。", DIO_TOWN, DIO_GRASS, -30, 20, 380, 120},
    {&MAP_ROUTE1, 0, 0, 0, 0, 6500, 0, 0, 1, "百年前一场琥珀磁暴，\n把三个远古纪元叠进了山谷。", DIO_SPRING, DIO_TOWN, -25, 20, 190, 80},
    {&MAP_ROUTE1, -4, -6, -4, -6, 6000, 0, 0, 3, "红砂、巨林与古海交错，\n远古恐龙留在了今天。", DIO_STATION, DIO_GRASS, 20, -15, 95, 50},
    {&MAP_ROUTE1, 170, 146, 230, 146, 7000, 0, 3, 1, "漂泊的鸭子与恐龙成了邻居，\n共享热汤、牧场与四季。", DIO_TOWN, DIO_GRASS, -20, 15, 260, 100},
    {&MAP_ROUTE1, 40, 0, -40, 0, 6500, 0, 0, 1, "直到蒸汽铁路修进山口——\n炸山开路，还是封山护龙？", DIO_GRASS, DIO_TOWN, -10, 10, 200, 70},
    {&MAP_ROUTE1, -12, -2, -12, -2, 8000, 1, 0, 0, "今天，你揣着半张旧车票，\n从东边大城下了火车。", DIO_STATION, DIO_NONE, -54, 34, 112, 52},
    {NULL, 0, 0, 0, 0, 6000, 0, 0, 2, "去遇见你的第一只龙伙伴吧，\n替这片山谷架起共生的桥。", 0, 0, 0, 0, 0, 0},
};
#define NCUTS ((int)(sizeof CUTS / sizeof CUTS[0]))
#define CINE_FADE 600   /* 镜头头尾各淡多久 */
#define CINE_TOP 14     /* 上黑边 */
#define CINE_BOT 36     /* 下黑边，字幕写在这里 */

static void cine_end(void)
{
    S.cine = 0;
    enter_map(&MAP_ROUTE1, 6, 9, DIR_DOWN);
    start_day();
    S.intro_pending = 1;
    S.fade_ms = 300; /* 从黑里亮回来，接下火车的开场 */
    PF->log("cine done");
}

static void cine_shot(int i)
{
    if (i > NCUTS) { cine_end(); return; }
    S.cine = i;
    S.cine_ms = 0;
    const cine_cut *c = &CUTS[i - 1];
    if (c->m) enter_map(c->m, c->duck ? 6 : 1, c->duck ? 9 : 1, DIR_DOWN);
    S.place_ms = 0;
    char buf[32];
    snprintf(buf, sizeof buf, "cine %d", i);
    PF->log(buf);
}

static void cine_update(uint32_t dt, const df_touch *t)
{
    int down = t && t->down, tapped = !down && S.was_down;
    if (down) { S.cur_x = (int16_t)t->x; S.cur_y = (int16_t)t->y; }
    S.was_down = (uint8_t)down;
    if (tapped) {
        if (S.cur_x >= DF_W - 44 && S.cur_y < CINE_TOP + 10) { S.cine_ms = 0; cine_end(); return; }
        cine_shot(S.cine + 1);
        return;
    }
    S.cine_ms += dt;
    for (int i = 0; i < NA; i++) npc_update(i, dt);
    if (S.cine_ms >= CUTS[S.cine - 1].ms) cine_shot(S.cine + 1);
}

/* 镜头位置：缓起缓停 */
static void cine_camera(void)
{
    const cine_cut *c = &CUTS[S.cine - 1];
    int k = (int)(S.cine_ms * 1024 / c->ms);
    if (k > 1024) k = 1024;
    int e = k * k * (3 * 1024 - 2 * k) / (1024 * 1024); /* smoothstep，0..1024 */
    int cx = c->x0 + (c->x1 - c->x0) * e / 1024, cy = c->y0 + (c->y1 - c->y0) * e / 1024;
    if (c->m) {
        int mw = c->m->w * TS, mh = c->m->h * TS;
        if (cx > mw - DF_W) cx = mw - DF_W;
        if (cx < 0) cx = 0;
        if (cy > mh - DF_H) cy = mh - DF_H;
        if (cy < 0) cy = 0;
    }
    S.cam_x = cx;
    S.cam_y = cy;
}

static int u8_count(const char *s, int n)
{
    int k = 0;
    for (int i = 0; i < n; i++) if ((s[i] & 0xC0) != 0x80) k++;
    return k;
}

/* ---------- 开场的天空和画面效果 ----------
 * 地和立着的东西由 diorama.c 的立体沙盘画；这里画地平线以上的落日天空、两层远山（跟着镜头错开动），
 * 四角压暗、近处飘几点灰。 */
#define TILT_HY DIO_HY               /* 地平线 */
#define TILT_HB (DF_H - CINE_BOT)    /* 地面画到哪一行 */
#define TILT_STOP (TILT_HY + 2)      /* 裂缝从哪一行裂到哪一行 */
#define TILT_SBOT 150

static uint16_t mix565(uint16_t a, uint16_t b, int t) /* t 0..256：0 全是 a */
{
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31, br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
    return (uint16_t)(((ar + ((br - ar) * t >> 8)) << 11) | ((ag + ((bg - ag) * t >> 8)) << 5) | (ab + ((bb - ab) * t >> 8)));
}

static int ridge(int x, int seed, int amp) /* 远山轮廓：几条不同长短的三角波叠起来 */
{
    int h = 0;
    static const int P[3] = {97, 53, 31};
    for (int k = 0; k < 3; k++) {
        int p = P[k] + seed * 7, t = ((x + seed * 37) % p + p) % p;
        int tri = t < p / 2 ? t : p - t;
        h += tri * amp / (p / 2) / (k + 1);
    }
    return h;
}

static void cine_sky(int pan)
{
    uint16_t *fb = gfx_fb();
    const uint16_t haze = DF_RGB(246, 196, 150);
    /* 天空：上面深橙，往下越来越淡，太阳在右边 */
    for (int y = CINE_TOP; y < TILT_HY; y++) {
        int t = (y - CINE_TOP) * 256 / (TILT_HY - CINE_TOP);
        uint16_t c = mix565(DF_RGB(150, 70, 70), haze, t);
        for (int x = 0; x < DF_W; x++) fb[y * DF_W + x] = c;
    }
    gfx_glow(178 - pan / 16, TILT_HY - 6, 26, DF_RGB(255, 236, 170), 150);
    gfx_glow(178 - pan / 16, TILT_HY - 6, 9, DF_RGB(255, 250, 220), 230);
    /* 两层远山：远的淡紫、慢；近的红褐、快 */
    for (int layer = 0; layer < 2; layer++) {
        uint16_t c = layer ? DF_RGB(170, 96, 84) : DF_RGB(196, 150, 150);
        int off = pan / (layer ? 4 : 10), amp = layer ? 9 : 14;
        for (int x = 0; x < DF_W; x++) {
            int top = TILT_HY - 2 - ridge(x + off, layer + 1, amp) / (layer ? 1 : 1) + (layer ? 4 : 0);
            if (top < CINE_TOP) top = CINE_TOP;
            for (int y = top; y < TILT_HY + 2; y++) fb[y * DF_W + x] = mix565(c, haze, layer ? 60 : 110);
        }
    }
    /* 地平线一道亮边，把天和地缝起来 */
    gfx_rect_a(0, TILT_HY + 1, DF_W, 2, DF_RGB(255, 226, 180), 120);
}

/* 四角压暗、近处飘灰 */
static void cine_fx(int pan)
{
    for (int i = 0; i < 18; i++) {
        int a = (18 - i) * 6;
        gfx_shade(i, CINE_TOP, 1, TILT_HB - CINE_TOP, a);
        gfx_shade(DF_W - 1 - i, CINE_TOP, 1, TILT_HB - CINE_TOP, a);
    }
    /* 近处飘的灰 */
    for (int i = 0; i < 10; i++) {
        uint32_t hsh = (uint32_t)i * 2654435761u;
        int x = (int)((hsh >> 8) % DF_W) - (int)(S.cine_ms / (40 + i * 7)) - pan / 2;
        x = ((x % DF_W) + DF_W) % DF_W;
        int y = TILT_HY + 30 + (int)((hsh >> 20) % (unsigned)(TILT_HB - TILT_HY - 34)) + (int)((S.cine_ms / 300 + (uint32_t)i) % 3);
        gfx_rect_a(x, y, 2, 1 + (i & 1), DF_RGB(255, 240, 210), 150);
    }
}

/* ---------- 错乱：时间裂开 ----------
 * 一段时间一个「格」（90 毫秒），每格用格号算一个固定的乱数，决定这格乱不乱、裂几条、错多远，
 * 这样同一时刻画几遍都一样，截图也对得上。 */
static uint32_t glitch_seed(uint32_t salt)
{
    uint32_t x = (S.cine_ms / 90 + (uint32_t)S.cine * 977u) * 2654435761u ^ salt * 40503u;
    x ^= x >> 15; x *= 2246822519u; x ^= x >> 13;
    return x;
}

/* 这一格乱不乱：0 不乱，越大越凶 */
static int glitch_now(void)
{
    const cine_cut *c = &CUTS[S.cine - 1];
    if (!c->glitch || S.cine_ms < CINE_FADE) return 0;
    uint32_t r = glitch_seed(1) % 100;
    int lv = c->glitch;
    /* 第 1 镜只在快结束时闪一下，像要出事 */
    if (S.cine == 1) return S.cine_ms + 1600 > c->ms && r < 45 ? 1 : 0;
    if (lv == 3) return r < 80 ? (r < 30 ? 3 : 2) : 1;
    if (lv == 2) return r < 40 ? 2 : 0;
    return r < 18 ? 1 : 0;
}

#define BAND_ROWS 36 /* 横着裂的几条一共最多几行 */
static int band_y[3], band_h[3], nband;

/* 这一格要从另一个年代借哪几行（原画面的行，掰之前） */
static void glitch_bands(int lv)
{
    nband = 0;
    if (!lv) return;
    int left = BAND_ROWS, want = lv >= 3 ? 3 : lv;
    for (int i = 0; i < want && left > 4; i++) {
        uint32_t r = glitch_seed(10 + (uint32_t)i);
        int hh = 6 + (int)(r % (unsigned)(lv >= 3 ? 12 : 8));
        if (hh > left) hh = left;
        band_y[nband] = 70 + (int)((r >> 8) % (unsigned)(TILT_SBOT - 70 - hh)); /* 偏近处，裂得看得清 */
        band_h[nband++] = hh;
        left -= hh;
    }
}

/* 第 3 镜的大裂缝：画面中间一道锯齿竖缝，越裂越宽，缝里是另一个年代 */
static int rift_w;
static int rift_x(int y)
{
    int t = (y * 7) % 46, zig = t < 23 ? t : 46 - t;     /* 锯齿 */
    int jit = (int)(glitch_seed(70 + (uint32_t)(y / 9)) % 7) - 3; /* 一截一截地抖 */
    return DF_W / 2 - 11 + zig + jit;
}

/* 沙盘镜头的裂缝：哪几行哪一段换成另一个年代，交给 diorama 去画，这里只描边 */
static int16_t alt_l[DF_H], alt_r[DF_H];
static int dio_spans;
static void dio_glitch_rows(void)
{
    for (int y = 0; y < DF_H; y++) alt_l[y] = alt_r[y] = 0;
    dio_spans = 0;
    for (int i = 0; i < nband; i++) /* 横着裂的几条整行都换，再错开一点 */
        for (int y = band_y[i]; y < band_y[i] + band_h[i] && y < DF_H; y++) { alt_l[y] = 0; alt_r[y] = DF_W; dio_spans = 1; }
    if (rift_w)
        for (int y = TILT_STOP; y < TILT_SBOT; y++) {
            alt_l[y] = (int16_t)(rift_x(y) - rift_w / 2);
            alt_r[y] = (int16_t)(alt_l[y] + rift_w);
            dio_spans = 1;
        }
}
static void rift_edges(void)
{
    uint16_t *fb = gfx_fb();
    uint16_t edge = DF_RGB(255, 110, 210), core = DF_RGB(255, 250, 255);
    for (int y = TILT_STOP; y < TILT_SBOT && y < TILT_HB; y++) {
        uint16_t *row = fb + y * DF_W;
        int l = alt_l[y], r = alt_r[y] - 1;
        if (l - 1 >= 0) row[l - 1] = edge;
        if (l >= 0 && l < DF_W) row[l] = core;
        if (r + 1 < DF_W) row[r + 1] = edge;
        if (r >= 0 && r < DF_W) row[r] = core;
    }
}

/* 画完以后：横着撕几条、红蓝错开、偶尔整屏一跳 */
static void glitch_post(int lv)
{
    if (!lv) return;
    uint16_t *fb = gfx_fb();
    static uint16_t line[DF_W];
    int top = CINE_TOP, bot = DF_H - CINE_BOT;
    int tears = lv * 2;
    for (int i = 0; i < tears; i++) {
        uint32_t r = glitch_seed(30 + (uint32_t)i);
        int y0 = top + (int)(r % (unsigned)(bot - top - 2)), hh = 1 + (int)((r >> 8) % (unsigned)(lv * 3));
        int dx = (int)((r >> 16) % (unsigned)(lv * 14 + 1)) - lv * 7;
        int chroma = (r >> 24) & 1;
        for (int y = y0; y < y0 + hh && y < bot; y++) {
            uint16_t *row = fb + y * DF_W;
            memcpy(line, row, sizeof line);
            for (int x = 0; x < DF_W; x++) {
                int sx = x - dx, rx = sx + 3, bx = sx - 3;
                sx = sx < 0 ? 0 : sx >= DF_W ? DF_W - 1 : sx;
                if (!chroma) { row[x] = line[sx]; continue; }
                rx = rx < 0 ? 0 : rx >= DF_W ? DF_W - 1 : rx;
                bx = bx < 0 ? 0 : bx >= DF_W ? DF_W - 1 : bx;
                row[x] = (uint16_t)((line[rx] & 0xF800) | (line[sx] & 0x07E0) | (line[bx] & 0x001F)); /* 红往左、蓝往右 */
            }
        }
    }
    if (lv >= 3 && (glitch_seed(50) % 7) == 0) { /* 整屏一跳：颜色反过来一帧 */
        for (int y = top; y < bot; y++)
            for (int x = 0; x < DF_W; x++) fb[y * DF_W + x] = (uint16_t)~fb[y * DF_W + x];
    }
    if (lv >= 2) /* 扫描线 */
        for (int y = top + (int)(S.cine_ms / 40 % 3); y < bot; y += 3) gfx_shade(0, y, DF_W, 1, 50);
}

/* 黑边、字幕、跳过；镜头头尾淡入淡出 */
static void cine_draw(void)
{
    const cine_cut *c = &CUTS[S.cine - 1];
    int lv = glitch_now();
    if (!c->m) gfx_clear(DF_RGB(0, 0, 0));
    else if (c->dio) {
        /* 立体沙盘：镜头缓起缓停，从一处推到另一处、转一个角度 */
        int k = (int)(S.cine_ms * 1024 / c->ms);
        if (k > 1024) k = 1024;
        int e = k * k * (3 * 1024 - 2 * k) / (1024 * 1024);
        float a = (float)c->a0 + (float)(c->a1 - c->a0) * (float)e / 1024.0f;
        dio_scene(c->dio, c->dalt, c->duck || c->dinos);
        dio_camera((float)(c->x0 + (c->x1 - c->x0) * e / 1024), (float)(c->y0 + (c->y1 - c->y0) * e / 1024), a, c->dist, c->ch);
        dio_alt_rows(dio_spans ? alt_l : NULL, alt_r);
        dio_ground(CINE_TOP, TILT_HB);
        cine_sky((int)(a * 7));
        dio_objects(CINE_TOP, TILT_HB, S.cine_ms);
        if (rift_w) rift_edges();
        cine_fx((int)(a * 7));
        glitch_post(lv);
    }
    gfx_rect(0, 0, DF_W, CINE_TOP, DF_RGB(0, 0, 0));
    gfx_rect(0, DF_H - CINE_BOT, DF_W, CINE_BOT, DF_RGB(0, 0, 0));
    /* 字幕：淡入以后一个字一个字打出来 */
    int shown = S.cine_ms > CINE_FADE ? (int)((S.cine_ms - CINE_FADE) / 70) + 1 : 0;
    int st[4], ln[4], nl = text_wrap(c->cap, DF_W - 12, st, ln, 4);
    if (nl > 2) nl = 2;
    int y0 = c->m ? DF_H - CINE_BOT + 4 + (nl == 1 ? 7 : 0) : DF_H / 2 - nl * 11;
    for (int r = 0; r < nl && shown > 0; r++) {
        int w = text_width(c->cap + st[r], ln[r]);
        int tx = (DF_W - w) / 2, ty = y0 + r * (c->m ? 15 : 22);
        if (lv >= 2) { /* 字也跟着错开：先垫一层红、一层青 */
            int jx = (int)(glitch_seed(60 + (uint32_t)r) % 5) - 2;
            text_draw_shadow(tx - 2 + jx, ty, c->cap + st[r], ln[r], DF_RGB(230, 40, 60), DF_RGB(0, 0, 0), shown);
            text_draw_shadow(tx + 2 + jx, ty, c->cap + st[r], ln[r], DF_RGB(40, 210, 230), DF_RGB(0, 0, 0), shown);
        }
        text_draw_shadow(tx, ty, c->cap + st[r], ln[r], DF_RGB(255, 240, 214), DF_RGB(60, 36, 18), shown);
        shown -= u8_count(c->cap + st[r], ln[r]);
    }
    /* 头尾黑一下（字卡不用） */
    int a = 0;
    if (S.cine_ms < CINE_FADE) a = 255 - (int)S.cine_ms * 255 / CINE_FADE;
    else if (S.cine_ms + CINE_FADE > c->ms) a = (int)(S.cine_ms + CINE_FADE - c->ms) * 255 / CINE_FADE;
    if (a > 255) a = 255;
    if (a > 0) gfx_shade(0, CINE_TOP, DF_W, DF_H - CINE_TOP - CINE_BOT, a);
    const char *skip = "跳过";
    text_draw_shadow(DF_W - 6 - text_width(skip, -1), 0, skip, -1, DF_RGB(170, 160, 150), DF_RGB(0, 0, 0), -1);
}

static void update(uint32_t dt, const df_touch *t)
{
    S.anim_ms += dt;
    S.mark_ms += dt;
    if (S.bubble_icon >= 0) {
        if (S.bubble_ms > dt) S.bubble_ms -= dt;
        else S.bubble_icon = -1;
    }
    leaves(dt);
    if (S.cine) { cine_update(dt, t); return; }
    if (S.fade_ms) {
        /* 过场时不收触摸 */
        uint32_t before = S.fade_ms;
        S.fade_ms += dt;
        uint32_t half = S.fade_newday ? 900 : 300;
        if (before < half && S.fade_ms >= half) {
            if (S.fade_newday) {
                S.minute = CLOCK_START;
                enter_map(&MAP_ROUTE1, 6, 9, DIR_DOWN);
                S.day++;
                start_day();
            } else if (S.next_map) {
                enter_map(S.next_map, S.next_at.x, S.next_at.y, S.next_dir);
                S.next_map = NULL;
            } else if (S.fade_back) {
                place(S.from.x, S.from.y, dir_to(S.at, S.from));
            }
        }
        if (S.fade_ms >= half * 2) {
            S.fade_ms = 0, S.fade_newday = 0, S.fade_back = 0;
            if (S.after_fade) dlg_add(NULL, S.after_fade), S.after_fade = NULL;
        }
        S.was_down = t && t->down;
        S.holding = 0;
        return;
    }
    /* 对打 */
    if (bs_active()) {
        bs_update(dt, t);
        S.was_down = t && t->down;
        S.holding = 0;
        S.moving = 0;
        if (!bs_active()) after_fight();
        return;
    }
    /* 对话框、选项框、剧情开着：世界停住 */
    if (ui_update(dt, t)) {
        S.was_down = (uint8_t)(t && t->down); /* 界面占着：这次按下算界面的，地图那边不认 */
        S.busy = 1;
        S.holding = 0;
        S.moving = 0;
        return;
    }
    if (S.busy) { /* 刚说完：接着办等着的事 */
        S.busy = 0;
        refresh_hidden();
        if (S.pending_fight >= 0) { start_fight(0, S.pending_fight, 0, DF_TRAINERS[S.pending_fight].boss, 0, 1); return; }
        if (S.pending_portal >= 0) {
            int pi = S.pending_portal;
            S.pending_portal = -1;
            if (portal_at(S.at.x, S.at.y) == pi) { enter_portal(pi, 1); return; }
        }
        if (S.bed_after) {
            S.bed_after = 0;
            if (S.minute >= 18 * 60) S.sleep_after = 1;
        }
    }
    if (mv_active() || dex_active()) { /* 地图、图鉴开着：世界停住 */
        if (mv_active()) mv_update(dt, t);
        else dex_update(dt, t);
        S.was_down = (uint8_t)(t && t->down);
        S.holding = 0;
        S.moving = 0;
        return;
    }
    if (S.intro_pending) { /* 新开局：下火车的开场 */
        S.intro_pending = 0;
        int pc = story_find("prologue");
        if (pc >= 0 && !game_flag_named("intro_done")) { story_run(pc); return; }
    }
    goal_update(dt);
    if (S.sleep_after) { /* 上床睡觉：直接到第二天早上 */
        S.sleep_after = 0;
        S.fade_ms = 1;
        S.fade_newday = 1;
        PF->log("sleep");
        return;
    }
    /* 钟 */
    S.minute_acc += dt;
    while (S.minute_acc >= MS_PER_MIN) {
        S.minute_acc -= MS_PER_MIN;
        if (++S.minute >= CLOCK_END) {
            S.minute = CLOCK_END - 1;
            S.fade_ms = 1; /* 熬到半夜两点：黑屏，回到车站前，第二天早上 */
            S.fade_newday = 1;
            PF->log("day end");
            return;
        }
    }
    read_touch(dt, t);
    walk(dt);
    for (int i = 0; i < NA; i++) npc_update(i, dt);
}

static void camera(void)
{
    int mw = M->w * TS, mh = M->h * TS;
    int cx = S.px + TS / 2 - DF_W / 2, cy = S.py + TS / 2 - DF_H / 2;
    /* 比屏幕小的图（擂台）摆在正中 */
    if (mw <= DF_W) cx = (mw - DF_W) / 2;
    else { if (cx > mw - DF_W) cx = mw - DF_W; if (cx < 0) cx = 0; }
    /* 室内的出口多在北墙：镜头往上多留 20 像素黑边，顶上的目标条和地图按钮压在黑边上，不挡门 */
    int top = M->interior ? -20 : 0;
    if (mh - top <= DF_H) cy = (mh - DF_H + top) / 2;
    else { if (cy > mh - DF_H) cy = mh - DF_H; if (cy < top) cy = top; }
    S.cam_x = cx;
    S.cam_y = cy;
}

/* ---------- 画 ---------- */

static int night_lit(void) { return S.minute >= 19 * 60; }

enum { D_HOUSE, D_PROPTREE, D_SPRITE, D_LAMP, D_NPC, D_PLAYER };
typedef struct { int sort; uint8_t kind; uint16_t i; } drawable;
static df_sprite SPR[256];

/* row 0–9 在 ducks_sheet，10 起在 townsfolk_ext */
static void draw_duck(int row, int col, int x, int y, int shade)
{
    gfx_shade(x + 3, y + 13, 10, 3, shade);
    if (row >= 10) gfx_blit(&img_ducks_townsfolk_ext, col * 16, (row - 10) * 32, 16, 32, x, y - 16, 0);
    else gfx_blit(&img_ducks_ducks_sheet, col * 16, row * 32, 16, 32, x, y - 16, 0);
}

static void draw_one(const drawable *d)
{
    int cx = S.cam_x, cy = S.cam_y;
    switch (d->kind) {
    case D_HOUSE: {
        const df_house *h = &M->houses[d->i];
        int iw = h->img->w, ih = h->img->h;
        int bx = h->x * TS + (h->w * TS - iw) / 2 - cx, by = h->y * TS + h->h * TS - ih - cy;
        gfx_blit(h->img, 0, 0, iw, ih, bx, by, 0);
        /* 夜里窗户亮灯（火车头没有窗） */
        if (night_lit() && h->img != &img_buildings_locomotive) {
            uint16_t warm = DF_RGB(255, 210, 110);
            gfx_rect_a(bx + 18, by + ih * 48 / 100, 10, 10, warm, 107);
            if (iw >= 96) gfx_rect_a(bx + iw - 28, by + ih * 48 / 100, 10, 10, warm, 107);
        }
        break;
    }
    case D_PROPTREE: {
        const df_xy *t = &M->prop_trees[d->i];
        gfx_blit(&img_tiles_props_sheet, 0, 28, 32, 20, t->x * TS - cx - 8, (t->y + 1) * TS - cy - 20, 0);
        break;
    }
    case D_SPRITE: {
        const df_sprite *p = &SPR[d->i];
        gfx_blit(p->img, p->sx, p->sy, p->w, p->h, p->dx, p->dy, 0);
        break;
    }
    case D_LAMP: {
        const df_xy *l = &M->lamps[d->i];
        gfx_blit(&img_tiles_props_sheet, 48, 0, 16, 32, l->x * TS - cx, l->y * TS - cy - 18, 0);
        break;
    }
    case D_NPC: {
        const actor *a = &A[d->i];
        int col = a->moving ? WALK_COL[a->dir] + (int)((a->walk_ms / (133 * NPC_PX_PER_S / a->spd)) & 3) : IDLE_COL[a->dir];
        draw_duck(M->npcs[d->i].row, col, a->px - cx, a->py - cy, 64);
        break;
    }
    case D_PLAYER: {
        int col = S.moving ? WALK_COL[S.dir] + (int)((S.step_ms / STEP_FRAME_MS) & 3) : IDLE_COL[S.dir];
        draw_duck(0, col, S.px - cx, S.py - cy, 72);
        break;
    }
    }
}

static int behind(int tx, int ty, int half, int up, int down)
{
    int dx = (S.px + 8) - (tx * TS + 8), dy = S.py - ty * TS;
    return abs(dx) < half && dy >= -up && dy <= down;
}

/* 眼下目标：照原版 session.goalText，按主线进度挑一句 */
/* 主线走到哪一步（docs/设计/06-主线与引导.md 的节点）：目标条、箭头、读档回顾都按它来 */
enum { ST_ARRIVE, ST_PICK, ST_TRAIN, ST_GYM1, ST_GYM2, ST_TRAIN_HK, ST_SHOWCASE, ST_GYM3, ST_TRAIN_SZ, ST_GYM4, ST_GYM5, ST_ALTARS, ST_PACT, ST_FREE };
#define GYM1_LEVEL 9 /* 第 1 擂主 10~11 级，练到这么高再去 */
static int top_level(void)
{
    int lv = 0;
    for (int i = 0; i < G.nparty; i++) if (G.party[i].level > lv) lv = G.party[i].level;
    return lv;
}
static int stage(void)
{
    int in_hk = M && !strncmp(M->id, "hk_", 3), in_sz = M && !strncmp(M->id, "sz_", 3);
    if (!game_flag_named("intro_done")) return ST_ARRIVE;
    if (!game_flag(DF_FLAG_GOT_STARTER)) return ST_PICK;
    if (!has_badge(DF_BADGE_NET)) return top_level() < GYM1_LEVEL ? ST_TRAIN : ST_GYM1;
    if (!has_badge(DF_BADGE_SHORT)) return ST_GYM2;
    if (!has_badge(DF_BADGE_SIGNAL)) return !in_hk && !game_flag(DF_FLAG_HK_FULL) ? ST_TRAIN_HK : !game_flag(DF_FLAG_HK_FULL) ? ST_SHOWCASE : ST_GYM3;
    if (!has_badge(DF_BADGE_MOLD)) return in_sz ? ST_GYM4 : ST_TRAIN_SZ;
    if (!has_badge(DF_BADGE_REL)) return ST_GYM5;
    if (!game_flag(DF_FLAG_CH3_DONE)) return game_flag(DF_FLAG_SZ_TITAN_LEFT) && game_flag(DF_FLAG_SZ_TITAN_RIGHT) ? ST_PACT : ST_ALTARS;
    return ST_FREE;
}

/* 目标条：只写下一个具体动作 */
static const char *goal_text(void)
{
    static const char *const T[] = {
        "去东南角牧场找棉婶", "在牧场挑一只幼龙", "在红砂牧道练到 9 级", "去惊雷谷挑战老灯", "去白骨旱溪挑战石头",
        "去西北角月台坐车去白盐湾", "去大帐中央展示台亮相", "去风洞湾挑战白砚", "去西北角月台坐矿车", "去熔岩窑挑战铁桂",
        "去陨石坑挑战苍苇", "点亮回音谷东西两座石坛", "去回音谷开拍板会", "四处逛逛，把图鉴填满",
    };
    int st = stage();
    if (st == ST_TRAIN_SZ && M && !strncmp(M->id, "hk_", 3)) return "坐火车回落日镇"; /* 矿车在镇上坐 */
    return T[st];
}

/* 读档时先说「上回说到」 */
static const char *recap_text(void)
{
    static const char *const T[] = {
        "刚下火车，西线停运走不了", "棉婶等你去挑幼龙", "领了幼龙，正在牧道练级", "练好了，正要去挑战老灯", "赢了老灯，正往白骨旱溪去",
        "拿到车票，正要坐车去白盐湾", "到了白盐湾，还没上展示台", "正要挑战画师白砚", "拿了矿车令，正要去千层峡", "到了千层峡，正要挑战铁桂",
        "赢了铁桂，正要去见苍苇", "五枚星章齐了，进了回音谷", "两座石坛都点亮了", "西线通车了，四处逛逛吧",
    };
    return T[stage()];
}

/* 目标变了（或点了钟）就在左上角亮几秒 */
static void goal_update(uint32_t dt)
{
    S.place_ms = S.place_ms > dt ? S.place_ms - dt : 0;
    const char *g = goal_text();
    if (g != S.goal_shown) { S.goal_shown = g; S.goal_ms = 5000; }
    else if (S.goal_ms > dt) S.goal_ms -= dt;
    else S.goal_ms = 0;
}

static void draw_goal(void)
{
    if (!S.goal_shown || dlg_active() || story_active() || menu_active() || reward_active()) return;
    char buf[96];
    snprintf(buf, sizeof buf, "目标：%s", S.goal_shown);
    int w = text_width(buf, (int)strlen(buf)) + 10, x = 3, y = 2;
    /* 一直挂着；刚换目标（或点了钟）那 5 秒亮一些，之后淡一点不挡路 */
    int a = S.goal_ms ? 255 : 190;
    gfx_rect_a(x, y, w, 15, DF_RGB(92, 58, 34), a * 220 / 255);
    gfx_rect_a(x + 1, y + 1, w - 2, 13, DF_RGB(255, 244, 222), a * 235 / 255);
    if (a > 120) text_draw_shadow(x + 5, y + 1, buf, (int)strlen(buf), DF_RGB(92, 50, 24), DF_RGB(236, 214, 180), -1);
}

static void draw_clock(void)
{
    char buf[8];
    int h = (S.minute / 60) % 24, m = S.minute % 60 / 10 * 10; /* 跟原版一样十分钟一跳 */
    snprintf(buf, sizeof buf, "%02d:%02d", h, m);
    int x = DF_W - 38, y = 3;
    uint16_t wood = DF_RGB(92, 58, 34), paper = DF_RGB(255, 244, 222), ink = DF_RGB(139, 76, 36);
    gfx_rect(x + 1, y, 34, 13, wood);
    gfx_rect(x, y + 1, 36, 11, wood);
    gfx_rect(x + 2, y + 2, 32, 9, paper);
    if (!night_lit()) {
        gfx_blit_scaled(&img_ui_hud_icons, ICON_SUN * 16, 0, 16, 16, x + 2, y + 2, 9, 9);
    } else {
        /* 月牙：一个圆挖掉一个错开的圆 */
        for (int j = -3; j <= 3; j++)
            for (int i = -3; i <= 3; i++)
                if (i * i + j * j <= 10 && (i - 2) * (i - 2) + (j + 1) * (j + 1) > 6)
                    gfx_rect(x + 6 + i, y + 6 + j, 1, 1, DF_RGB(240, 196, 70));
    }
    gfx_text_small(x + 13, y + 4, buf, ink);
}

/* 读档后在地名牌底下亮一句「上回说到」 */
static void draw_recap(void)
{
    if (!S.recap_ms || S.fade_ms || dlg_active() || story_active() || menu_active() || reward_active()) return;
    char buf[96];
    snprintf(buf, sizeof buf, "上回说到：%s", recap_text());
    int a = S.recap_ms < 400 ? (int)S.recap_ms * 255 / 400 : 255;
    int w = text_width(buf, -1) + 12, x = (DF_W - w) / 2, y = 58; /* 压在地图、图鉴按钮底下 */
    gfx_rect_a(x, y, w, 15, DF_RGB(60, 36, 20), a * 220 / 255);
    if (a > 140) text_draw_shadow(x + 6, y + 1, buf, -1, DF_RGB(255, 236, 190), DF_RGB(40, 22, 10), -1);
}

/* 进图时正上方亮一块地名牌 */
static void draw_place(void)
{
    if (!S.place_ms || S.fade_ms) return;
    int a = S.place_ms > 2200 ? (int)(2600 - S.place_ms) * 255 / 400 : S.place_ms < 400 ? (int)S.place_ms * 255 / 400 : 255;
    int w = text_width(M->name, -1) + 16, x = (DF_W - w) / 2, y = 20;
    gfx_rect_a(x, y, w, 17, DF_RGB(60, 36, 20), a * 230 / 255);
    gfx_rect_a(x + 2, y + 2, w - 4, 13, DF_RGB(110, 70, 38), a * 230 / 255);
    if (a > 140) text_draw_shadow(x + 8, y + 2, M->name, -1, DF_RGB(255, 244, 222), DF_RGB(40, 22, 10), -1);
}

/* ---------- 目标指引 ----------
 * 目标在这张图上：头顶冒一个橙色箭头；不在屏上就在屏幕边上画箭头指过去。
 * 目标在别的图：顺着出入口找路，先指这张图上该走的那个出口。 */
typedef struct { const char *map, *npc, *talk; int8_t x, y; } goal_at;

static goal_at goal_place(void)
{
    goal_at g = {NULL, NULL, NULL, -1, -1};
    switch (stage()) {
    case ST_ARRIVE: g.map = "route1"; g.npc = "mianshen"; break;
    case ST_PICK: g.map = "route1"; g.x = 27; g.y = 19; break;
    case ST_TRAIN: g.map = "wild1"; break; /* 指到牧道门口，进了牧道就在草里练 */
    case ST_GYM1: g.map = "gym1"; g.talk = "gym1.boss"; break;
    case ST_GYM2: g.map = "gym2"; g.talk = "gym2.boss"; break;
    case ST_TRAIN_HK: case ST_TRAIN_SZ: g.map = "route1"; g.x = 4; g.y = 1; break; /* 西北角月台的火车头 */
    case ST_SHOWCASE: g.map = "hk_hall"; g.x = 11; g.y = 7; break;
    case ST_GYM3: g.map = "hk_gym"; g.talk = "hkg.boss"; break;
    case ST_GYM4: g.map = "sz_mold"; g.talk = "szm.boss"; break;
    case ST_GYM5: g.map = "sz_lab"; g.talk = "szr.boss"; break;
    case ST_ALTARS:
        g.map = "sz_hall";
        if (!game_flag(DF_FLAG_SZ_TITAN_LEFT)) { g.x = 4; g.y = 2; } else { g.x = 17; g.y = 2; }
        break;
    case ST_PACT: g.map = "sz_hall"; g.talk = "sz.summit"; break;
    default: break;
    }
    return g;
}

/* 从这张图走到 id 那张图，第一步踩哪个出入口；走不到返回 -1 */
static int route_portal(const char *id)
{
    enum { NM = (int)(sizeof MAPS / sizeof MAPS[0]) };
    int first[NM], q[NM], qh = 0, qt = 0, start = -1;
    for (int i = 0; i < NM; i++) { first[i] = -2; if (MAPS[i] == M) start = i; }
    if (start < 0) return -1;
    first[start] = -1;
    q[qt++] = start;
    while (qh < qt) {
        int mi = q[qh++];
        const df_map *m = MAPS[mi];
        if (!strcmp(m->id, id)) return first[mi];
        for (int k = 0; k < m->nportals; k++) {
            const df_map *to = find_map(m->portals[k].to);
            if (!to) continue;
            int ti = -1;
            for (int j = 0; j < NM; j++) if (MAPS[j] == to) ti = j;
            if (ti < 0 || first[ti] != -2) continue;
            first[ti] = mi == start ? k : first[mi];
            q[qt++] = ti;
        }
    }
    return -1;
}

/* 目标在这张图上的像素位置（格子左上角）；没有返回 0 */
static int goal_pixel(int *x, int *y)
{
    goal_at g = goal_place();
    if (!g.map) return 0;
    /* 白盐湾、千层峡走不过去，得在落日镇车站上火车（route1 (4,1) 那个火车头） */
    if ((!strncmp(g.map, "hk_", 3) || !strncmp(g.map, "sz_", 3)) && strncmp(g.map, M->id, 3)) {
        g.map = "route1"; g.npc = g.talk = NULL; g.x = 4; g.y = 1;
    }
    if (strcmp(g.map, M->id)) {
        int k = route_portal(g.map);
        if (k < 0) { /* 走不过去：隔着一趟车，指这张图上的车站（白盐湾、千层峡回镇上） */
            static const char *const STOPS[] = {"hk.stop", "sz.stop", "route1.train"};
            for (int i = 0; i < DF_NOBJS; i++) {
                if (strcmp(DF_OBJS[i].map, M->id)) continue;
                for (int j = 0; j < 3; j++)
                    if (DF_OBJS[i].pc == story_find(STOPS[j])) { *x = DF_OBJS[i].x * TS; *y = DF_OBJS[i].y * TS; return 1; }
            }
            return 0;
        }
        *x = M->portals[k].x * TS;
        *y = M->portals[k].y * TS;
        return 1;
    }
    if (g.x >= 0) { *x = g.x * TS; *y = g.y * TS; return 1; }
    for (int i = 0; i < NA; i++) {
        if (!A[i].present) continue;
        const df_npc *n = &M->npcs[i];
        if ((g.npc && !strcmp(n->id, g.npc)) || (g.talk && n->talk && !strcmp(n->talk, g.talk))) {
            *x = A[i].px; *y = A[i].py;
            return 1;
        }
    }
    return 0;
}

/* 打开地图：把你在哪、目标在哪告诉地图界面 */
static void open_map(void)
{
    mv_info in = {MAPS, (int)(sizeof MAPS / sizeof MAPS[0]), M, S.at.x, S.at.y, -1, -1, NULL, -1, -1, NULL, 0};
    int gx, gy;
    if (goal_pixel(&gx, &gy)) { in.gx = gx / TS; in.gy = gy / TS; }
    goal_at g = goal_place();
    in.goal_map = g.map;
    if (g.map) {
        in.gmx = g.x; in.gmy = g.y;
        const df_map *gm = find_map(g.map);
        for (int i = 0; gm && g.x < 0 && i < gm->nnpcs; i++) { /* 目标是个人：照钟点表他这会儿站哪 */
            const df_npc *n = &gm->npcs[i];
            if (!((g.npc && !strcmp(n->id, g.npc)) || (g.talk && n->talk && !strcmp(n->talk, g.talk)))) continue;
            const df_sched *e = &n->plan[sched_index()];
            if (!e->away) { in.gmx = e->x; in.gmy = e->y; }
        }
    }
    in.goal_text = goal_text();
    in.far = (uint8_t)((game_flag(DF_FLAG_TRIP_SALTBAY) ? 1 : 0) | (game_flag(DF_FLAG_TRIP_RIFT) ? 2 : 0));
    S.plen = S.pidx = 0; /* 看地图前要去的地方不算了 */
    S.talk = -1;
    S.sign = NULL;
    S.goal_portal = -1;
    mv_open(&in);
}

static void goal_arrow(int px, int py, int dir, int bob)
{
    uint16_t c = DF_RGB(255, 140, 50), sh = DF_RGB(255, 250, 235);
    for (int pass = 0; pass < 2; pass++)
        for (int r = 0; r < 6; r++) { /* 先画一圈白边，再画橙色 */
            int len = 11 - r * 2 + (pass ? 0 : 2), o = r + bob - (pass ? 0 : 1);
            uint16_t col = pass ? c : sh;
            if (len <= 0) continue;
            if (dir == DIR_UP) gfx_rect(px - len / 2, py - 2 - o, len, 1, col);
            if (dir == DIR_DOWN) gfx_rect(px - len / 2, py + 2 + o, len, 1, col);
            if (dir == DIR_LEFT) gfx_rect(px - 2 - o, py - len / 2, 1, len, col);
            if (dir == DIR_RIGHT) gfx_rect(px + 2 + o, py - len / 2, 1, len, col);
        }
}

static void draw_goal_hint(int cx, int cy)
{
    int gx, gy;
    if (!goal_pixel(&gx, &gy)) return;
    if (abs(gx - S.px) + abs(gy - S.py) <= TS) return; /* 已经到跟前了 */
    int bob = ((S.anim_ms / 140) & 3) == 0 ? 0 : ((S.anim_ms / 140) & 3) == 2 ? 3 : 1;
    int sx = gx + TS / 2 - cx, sy = gy - cy - 22; /* 头顶上 */
    if (sx >= 8 && sx <= DF_W - 8 && sy >= 4 && sy <= DF_H - 8) {
        goal_arrow(sx, sy, DIR_DOWN, bob);
        return;
    }
    /* 不在屏上：从屏幕中间朝目标连一条线，跟屏幕边（留点边）相交的地方放一个圆牌，箭头朝外 */
    int ox = DF_W / 2, oy = (DF_H + 20) / 2;
    int dx = gx + TS / 2 - cx - ox, dy = gy + TS / 2 - cy - oy;
    if (!dx && !dy) return;
    int hx = DF_W / 2 - 14, hy = (DF_H - 20) / 2 - 14; /* 半宽、半高 */
    int dir, ex, ey;
    if ((long)abs(dx) * hy >= (long)abs(dy) * hx) { /* 先碰到左右边 */
        dir = dx > 0 ? DIR_RIGHT : DIR_LEFT;
        ex = ox + (dx > 0 ? hx : -hx);
        ey = oy + dy * hx / abs(dx);
    } else {
        dir = dy > 0 ? DIR_DOWN : DIR_UP;
        ey = oy + (dy > 0 ? hy : -hy);
        ex = ox + dx * hy / abs(dy);
    }
    gfx_glow(ex, ey, 12, DF_RGB(40, 22, 10), 150);
    gfx_rect_a(ex - 8, ey - 8, 17, 17, DF_RGB(60, 34, 16), 170);
    int ax = ex - (dir == DIR_RIGHT ? 6 : dir == DIR_LEFT ? -6 : 0), ay = ey - (dir == DIR_DOWN ? 6 : dir == DIR_UP ? -6 : 0);
    goal_arrow(ax, ay, dir, bob / 2);
}

/* 出口叫什么：同一片地方（地名「·」前面一样）就说「·」后面的小地名，换了地方就说大地名 */
static void exit_name(const df_map *to, char *out, int cap)
{
    const char *d1 = strstr(to->name, " · "), *d0 = strstr(M->name, " · ");
    int a1 = d1 ? (int)(d1 - to->name) : (int)strlen(to->name);
    int a0 = d0 ? (int)(d0 - M->name) : (int)strlen(M->name);
    const char *s = to->name;
    int n = a1;
    int same = d1 && a0 == a1 && !strncmp(M->name, to->name, (size_t)a1);
    /* 这张图有两个出口通往同一个地名开头的不同地方（酒窖上去，一个车站前街、一个合院）：也写后半截才分得清 */
    for (int k = 0; !same && d1 && k < M->nportals; k++) {
        const char *o = M->portals[k].to;
        if (!strcmp(o, to->id)) continue;
        const df_map *om = find_map(o);
        if (om && !strncmp(om->name, to->name, (size_t)a1) && om->name[a1] == ' ') same = 1;
    }
    if (same) { s = d1 + 4; n = (int)strlen(s); } /* " · " 是 4 字节 */
    if (n > cap - 1) n = cap - 1;
    memcpy(out, s, (size_t)n);
    out[n] = 0;
}

static void arrow(int px, int py, int dir, int bob)
{
    uint16_t c = DF_RGB(255, 236, 150), sh = DF_RGB(70, 40, 20);
    for (int r = 0; r < 5; r++) { /* 三角箭头，尖朝 dir */
        int len = 9 - r * 2, o = r + bob;
        for (int pass = 0; pass < 2; pass++) {
            uint16_t col = pass ? c : sh;
            int d = pass ? 0 : 1;
            if (dir == DIR_UP) gfx_rect(px - len / 2 + d, py - 2 - o + d, len, 1, col);
            if (dir == DIR_DOWN) gfx_rect(px - len / 2 + d, py + 2 + o + d, len, 1, col);
            if (dir == DIR_LEFT) gfx_rect(px - 2 - o + d, py - len / 2 + d, 1, len, col);
            if (dir == DIR_RIGHT) gfx_rect(px + 2 + o + d, py - len / 2 + d, 1, len, col);
        }
    }
}

/* 出入口朝哪：地图边上的朝外；不在边上的是门口，返回 0 */
static int portal_edge(const df_portal *p, int *dir)
{
    if (p->y == 0) *dir = DIR_UP;
    else if (p->y == M->h - 1) *dir = DIR_DOWN;
    else if (p->x == 0) *dir = DIR_LEFT;
    else if (p->x == M->w - 1) *dir = DIR_RIGHT;
    else { *dir = p->y > M->h / 2 && M->interior ? DIR_DOWN : DIR_UP; return 0; }
    return 1;
}

/* 挨着的几格通同一个地方算一组：k 是这组第一格，n 是格数 */
static void portal_group(int i, int *k0, int *n0)
{
    const df_portal *p = &M->portals[i];
    int k = i, n = 0;
    while (k > 0 && !strcmp(M->portals[k - 1].to, p->to) && abs(M->portals[k - 1].x - M->portals[k].x) + abs(M->portals[k - 1].y - M->portals[k].y) == 1) k--;
    while (k + n < M->nportals && !strcmp(M->portals[k + n].to, p->to) && (n == 0 || abs(M->portals[k + n].x - M->portals[k + n - 1].x) + abs(M->portals[k + n].y - M->portals[k + n - 1].y) == 1)) n++;
    *k0 = k;
    *n0 = n;
}

/* 出入口一呼一吸地亮：0..64 */
static int exit_pulse(void)
{
    int t = (int)(S.anim_ms / 25 % 128);
    return t < 64 ? t : 127 - t;
}

/* 地上画一个 V 形的箭头纹，尖朝 dir，(x,y) 是尖 */
static void chevron(int x, int y, int dir, uint16_t c, int a)
{
    for (int k = 0; k < 5; k++) {
        if (dir == DIR_DOWN) { gfx_rect_a(x - k - 1, y - k, 2, 1, c, a); gfx_rect_a(x + k - 1, y - k, 2, 1, c, a); }
        if (dir == DIR_UP) { gfx_rect_a(x - k - 1, y + k, 2, 1, c, a); gfx_rect_a(x + k - 1, y + k, 2, 1, c, a); }
        if (dir == DIR_RIGHT) { gfx_rect_a(x - k, y - k - 1, 1, 2, c, a); gfx_rect_a(x - k, y + k - 1, 1, 2, c, a); }
        if (dir == DIR_LEFT) { gfx_rect_a(x + k, y - k - 1, 1, 2, c, a); gfx_rect_a(x + k, y + k - 1, 1, 2, c, a); }
    }
}

/* 门前的门垫：红褐色粗毯子，边上一圈深色 */
static void doormat(int x, int y)
{
    gfx_shade(x + 1, y + 1, 14, 9, 70);
    gfx_rect(x, y, 14, 9, DF_RGB(96, 44, 30));
    gfx_rect(x + 1, y + 1, 12, 7, DF_RGB(168, 78, 46));
    gfx_rect(x + 2, y + 3, 10, 1, DF_RGB(222, 150, 86));
    gfx_rect(x + 2, y + 5, 10, 1, DF_RGB(222, 150, 86));
}

/* 出入口地上的记号（画在地面之后、房子和鸭子之前），学星露谷让人一眼看出哪儿能走出去：
 * 地图边上的出口沿整排出口铺一条往里渐淡的暖光带，上面一串 V 字纹慢慢往外流；
 * 门口在门前能走的那格铺门垫和一圈暖光，像门里透出来的光（门那格被房子图盖着，只能铺在门前）。 */
static void draw_exit_ground(int cx, int cy)
{
    uint16_t warm = DF_RGB(255, 222, 130), white = DF_RGB(255, 250, 225);
    int pulse = exit_pulse();
    for (int i = 0; i < M->nportals; i++) {
        const df_portal *p = &M->portals[i];
        int dir, x = p->x * TS - cx, y = p->y * TS - cy;
        if (x < -48 || x > DF_W + 48 || y < -48 || y > DF_H + 48) continue;
        if (portal_edge(p, &dir)) {
            int a0 = 110 + pulse;
            for (int j = 0; j < 40; j++) { /* j 是离地图边几像素 */
                int a = a0 * (40 - j) / 40;
                if (dir == DIR_UP) gfx_rect_a(x, y + j, TS, 1, warm, a);
                if (dir == DIR_DOWN) gfx_rect_a(x, y + TS - 1 - j, TS, 1, warm, a);
                if (dir == DIR_LEFT) gfx_rect_a(x + j, y, 1, TS, warm, a);
                if (dir == DIR_RIGHT) gfx_rect_a(x + TS - 1 - j, y, 1, TS, warm, a);
            }
            /* V 字纹：每 16 像素一个，慢慢往地图边流，越靠里越淡 */
            int flow = (int)(S.anim_ms / 60 % 16);
            for (int m = 0; m < 3; m++) {
                int j = 40 - (m * 16 + flow) - 4; /* 离地图边几像素 */
                if (j < 2) continue;
                int a = 60 + 140 * (40 - j) / 40;
                /* 底下垫一道深色影子，白盐滩那种亮地上也看得清 */
                uint16_t ink = DF_RGB(92, 52, 24);
                if (dir == DIR_UP) chevron(x + 9, y + j + 1, DIR_UP, ink, a / 2);
                if (dir == DIR_DOWN) chevron(x + 9, y + TS - j, DIR_DOWN, ink, a / 2);
                if (dir == DIR_LEFT) chevron(x + j + 1, y + 9, DIR_LEFT, ink, a / 2);
                if (dir == DIR_RIGHT) chevron(x + TS - j, y + 9, DIR_RIGHT, ink, a / 2);
                if (dir == DIR_UP) chevron(x + 8, y + j, DIR_UP, white, a);
                if (dir == DIR_DOWN) chevron(x + 8, y + TS - 1 - j, DIR_DOWN, white, a);
                if (dir == DIR_LEFT) chevron(x + j, y + 8, DIR_LEFT, white, a);
                if (dir == DIR_RIGHT) chevron(x + TS - 1 - j, y + 8, DIR_RIGHT, white, a);
            }
        } else {
            static const int ORDER[4] = {DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT};
            for (int k = 0; k < 4; k++) {
                int d = ORDER[k], nx = p->x + DX[d], ny = p->y + DY[d];
                if (nx < 0 || ny < 0 || nx >= M->w || ny >= M->h || solid(nx, ny) || portal_at(nx, ny) >= 0) continue;
                int gx = nx * TS - cx, gy = ny * TS - cy;
                gfx_glow(gx + 8, gy + 6, 18, warm, 120 + pulse);
                /* 一组好几格（院门）只在每格门前各铺一块 */
                doormat(gx + 1, d == DIR_DOWN ? gy + 1 : gy + 4);
                break;
            }
        }
    }
}

/* 出口：地图边上的画一跳一跳的箭头朝外指；门口上头悬一个箭头往里指，门本身一呼一吸地亮。鸭子走近了写去哪儿。
 */
static void draw_exits(int cx, int cy)
{
    for (int i = 0; i < M->nportals; i++) {
        const df_portal *p = &M->portals[i];
        int dir, edge = portal_edge(p, &dir);
        if (!edge) { /* 门亮一下（门画在房子图上，要在房子之后画） */
            int x = p->x * TS - cx + 8, y = p->y * TS - cy + 4;
            if (x > -20 && x < DF_W + 20 && y > -20 && y < DF_H + 20)
                gfx_glow(x, y, 12, DF_RGB(255, 236, 170), 80 + exit_pulse());
        }
        /* 挨着的几格通同一个地方，只在中间那格画一个 */
        int k, n;
        portal_group(i, &k, &n);
        if (i != k + (n - 1) / 2) continue;
        int near = abs(S.at.x - p->x) + abs(S.at.y - p->y);
        int horiz = M->portals[k].y == M->portals[k + n - 1].y;
        int px = p->x * TS + (n % 2 == 0 && horiz ? TS / 2 : 0) + 8 - cx;
        int py = p->y * TS + (n % 2 == 0 && !horiz ? TS / 2 : 0) + 8 - cy;
        if (!edge) py -= dir == DIR_UP ? 18 : -10; /* 门口：箭头悬在门上头往里指 */
        /* 门在屏幕最上面，箭头和名字会被目标条盖住：挪到门底下，箭头朝上指门 */
        int beside = 0;
        if (!edge && dir == DIR_UP && py < 26) { dir = DIR_DOWN; py += 28; beside = 1; }
        int bob = ((S.anim_ms / 160) & 3) == 0 ? 0 : ((S.anim_ms / 160) & 3) == 2 ? 2 : 1;
        if (px < -8 || px > DF_W + 8 || py < -8 || py > DF_H + 8) continue; /* 不在屏上 */
        arrow(px, py, edge ? dir : (dir == DIR_UP ? DIR_DOWN : DIR_UP), bob);
        if (!edge && near > 6) continue; /* 地图边上的出口一直写去哪儿；门口走近了才写 */
        const df_map *to = find_map(p->to);
        if (!to) continue;
        char nm[48];
        exit_name(to, nm, sizeof nm);
        int w = text_width(nm, -1);
        int lx = dir == DIR_LEFT && edge ? px + 8 : dir == DIR_RIGHT && edge ? px - 8 - w : px - w / 2;
        int ly = !edge ? (dir == DIR_UP ? py - 22 : py + 8) : dir == DIR_UP ? py + 8 : dir == DIR_DOWN ? py - 22 : py - 7;
        if (beside) { lx = px + 10; ly = py - 4; } /* 名字放箭头右边，别压着鸭子 */
        if (lx < 2) lx = 2;
        if (lx + w > DF_W - 2) lx = DF_W - 2 - w;
        if (ly < 2) ly = 2;
        if (ly > DF_H - 16) ly = DF_H - 16;
        gfx_rect_a(lx - 3, ly, w + 6, 15, DF_RGB(40, 24, 12), 170);
        text_draw_shadow(lx, ly + 1, nm, -1, DF_RGB(255, 236, 150), DF_RGB(70, 40, 20), -1);
    }
}

static int dbg_nohud; /* 拼整图时不画钟和目标条 */
static void render(void)
{
    int cx = S.cam_x, cy = S.cam_y;
    uint32_t f = S.anim_ms / 17; /* 原版的帧号 */
    if (bs_active()) { bs_draw(); goto fade; } /* 对战盖满全屏，地图不用画 */
    if (S.cine) { cine_draw(); return; } /* 开场是立体沙盘，不画地图 */
    if (mv_active()) { mv_draw(S.anim_ms); return; }
    if (dex_active()) { dex_draw(S.anim_ms); return; }
    gfx_clear(M->void_c);
    terr_ground(M, cx, cy, f);
    draw_exit_ground(cx, cy);

    /* 地面小物件：出货箱、旁边的木桩 */
    if (!strcmp(M->id, "route1")) {
        gfx_blit(&img_tiles_props_sheet, 80, 0, 32, 24, 7 * TS - cx - 4, 19 * TS - cy - 8, 0);
        gfx_blit(&img_tiles_props_sheet, 64, 64, 16, 16, 6 * TS - cx, 19 * TS - cy, 0);
        /* 围栏里三只小恐龙，一上一下地晃；挑走的那只不在了 */
        for (int i = 0; i < 3; i++) {
            if (G.starter == i) continue; /* DF_SP_PARASAUR、SPINO、TAPEJARA 正好是 0、1、2 */
            int dx = STARTERS[i].x, dy = STARTERS[i].y;
            int bob = (int)(((f + (uint32_t)dx * 7) >> 4) % 2);
            gfx_shade(dx * TS - cx + 2, dy * TS - cy + 12, 12, 3, 56);
            gfx_blit_scaled(&img_dinos_dinos_early, STARTERS[i].col * 64, 0, 64, 64,
                            dx * TS - cx - 4, dy * TS - cy - 6 + bob, 24, 24);
        }
    }

    /* 点过的格子闪一下 */
    if (S.mark_x >= 0 && S.mark_ms < 500 && ((S.mark_ms / 100) & 1) == 0) {
        uint16_t c = blocked(S.mark_x, S.mark_y) ? DF_RGB(230, 70, 60) : DF_RGB(255, 240, 160);
        int x = S.mark_x * TS - cx, y = S.mark_y * TS - cy;
        gfx_rect(x, y, TS, 1, c);
        gfx_rect(x, y + TS - 1, TS, 1, c);
        gfx_rect(x, y, 1, TS, c);
        gfx_rect(x + TS - 1, y, 1, TS, c);
    }

    static drawable list[320];
    int n = 0;
    int ns = terr_sprites(M, cx, cy, f, SPR, (int)(sizeof SPR / sizeof SPR[0]));
    for (int i = 0; i < ns; i++) list[n++] = (drawable){SPR[i].sort, D_SPRITE, (uint16_t)i};
    for (int i = 0; i < M->nhouses; i++)
        list[n++] = (drawable){(M->houses[i].y + M->houses[i].h - 1) * TS + 6, D_HOUSE, (uint8_t)i};
    for (int i = 0; i < M->nprop_trees; i++)
        list[n++] = (drawable){(M->prop_trees[i].y + 1) * TS, D_PROPTREE, (uint8_t)i};
    for (int i = 0; i < M->nlamps; i++)
        list[n++] = (drawable){M->lamps[i].y * TS + 10, D_LAMP, (uint8_t)i};
    for (int i = 0; i < NA; i++)
        if (A[i].present && !(S.cine && (CUTS[S.cine - 1].dinos == 1 || CUTS[S.cine - 1].dinos == 2))) list[n++] = (drawable){A[i].py + 15, D_NPC, (uint8_t)i};
    if (!S.cine || CUTS[S.cine - 1].duck) list[n++] = (drawable){S.py + 15, D_PLAYER, 0};
    /* 插入排序；同一高度按加入顺序 */
    for (int i = 1; i < n; i++) {
        drawable d = list[i];
        int j = i - 1;
        while (j >= 0 && list[j].sort > d.sort) { list[j + 1] = list[j]; j--; }
        list[j + 1] = d;
    }
    for (int i = 0; i < n; i++) draw_one(&list[i]);

    /* 树冠在最上层，鸭子走到后面时变半透明 */
    for (int i = 0; i < M->nprop_trees; i++) {
        const df_xy *t = &M->prop_trees[i];
        int a = behind(t->x, t->y, 18, 36, 2) ? 107 : 255;
        gfx_blit_a(&img_tiles_props_sheet, 0, 0, 32, 28, t->x * TS - cx - 8, (t->y + 1) * TS - cy - 44, 0, a);
    }
    terr_front(M, cx, cy, S.px, S.py, S.minute);

    /* 镇民头上的小表情 */
    for (int i = 0; i < NA; i++) {
        const actor *a = &A[i];
        if (!a->present || a->bubble_icon < 0) continue;
        int by = a->py - cy - 30 + (((S.anim_ms / 175) & 3) == 1 ? -1 : ((S.anim_ms / 175) & 3) == 3 ? 1 : 0);
        gfx_blit(&img_ui_hud_icons, a->bubble_icon * 16, 0, 16, 16, a->px - cx, by, 0);
    }
    if (S.bubble_icon >= 0)
        gfx_blit(&img_ui_hud_icons, S.bubble_icon * 16, 0, 16, 16, S.px - cx, S.py - cy - 30, 0);

    terr_light(M, cx, cy, f, S.minute);
    if (night_lit()) {
        uint16_t warm = DF_RGB(255, 206, 110);
        for (int i = 0; i < M->nlamps; i++) {
            const df_xy *l = &M->lamps[i];
            gfx_glow(l->x * TS - cx + 8, l->y * TS - cy - 12, 26, DF_RGB(255, 220, 120), 77);
            gfx_glow(l->x * TS - cx + 8, l->y * TS - cy + 8, 42, warm, 72);
        }
    }

    /* 飘叶 */
    for (int i = 0; i < 16 && !M->interior; i++)
        if (S.leaf[i].life > 0)
            gfx_rect(S.leaf[i].x / 16 - cx, S.leaf[i].y / 16 - cy, 2, 1, DF_RGB(124, 184, 84));

    draw_exits(cx, cy);
    if (!dbg_nohud && !dlg_active() && !story_active()) draw_goal_hint(cx, cy);
    if (!dbg_nohud) {
        draw_clock();
        draw_goal();
        draw_place();
        draw_recap();
        if (!dlg_active() && !story_active() && !menu_active() && !reward_active()) { /* 压在地名牌上面，一直点得到 */
            mv_button_draw(MAP_BTN_X, MAP_BTN_Y);
            dex_button_draw(MAP_BTN_X, DEX_BTN_Y);
        }
        if (S.saved_ms) { /* 左下角亮一下「已存档」 */
            int a = S.saved_ms > 300 ? 200 : (int)S.saved_ms * 200 / 300;
            gfx_rect_a(3, DF_H - 18, 46, 15, DF_RGB(60, 36, 20), a);
            if (a > 120) text_draw(7, DF_H - 18, "已存档", -1, DF_RGB(255, 244, 222), -1);
        }
    }
    dlg_draw();
    story_draw();
    if (S.folk_menu >= 0) menu_draw();
    reward_draw();

fade:
    /* 黑屏过场：前一半变黑，后一半亮回来 */
    if (S.fade_ms) {
        int half = S.fade_newday ? 900 : 300, t = (int)S.fade_ms;
        int a = t < half ? t * 256 / half : (2 * half - t) * 256 / half;
        if (a > 0) gfx_shade(0, 0, DF_W, DF_H, a > 255 ? 255 : a);
    }
}

/* 测试用：相机摆在 (cx,cy) 像素画一帧（拼整张地图的大图用） */
void df_debug_render_at(int cx, int cy, uint16_t *fb)
{
    title_skip();
    gfx_target(fb);
    S.cam_x = cx;
    S.cam_y = cy;
    dbg_nohud = 1;
    render();
    dbg_nohud = 0;
}
void df_debug_map_size(int *w, int *h) { *w = M->w * TS; *h = M->h * TS; }
int df_debug_solid(int x, int y) { return solid(x, y); }

/* 这一格要不要裂、裂哪几段（另一个年代由 diorama.c 照这几段画进去） */
static void cine_alt_bands(void)
{
    const cine_cut *c = &CUTS[S.cine - 1];
    nband = 0;
    rift_w = 0;
    dio_spans = 0;
    if (!c->dio || !c->dalt) return;
    if (c->glitch == 3) rift_w = S.cine_ms < CINE_FADE ? 0 : (int)(S.cine_ms - CINE_FADE) / 70 > 46 ? 46 : (int)(S.cine_ms - CINE_FADE) / 70;
    else glitch_bands(glitch_now());
    if (rift_w < 2) rift_w = 0;
    dio_glitch_rows();
}

/* 点哪儿都有反馈：手指按下的地方冒一圈小水波（标题、地图、对战、菜单都一样） */
static struct { int on, x, y; uint32_t t; } RIP[3];
static int rip_down;
static void ripple_feed(uint32_t dt, const df_touch *t)
{
    int down = t && t->down;
    if (down && !rip_down)
        for (int i = 0; i < 3; i++) if (!RIP[i].on) { RIP[i].on = 1; RIP[i].x = t->x; RIP[i].y = t->y; RIP[i].t = 0; break; }
    rip_down = down;
    for (int i = 0; i < 3; i++) if (RIP[i].on && (RIP[i].t += dt) > 260) RIP[i].on = 0;
}
static void ripple_draw(void)
{
    static const int8_t CS[16] = {16, 15, 11, 6, 0, -6, -11, -15, -16, -15, -11, -6, 0, 6, 11, 15};
    for (int i = 0; i < 3; i++) {
        if (!RIP[i].on) continue;
        int t = (int)RIP[i].t, r = 3 + t * 9 / 260, a = 220 - t * 220 / 260;
        for (int k = 0; k < 16; k++)
            gfx_rect_a(RIP[i].x + CS[k] * r / 16 - 1, RIP[i].y + CS[(k + 4) & 15] * r / 16 - 1, 2, 2, DF_RGB(255, 250, 230), a);
    }
}

void df_frame(uint32_t dt_ms, const df_touch *touch, uint16_t *fb)
{
    if (dt_ms > 100) dt_ms = 100; /* 卡了一下别让鸭子瞬移 */
    gfx_target(fb);
    ripple_feed(dt_ms, touch);
    if (title_active()) {
        int r = title_update(dt_ms, touch);
        if (r == TITLE_NEW) new_game();
        else if (r == TITLE_CONTINUE) continue_game();
        else { title_draw(); ripple_draw(); return; }
    }
    S.saved_ms = S.saved_ms > dt_ms ? S.saved_ms - dt_ms : 0;
    if (!S.fade_ms && !story_active() && !dlg_active()) S.recap_ms = S.recap_ms > dt_ms ? S.recap_ms - dt_ms : 0;
    update(dt_ms, touch);
    autosave();
    if (S.cine) {
        cine_camera();
        cine_alt_bands();
    } else camera();
    render();
    ripple_draw();
}
