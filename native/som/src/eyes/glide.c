/* glide.c: the picture between two steps of the game (glide.h). */
#include "eyes/glide.h"

#include <math.h>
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

float glide_speed(void)
{
    const GlideStep *last = step_ago(0);
    GlideWay way;

    if (known < 2 || !of_one_place(last, step_ago(1)) || !layer_goes(last->ground))
        return 0;
    way = layer_way(last->ground);
    return hypotf((float)way.x, (float)way.y) / GLIDE_PARTS;
}

bool glide_on(void) { return on; }

/* ---- on whole pixels of the window ---- */

static float pixels_across = 1, pixels_down = 1;        /* of the window for a dot */

void glide_pixels(float across, float down)
{
    pixels_across = across > 0 ? across : 1;
    pixels_down = down > 0 ? down : 1;
}

static s32 to_pixel(s32 at, float pixels) { return (s32)lroundf(roundf((float)at * pixels / GLIDE_PARTS) * GLIDE_PARTS / pixels); }

/* Where a layer is between the two steps. */
static GlideWay layer_between(int layer)
{
    const GlideStep *last = step_ago(0);
    GlideWay at = last->layer[layer];

    if (back != 0 && layer_goes(layer)) {
        const GlideWay way = layer_way(layer);

        at.x += part_of(way.x);
        at.y += part_of(way.y);
    }
    return at;
}

static GlideWay on_pixels(GlideWay at) { return (GlideWay){ to_pixel(at.x, pixels_across), to_pixel(at.y, pixels_down) }; }

GlideWay glide_layer(int layer)
{
    const GlideStep *last = step_ago(0);
    GlideWay at;

    if (!on)
        return (GlideWay){ 0, 0 };
    at = on_pixels(layer_between(layer));
    return (GlideWay){ at.x - last->layer[layer].x + last->layer_even[layer].x, at.y - last->layer[layer].y + last->layer_even[layer].y };
}

/* By how much the ground is drawn aside for the pixels' sake: who stands on it goes with it. */
static GlideWay ground_aside(void)
{
    const GlideWay at = layer_between(step_ago(0)->ground), drawn = on_pixels(at);

    return (GlideWay){ at.x - drawn.x, at.y - drawn.y };
}

static bool is_near(s32 one, s32 other) { return abs(one - other) <= 2; }

GlideWay glide_figure(int figure)
{
    const GlideStep *last = step_ago(0), *before = step_ago(1);
    GlideWay under = { 0, 0 }, way, even;

    if (!on)
        return (GlideWay){ 0, 0 };
    even = last->figure_even[figure];
    if (known > 1 && of_one_place(last, before) && layer_goes(last->ground))
        under = layer_way(last->ground);
    way = figure >= FIGURES_WANDERING ? (GlideWay){ 0, 0 } : (GlideWay){ -under.x, -under.y };
    if (known > 1 && figure != 0 && last->there[figure] && before->there[figure]) {
        const GlideWay own = { before->figure[figure].x - last->figure[figure].x, before->figure[figure].y - last->figure[figure].y };

        if (!is_further((GlideWay){ own.x - way.x, own.y - way.y }, figure >= FIGURES_RING ? RING_JUMP_DOTS : JUMP_DOTS))
            way = own;
    }
    if (is_near(way.x, -under.x) && is_near(way.y, -under.y)) {
        const GlideWay aside = ground_aside();

        even.x += aside.x;
        even.y += aside.y;
    }
    return back == 0 ? even : (GlideWay){ even.x + part_of(way.x), even.y + part_of(way.y) };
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
