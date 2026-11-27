/* 存档，见 df_save.h */
#include "df_save.h"
#include <string.h>

#define MAGIC 0x56534644u /* "DFSV" */
#define VERSION 1          /* df_game 或 df_place 改了样子就加一，旧档不认 */

typedef struct {
    uint32_t magic, version, size, counter, crc;
} hdr;

typedef struct {
    hdr h;
    df_game g;
    df_place p;
} blob;

static const df_platform *PF;
static blob B; /* 放静态区，不占栈 */

void save_bind(const df_platform *pf) { PF = pf; }

static uint32_t crc32(const uint8_t *d, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}

static uint32_t body_crc(const blob *b) { return crc32((const uint8_t *)&b->g, sizeof *b - sizeof b->h); }

/* 读第 slot 份，对得上返回计数（从 1 起），不对返回 0 */
static uint32_t load_slot(int slot, blob *b)
{
    if (!PF || !PF->save_read) return 0;
    if (PF->save_read(slot, b, sizeof *b) != (int)sizeof *b) return 0;
    if (b->h.magic != MAGIC || b->h.version != VERSION || b->h.size != sizeof *b) return 0;
    if (b->h.crc != body_crc(b)) return 0;
    return b->h.counter;
}

/* 挑新的那份读进 B，返回它是第几份，-1 没有 */
static int load_best(void)
{
    static blob other;
    uint32_t c0 = load_slot(0, &B);
    uint32_t c1 = load_slot(1, &other);
    if (!c0 && !c1) return -1;
    if (c1 > c0) { B = other; return 1; }
    if (!c0) return -1;
    load_slot(0, &B); /* B 可能被别的读坏了，重读一遍 */
    return 0;
}

int save_peek(df_place *out)
{
    if (load_best() < 0) return 0;
    if (out) *out = B.p;
    return 1;
}

int save_read(df_place *p)
{
    if (load_best() < 0) return 0;
    G = B.g;
    *p = B.p;
    return 1;
}

int save_write(const df_place *p)
{
    if (!PF || !PF->save_write) return 0;
    int cur = load_best();
    uint32_t counter = cur >= 0 ? B.h.counter + 1 : 1;
    int slot = cur == 0 ? 1 : 0; /* 写另一份 */
    memset(&B, 0, sizeof B);
    B.g = G;
    B.p = *p;
    B.h.magic = MAGIC;
    B.h.version = VERSION;
    B.h.size = sizeof B;
    B.h.counter = counter;
    B.h.crc = body_crc(&B);
    return PF->save_write(slot, &B, sizeof B) == (int)sizeof B;
}
