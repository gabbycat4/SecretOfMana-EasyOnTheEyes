/* glide.c: the picture between two steps of the game (glide.h). */
#include "eyes/glide.h"

#include <stdlib.h>
#include <string.h>

#include "nshvc/nshvc.h"

enum { JUMP_DOTS = 16, RING_JUMP_DOTS = 40, KEPT = 3 };         /* the ring's things come flying in */

static GlideStep steps[KEPT];           /* the newest is steps[newest], the one before it follows, and so round */
static int newest, known;
static u64 step_number;
static bool on;
static s32 back;                        /* how far from the last step back to the one before, in 256ths of the way */

static GlideStep *step_ago(int ago) { return &steps[(newest + ago) % KEPT]; }

bool glide_wanted(void)
{
    static int asked = -1;

    if (asked < 0) {
        const char *word = getenv("SOM_GLIDE");

        asked = word == NULL || strcmp(word, "0") != 0;
    }
    return asked != 0;
}

void glide_forget(void) { known = 0; }

bool glide_asks(void) { return known == 0 || nshvc_updates() != step_number; }

/* The shorter way round. */
static s32 round_way(s32 way, s32 all)
{
    if (all <= 0)
        return way;
    way = (way % all + all) % all;
    return way >= all / 2 ? way - all : way;
}

static bool is_further(GlideWay way, int dots) { return abs(way.x) > dots * GLIDE_PARTS || abs(way.y) > dots * GLIDE_PARTS; }
static bool is_jump(GlideWay way) { return is_further(way, JUMP_DOTS); }

static bool of_one_place(const GlideStep *one, const GlideStep *other)
{
    return one->glides && other->glides && one->scene == other->scene;
}

/* Whoever flickers is drawn in every other step only. In the one between he was half way. */
static void fill_in(void)
{
    const GlideStep *last = step_ago(0), *older = step_ago(2);
    GlideStep *before = step_ago(1);

    if (known < KEPT || !of_one_place(last, before) || !of_one_place(before, older))
        return;
    for (int i = 1; i < FIGURES; i++) {
        const GlideWay way = { older->figure[i].x - last->figure[i].x, older->figure[i].y - last->figure[i].y };

        if (!last->there[i] || before->there[i] || !older->there[i] || is_jump(way))
            continue;
        before->there[i] = true;
        before->figure[i] = (GlideWay){ last->figure[i].x + way.x / 2, last->figure[i].y + way.y / 2 };
    }
}

void glide_step(const GlideStep *step)
{
    newest = (newest + KEPT - 1) % KEPT;
    *step_ago(0) = *step;
    step_number = nshvc_updates();
    if (known < KEPT)
        known++;
    fill_in();
}

static GlideWay layer_way(int layer)
{
    const GlideStep *last = step_ago(0), *before = step_ago(1);

    return (GlideWay){ round_way(before->layer[layer].x - last->layer[layer].x, last->round[layer].x),
                       round_way(before->layer[layer].y - last->layer[layer].y, last->round[layer].y) };
}

static bool layer_goes(int layer)
{
    return step_ago(0)->wide[layer] == step_ago(1)->wide[layer] && !is_jump(layer_way(layer));
}

/* So much of a way as is still to go. Rounded the same whichever way it leads: the ground and who stands on it go opposite ways on the screen,
   and have to go alike. */
static s32 part_of(s32 way)
{
    s32 much = (abs(way) * back + GLIDE_PARTS / 2) / GLIDE_PARTS;

    return way < 0 ? -much : much;
}

void glide_start(float between)
{
    const GlideStep *last = step_ago(0);

    on = glide_wanted() && known > 0 && last->glides;
    back = 0;
    if (on && known > 1 && of_one_place(last, step_ago(1)) && layer_goes(last->ground))
        back = between <= 0 ? GLIDE_PARTS : between >= 1 ? 0 : (s32)((1 - between) * GLIDE_PARTS + 0.5f);
}

bool glide_on(void) { return on; }

GlideWay glide_layer(int layer)
{
    GlideWay way, even;

    if (!on)
        return (GlideWay){ 0, 0 };
    even = step_ago(0)->layer_even[layer];
    if (back == 0 || !layer_goes(layer))
        return even;
    way = layer_way(layer);
    return (GlideWay){ even.x + part_of(way.x), even.y + part_of(way.y) };
}

GlideWay glide_figure(int figure)
{
    const GlideStep *last = step_ago(0), *before = step_ago(1);
    GlideWay under, way, even;

    if (!on)
        return (GlideWay){ 0, 0 };
    even = last->figure_even[figure];
    if (back == 0)
        return even;
    under = layer_way(last->ground);
    way = figure >= FIGURES_WANDERING ? (GlideWay){ 0, 0 } : (GlideWay){ -under.x, -under.y };
    if (figure != 0 && last->there[figure] && before->there[figure]) {
        const GlideWay own = { before->figure[figure].x - last->figure[figure].x, before->figure[figure].y - last->figure[figure].y };

        if (!is_further((GlideWay){ own.x - way.x, own.y - way.y }, figure >= FIGURES_RING ? RING_JUMP_DOTS : JUMP_DOTS))
            way = own;
    }
    return (GlideWay){ even.x + part_of(way.x), even.y + part_of(way.y) };
}

GlideHead glide_head(int hero)
{
    GlideHead now = step_ago(0)->head[hero];
    const GlideHead *before = &step_ago(1)->head[hero];

    now.there = on && now.there;
    if (!now.there)
        return now;
    if (back != 0 && before->there) {
        now.soft.x += part_of(before->soft.x - now.soft.x);
        now.soft.y += part_of(before->soft.y - now.soft.y);
    }
    now.soft.x -= now.pose.x;
    now.soft.y -= now.pose.y;
    return now;
}
