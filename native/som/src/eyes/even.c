/* even.c: where everybody and the ground are shown (even.h). */
#include "eyes/even.h"

#include <math.h>
#include <stdlib.h>

#include "engine/map_run.h"
#include "engine/map_parts.h"
#include "engine/map_rooms.h"
#include "engine/map_view.h"
#include "engine/objects.h"
#include "eyes/comfort.h"
#include "system/state.h"
#include "system/step.h"
#include "video/video.h"

enum { KEPT = 32, PEOPLE_MOST = 16, STAIRS_TURN = 8, PEOPLE_FRAMES = 12, JUMP = 16 * GLIDE_PARTS };
enum { PEOPLE_BEHIND = 7 * GLIDE_PARTS / 2 };           /* the most that somebody is shown behind his place */
enum { WHOLE = 16, LESS = 2 };          /* frames are counted in 16ths. Fewer come so slowly that nobody sees the way being made good */

/* The places of one of them. */
typedef struct Track {
    GlideWay at[KEPT];                  /* in the last frames, the newest first */
    bool known;
    u16 frames;                         /* so many are taken together, in 16ths: the last one counts for a part */
    u8 wanted_less;                     /* frames for which fewer were wanted */
    GlideWay aside;                     /* what comes of it */
} Track;

static KEEP Track people[ACTORS];
static KEEP Track layers[LAYERS];
static KEEP u32 scene;

static s32 short_way(s32 way, s32 round)
{
    if (round <= 0)
        return way;
    way = (way % round + round) % round;
    return way >= round / 2 ? way - round : way;
}

static void track_forget(Track *t) { *t = (Track){ .frames = WHOLE }; }

/* More frames are taken one by one; fewer only when all that are kept are of the new way of going, and by small parts. */
static void go_to(Track *t, int wanted)
{
    wanted *= WHOLE;
    if (t->frames <= wanted) {
        t->wanted_less = 0;
        t->frames = (u16)(t->frames + WHOLE < wanted ? t->frames + WHOLE : wanted);
    } else if (t->wanted_less < STAIRS_TURN) {
        t->wanted_less++;
    } else {
        t->frames = (u16)(t->frames - LESS > wanted ? t->frames - LESS : wanted);
    }
}

static void track_step(Track *t, GlideWay at, GlideWay round, int wanted)
{
    GlideWay sum = { 0, 0 };
    const GlideWay way = { short_way(at.x - t->at[0].x, round.x), short_way(at.y - t->at[0].y, round.y) };

    if (!t->known || abs(way.x) > JUMP || abs(way.y) > JUMP) {
        for (int i = 0; i < KEPT; i++)
            t->at[i] = at;
        t->known = true;
        t->frames = (u16)(wanted * WHOLE);
        t->wanted_less = 0;
        t->aside = sum;
        return;
    }
    for (int i = KEPT - 1; i > 0; i--)
        t->at[i] = t->at[i - 1];
    t->at[0] = at;
    go_to(t, wanted);
    for (int i = 1; i * WHOLE < t->frames; i++) {
        const int left = t->frames - i * WHOLE, counts = left < WHOLE ? left : WHOLE;

        sum.x += short_way(t->at[i].x - at.x, round.x) * counts;
        sum.y += short_way(t->at[i].y - at.y, round.y) * counts;
    }
    t->aside = (GlideWay){ sum.x / t->frames, sum.y / t->frames };
}

/* ---- of how many frames ---- */

static bool on_stairs(const Actor *a)
{
    enum { GROUND_KIND = 0xF0, GROUND_STAIRS = 0x20 };

    return (a->ground & GROUND_KIND) == GROUND_STAIRS;
}

/* He takes the ground with him: a player leads him, or an event has him. */
static bool is_led(const Actor *a) { return a->player != 0 || a->player_waits != 0 || (g.event_state != EVENT_NONE && a == g.led_hero); }

static int frames_of_ground(void)
{
    for (int i = 0; i < HEROES; i++)
        if (actor_in_play(&g.actors[i]) && is_led(&g.actors[i]) && on_stairs(&g.actors[i]))
            return STAIRS_TURN;
    return 1;
}

/* ---- slanting ways ---- */

typedef struct Slant {
    s8 way_x, way_y;                    /* -1 or 1 */
    u8 part, part_before;               /* eighths of a dot that he has gone over his whole ones, the same both ways */
    bool tried, shortened;              /* a slanting step in this frame */
    bool barred;                        /* the last one did not come out: there is a wall */
    s16 from_x, from_y;
    s8 step_x, step_y;
    GlideWay rest;                      /* what is left of the parts of ways that are over */
} Slant;
static KEEP Slant slants[HEROES];

enum { EIGHTHS = 8, PARTS_AN_EIGHTH = GLIDE_PARTS / EIGHTHS };

static GlideWay slant_parts(const Slant *s, int part)
{
    return (GlideWay){ s->rest.x + s->way_x * part * PARTS_AN_EIGHTH, s->rest.y + s->way_y * part * PARTS_AN_EIGHTH };
}

/* The way is over: it had come to that part of a dot. */
static void slant_ends(Slant *s, int part)
{
    s->rest = slant_parts(s, part);
    s->part = s->part_before = 0;
}

void even_slant(const Actor *a, s8 *across, s8 *down)
{
    enum { SQUARE = 181 };              /* 256 through the square root of 2 */
    const int size = abs(*across);
    const s8 way_x = *across < 0 ? -1 : 1, way_y = *down < 0 ? -1 : 1;
    Slant *s;

    if (!actor_is_hero(a) || a->player == 0 || size == 0 || size != abs(*down) || comfort_of(COMFORT_SLANTS) != SLANTS_EVEN || !even_poses())
        return;
    if (g.event_state != EVENT_NONE || g.leave_state != 0 || on_stairs(a) || a->speed_x * way_x <= 0 || a->speed_y * way_y <= 0)
        return;
    s = &slants[actor_number(a)];
    if (s->way_x != way_x || s->way_y != way_y)
        slant_ends(s, s->part);
    s->way_x = way_x;
    s->way_y = way_y;
    s->tried = true;
    s->shortened = !s->barred;
    if (s->shortened) {
        const int eighths = s->part + (size * EIGHTHS * SQUARE + GLIDE_PARTS / 2) / GLIDE_PARTS;

        s->part_before = s->part;
        s->part = (u8)(eighths % EIGHTHS);
        *across = (s8)(way_x * (eighths / EIGHTHS));
        *down = (s8)(way_y * (eighths / EIGHTHS));
    }
    s->from_x = a->x;
    s->from_y = a->y;
    s->step_x = *across;
    s->step_y = *down;
}

static s32 towards_nothing(s32 at)
{
    enum { SLOWLY = GLIDE_PARTS / 16 };

    return at > SLOWLY ? at - SLOWLY : at < -SLOWLY ? at + SLOWLY : 0;
}

/* Behind the frame: whether the step came out, and how far he is shown over his whole dots. */
static GlideWay slant_step(const Actor *a)
{
    Slant *s = &slants[actor_number(a)];
    const bool came_out = short_way(a->x - s->from_x, g.map_wrap_width) == s->step_x && short_way(a->y - s->from_y, g.map_wrap_height) == s->step_y;

    if (!s->tried) {
        slant_ends(s, s->part);
        s->barred = false;
    } else {
        s->barred = !came_out;
        if (s->barred || !s->shortened)
            slant_ends(s, s->shortened ? s->part_before : s->part);
    }
    s->rest = (GlideWay){ towards_nothing(s->rest.x), towards_nothing(s->rest.y) };
    s->tried = false;
    return slant_parts(s, s->part);
}

static bool somebody_slants(void)
{
    for (int i = 0; i < HEROES; i++)
        if (slants[i].part != 0 || slants[i].part_before != 0)
            return true;
    return false;
}

static int frames_of_hero(const Actor *a)
{
    if (is_led(a))
        return frames_of_ground();
    return a->deed != DEED_NONE || a->effect != EFFECT_NONE || a->walking ? frames_of_ground() : STAIRS_TURN;
}

/* Whole turns of his pace, about PEOPLE_FRAMES in all, but fewer for the fast. Enemies are where they are, but for one turn. */
static int frames_of_other(const Actor *a, int now)
{
    const int turn = a->pace + 1 < PEOPLE_MOST ? a->pace + 1 : PEOPLE_MOST;
    const int across = abs(a->speed_x), down = abs(a->speed_y);
    const int speed = (across > down ? across : down) * GLIDE_PARTS / turn;
    int frames;

    if (on_stairs(a))
        return STAIRS_TURN;
    if (g.map_has_fights)
        return turn <= STAIRS_TURN ? turn : STAIRS_TURN;
    if (speed == 0)
        return now;
    frames = (PEOPLE_FRAMES + turn - 1) / turn * turn;
    while (frames > turn && (frames > PEOPLE_MOST || (frames - 1) * speed > 2 * PEOPLE_BEHIND))
        frames -= turn;
    return frames;
}

/* ---- the camera ---- */

enum { MOST_ACROSS = 40, MOST_DOWN = 32, ROOM_KEPT = 8, REACH_OF_STAIRS = 8 };

/* The turn that is taken twice; 0: the camera is the game's. */
static int camera_turn(void)
{
    if (!picture.wide[MapRoomsHome()].on || g.door_number == 0)
        return 0;
    switch (comfort_of(COMFORT_CAMERA)) {
    case CAMERA_INSTANT:
        return 0;
    case CAMERA_SOFT:
        return 2 * STAIRS_TURN;
    default:
        return STAIRS_TURN;
    }
}

static int less(int one, int other) { return one < other ? one : other; }
static int most_across(void) { return less(MOST_ACROSS, MapViewSpare() * FIELD_DOTS - ROOM_KEPT); }

static bool can_be_eased(void) { return glide_wanted() && !game_in_net() && picture.wide[FIRST_LAYER].on; }
int even_reach_across(void) { return can_be_eased() ? MOST_ACROSS : REACH_OF_STAIRS; }
int even_reach_down(void) { return can_be_eased() ? MOST_DOWN : REACH_OF_STAIRS; }

/* Nearly the way itself while it is short, and never as much as `most`. */
static s32 held_in(s32 way, int most)
{
    const float part = (float)way / (float)(most * GLIDE_PARTS);

    return (s32)lrintf((float)way / sqrtf(1 + part * part));
}

static s32 no_more_than(s32 way, int most)
{
    most *= GLIDE_PARTS;
    return way > most ? most : way < -most ? -most : way;
}

/* The places in the middle of the last frames count the most: 1, 2, 3 ... turn ... 3, 2, 1. */
static GlideWay middle_of(const Track *t, GlideWay round, int turn)
{
    GlideWay sum = { 0, 0 };

    for (int i = 1; i < 2 * turn - 1; i++) {
        const int counts = i < turn ? i + 1 : 2 * turn - 1 - i;

        sum.x += short_way(t->at[i].x - t->at[0].x, round.x) * counts;
        sum.y += short_way(t->at[i].y - t->at[0].y, round.y) * counts;
    }
    return (GlideWay){ sum.x / (turn * turn), sum.y / (turn * turn) };
}

/* Soft stays further behind than Gentle by no more than SOFTER dots. That is held in between the two, which both go evenly: held in against the game's own
   camera, some of its jolts would come back. Only a view that an event moves fast comes to the last bounds. */
static GlideWay eased(const Track *t, GlideWay round, int turn)
{
    enum { SOFTER_ACROSS = 24, SOFTER_DOWN = 12 };
    GlideWay way = middle_of(t, round, STAIRS_TURN);

    if (turn > STAIRS_TURN) {
        const GlideWay soft = middle_of(t, round, turn);

        way.x += held_in(soft.x - way.x, SOFTER_ACROSS);
        way.y += held_in(soft.y - way.y, SOFTER_DOWN);
    }
    return (GlideWay){ no_more_than(way.x, most_across()), no_more_than(way.y, MOST_DOWN) };
}

/* ---- the ground ---- */

static bool goes_with_home(int layer)
{
    const int home = MapRoomsHome();

    if (layer == home || MapRoomsHold(layer))
        return true;
    for (int i = 0; i < DIRECTIONS; i++)
        if (g.layer_motion[layer][i].follows != FOLLOWS_ALIKE || g.layer_motion[layer][i].own != MOTION_NONE)
            return false;
    return true;
}

/* What a layer that drifts evenly has gone over its whole dots. */
static s32 drifted(const LayerMotion *motion)
{
    if (motion->own != MOTION_STEADY)
        return 0;
    return motion->backwards ? -motion->part : motion->part;
}

static void step_layer(int number, int frames)
{
    const MapLayer layer = MapLayerOf(number);
    const bool wide = picture.wide[number].on;
    GlideWay at = { *layer.shown_x * GLIDE_PARTS, *layer.shown_y * GLIDE_PARTS };
    GlideWay round = { 512 * GLIDE_PARTS, 512 * GLIDE_PARTS };

    if (wide) {
        at = (GlideWay){ picture.stands[number].x * GLIDE_PARTS, picture.stands[number].y * GLIDE_PARTS };
        round = (GlideWay){ picture.stands[number].round_x * GLIDE_PARTS, picture.stands[number].round_y * GLIDE_PARTS };
    }
    if (!goes_with_home(number)) {
        const LayerMotion *across = &g.layer_motion[number][ACROSS], *down = &g.layer_motion[number][DOWN];
        const GlideWay part = { drifted(across), drifted(down) };

        if (across->own == MOTION_SWAYING || down->own == MOTION_SWAYING)
            frames = STAIRS_TURN;
        else if (frames < 2 && (across->follows == FOLLOWS_AT_HALF || down->follows == FOLLOWS_AT_HALF))
            frames = 2;                 /* it goes a dot by turns */
        at.x += part.x;
        at.y += part.y;
        track_step(&layers[number], at, round, frames);
        if (camera_turn() != 0)
            layers[number].aside = eased(&layers[number], round, camera_turn());
        layers[number].aside.x += part.x;
        layers[number].aside.y += part.y;
        return;
    }
    track_step(&layers[number], at, round, frames);
    if (camera_turn() != 0)
        layers[number].aside = eased(&layers[number], round, camera_turn());
}

static void forget(void)
{
    for (int i = 0; i < ACTORS; i++)
        track_forget(&people[i]);
    for (int i = 0; i < LAYERS; i++)
        track_forget(&layers[i]);
    for (int i = 0; i < HEROES; i++)
        slants[i] = (Slant){ 0 };
}

void even_step(void)
{
    const GlideWay round = { g.map_wrap_width * GLIDE_PARTS, g.map_wrap_height * GLIDE_PARTS };

    if (!game_is_on_map() || game_in_net() || scene != picture.scene) {
        scene = picture.scene;
        forget();
        return;
    }
    if (!MapFrameIsOver())
        return;
    for (int i = 0; i < ACTORS; i++) {
        const Actor *a = &g.actors[i];

        if (!actor_in_play(a) || (g.boss_in_play && !actor_is_hero(a))) {
            track_forget(&people[i]);
            continue;
        }
        track_step(&people[i], (GlideWay){ (u16)a->x * GLIDE_PARTS, (u16)a->y * GLIDE_PARTS }, round,
                   actor_is_hero(a) ? frames_of_hero(a) : frames_of_other(a, people[i].frames / WHOLE));
        if (actor_is_hero(a)) {
            const GlideWay part = slant_step(a);

            people[i].aside.x += part.x;
            people[i].aside.y += part.y;
        }
    }
    for (int i = 0; i < LAYERS; i++)
        step_layer(i, somebody_slants() ? STAIRS_TURN : frames_of_ground());
    if (picture.second_alone)
        layers[SECOND_LAYER].aside = layers[FIRST_LAYER].aside;         /* a boss, who stands on the ground */
}

GlideWay even_actor(int number) { return people[number].aside; }
GlideWay even_layer(int layer) { return layers[layer].aside; }

bool even_poses(void) { return glide_wanted() && !game_in_net(); }

/* By the way he has gone in the last frames. One who runs already goes on until he is clearly slower. */
Going even_going(const Actor *a, bool ran)
{
    enum { HARDLY = GLIDE_PARTS / 4, RUNS_FROM = 11 * GLIDE_PARTS / 4, RUNS_ON = 9 * GLIDE_PARTS / 4 };
    const Track *t = &people[actor_number(a)];
    int across, down, speed;

    if (!t->known || is_led(a))
        return GOING_BY_HIS_STEP;
    across = abs(short_way(t->at[STAIRS_TURN].x - t->at[0].x, g.map_wrap_width * GLIDE_PARTS)) / STAIRS_TURN;
    down = abs(short_way(t->at[STAIRS_TURN].y - t->at[0].y, g.map_wrap_height * GLIDE_PARTS)) / STAIRS_TURN;
    speed = across > down ? across : down;
    if (speed < HARDLY && a->speed_x == 0 && a->speed_y == 0)
        return GOING_BY_HIS_STEP;
    return speed >= (ran ? RUNS_ON : RUNS_FROM) ? GOING_AT_A_RUN : GOING_AT_A_WALK;
}
