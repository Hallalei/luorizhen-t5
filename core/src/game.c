/* 游戏进度，见 df_game.h */
#include "df_game.h"
#include "df_story.h"
#include <string.h>

df_game G;

void game_new(void)
{
    memset(&G, 0, sizeof G);
    G.starter = DF_NONE;
    G.next_uid = 1;
    G.seed = 20261124;
    G.money = 500;
}

int game_flag(int f) { return f >= 0 && f < DF_NFLAGS && (G.flags[f >> 3] >> (f & 7) & 1); }
void game_set(int f) { if (f >= 0 && f < DF_NFLAGS) G.flags[f >> 3] |= (uint8_t)(1 << (f & 7)); }
int game_beaten(int t) { return t >= 0 && t < DF_NTRAINERS && (G.beaten[t >> 3] >> (t & 7) & 1); }
void game_beat(int t) { if (t >= 0 && t < DF_NTRAINERS) G.beaten[t >> 3] |= (uint8_t)(1 << (t & 7)); }
int game_badge(int b) { return b >= 0 && b < DF_NBADGES && (G.badges >> b & 1); }

int game_nbadges(void)
{
    int n = 0;
    for (int b = 0; b < DF_NBADGES; b++) n += game_badge(b);
    return n;
}

int game_flag_named(const char *name)
{
    if (!name) return 0;
    if (!strncmp(name, "badge_", 6)) {
        for (int b = 0; b < DF_NBADGES; b++)
            if (!strcmp(DF_BADGES[b].id, name + 6)) return game_badge(b);
        return 0;
    }
    if (!strncmp(name, "tr_", 3)) {
        for (int t = 0; t < DF_NTRAINERS; t++)
            if (!strcmp(DF_TRAINERS[t].id, name + 3)) return game_beaten(t);
        return 0;
    }
    for (int f = 0; f < DF_NFLAGS; f++)
        if (!strcmp(DF_FLAG_NAMES[f], name)) return game_flag(f);
    return 0;
}

int game_grow_form(int sp, int level)
{
    if (DF_SPECIES[sp].legend) return 3;
    return level >= 22 ? 3 : level >= 14 ? 2 : level >= 8 ? 1 : 0;
}

static int bit(const uint8_t *b, int i) { return i >= 0 && i < DF_NSPECIES && (b[i >> 3] >> (i & 7) & 1); }
int game_seen(int sp) { return bit(G.seen, sp); }
int game_caught(int sp) { return bit(G.caught, sp); }
void game_mark_seen(int sp) { if (sp >= 0 && sp < DF_NSPECIES) G.seen[sp >> 3] |= (uint8_t)(1 << (sp & 7)); }
void game_mark_caught(int sp)
{
    if (sp < 0 || sp >= DF_NSPECIES) return;
    game_mark_seen(sp);
    G.caught[sp >> 3] |= (uint8_t)(1 << (sp & 7));
}

int game_add_dino(int sp, int level)
{
    df_dino d = df_make_dino(sp, level, game_grow_form(sp, level), DF_NONE, DF_NONE);
    d.uid = G.next_uid++;
    game_mark_caught(sp);
    if (G.nparty < DF_PARTY_MAX) { G.party[G.nparty++] = d; return 1; }
    if (G.nbox < DF_BOX_MAX) G.box[G.nbox++] = d;
    return 0;
}

void game_heal(void)
{
    for (int i = 0; i < G.nparty; i++) {
        df_dino *d = &G.party[i];
        d->hp = (uint16_t)df_stats_of(d).hp;
        d->status = DF_NONE;
        d->status_turns = 0;
        d->en = df_make_dino(d->sp, d->level, d->form, d->br, d->arch).en; /* 元气照新的一只回满 */
    }
}

int game_can_fight(void)
{
    for (int i = 0; i < G.nparty; i++)
        if (G.party[i].hp > 0) return 1;
    return 0;
}
