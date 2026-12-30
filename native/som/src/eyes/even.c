/* even.c: where everybody and the ground are shown (even.h). */
#include "eyes/even.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "engine/map_run.h"
#include "engine/map_parts.h"
#include "engine/map_rooms.h"
#include "engine/map_view.h"
#include "engine/object_draw.h"
#include "engine/objects.h"
#include "engine/ring_scroll.h"
#include "eyes/comfort.h"
#include "eyes/sway.h"
#include "system/state.h"
#include "system/step.h"
#include "video/video.h"

enum { KEPT = 32, PEOPLE_MOST = 16, STAIRS_TURN = 8, PEOPLE_FRAMES = 12, JUMP = 16 * GLIDE_PARTS };
enum { PEOPLE_BEHIND = 7 * GLIDE_PARTS / 2 };           /* the most that somebody is shown behind his place */
static int camera_turn(void);
enum { WHOLE = 16, LESS = 2 };          /* frames are counted in 16ths. Fewer come so slowly that nobody sees the way being made good */

/* The places of one of them. */
typedef struct Track {
    GlideWay at[KEPT];                  /* in the last frames, the newest first */
    bool known;
    u16 frames;                         /* so many are taken together, in 16ths: the last one counts for a part */
    u8 wanted_less;                     /* frames for which fewer were wanted */
    GlideWay aside;                     /* what comes of it */
    GlideWay aside_before;              /* a big enemy's in the step before: a number over him is drawn before he moves */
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

/*
 * The camera sets out and stops softly, and the two who follow go on for STAIRS_TURN frames. A leader who stood still at once slid back over the
 * screen meanwhile, 14 dots in a quarter of a second, and the two came up to him. So he goes as they do. In a place with fights he is shown
 * nearer to where he is.
 */
static int frames_of_leader(const Actor *a)
{
    enum { AMONG_ENEMIES = 6 };

    if (camera_turn() == 0 || g.event_state != EVENT_NONE || a->deed != DEED_NONE || a->effect != EFFECT_NONE || a->walking)
        return frames_of_ground();
    return on_stairs(a) || !g.map_has_fights ? STAIRS_TURN : AMONG_ENEMIES;
}

static int frames_of_hero(const Actor *a)
{
    if (is_led(a))
        return frames_of_leader(a);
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

enum { MOST_ACROSS = 40, MOST_DOWN = 32, MOST_WITH_ROOM = 40, ROOM_KEPT = 8, REACH_OF_STAIRS = 8 };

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
static int most_down(void) { return less(MOST_WITH_ROOM, MapViewSpare() * FIELD_DOTS - ROOM_KEPT); }
int even_reach_down(void) { return can_be_eased() ? most_down() : REACH_OF_STAIRS; }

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

/* Where a layer stands in the game, and after how much it comes round. */
static void find_layer_place(int number, GlideWay *at, GlideWay *round)
{
    const MapLayer layer = MapLayerOf(number);

    *at = (GlideWay){ *layer.shown_x * GLIDE_PARTS, *layer.shown_y * GLIDE_PARTS };
    *round = (GlideWay){ 512 * GLIDE_PARTS, 512 * GLIDE_PARTS };
    if (picture.wide[number].on) {
        *at = (GlideWay){ picture.stands[number].x * GLIDE_PARTS, picture.stands[number].y * GLIDE_PARTS };
        *round = (GlideWay){ picture.stands[number].round_x * GLIDE_PARTS, picture.stands[number].round_y * GLIDE_PARTS };
    }
}

/* ---- room for the ring menu ---- */

enum { ROOM_TURN = 14, ROOM_KEPT_STEPS = 2 * ROOM_TURN - 1 };
static KEEP struct Room {
    bool known;
    s32 before;                         /* where the layer stood a step ago */
    s32 pushed[ROOM_KEPT_STEPS];        /* how far it has been pushed down the map in all, in the last steps, the newest first */
    s32 aside;
} rooms[LAYERS];

static void step_room(int number, bool pushed)
{
    struct Room *r = &rooms[number];
    GlideWay at, round;
    s32 sum = 0;

    find_layer_place(number, &at, &round);
    for (int i = ROOM_KEPT_STEPS - 1; i > 0; i--)
        r->pushed[i] = r->pushed[i - 1];
    if (pushed && r->known)
        r->pushed[0] += short_way(at.y - r->before, round.y);
    r->before = at.y;
    r->known = true;
    for (int i = 1; i < ROOM_KEPT_STEPS; i++)
        sum += (r->pushed[i] - r->pushed[0]) * (i < ROOM_TURN ? i + 1 : ROOM_KEPT_STEPS - i);
    r->aside = camera_turn() != 0 ? sum / (ROOM_TURN * ROOM_TURN) : 0;
}

GlideWay even_room(void) { return (GlideWay){ 0, rooms[MapRoomsHome()].aside }; }

/* ---- the layers' own ways ---- */

static void step_layer(int number, int frames)
{
    GlideWay at, round;

    find_layer_place(number, &at, &round);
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

/* ---- the big enemies ---- */

/* Where he was shown last, and what of it are parts of a dot. He is drawn half his height over his place. */
static KEEP struct Shown { bool now; GlideWay at, part; } shown[ACTORS];

/* The second layer is one of them. It is placed before he moves, his sprites after that, so it has a track of its own. */
typedef struct AsLayer { u8 number; GlideWay at, part; } AsLayer;
static KEEP AsLayer layer_noted, as_layer;
static KEEP Track layer_track;
static KEEP u8 layer_tracked;           /* whose it is */

static GlideWay place_of(const Actor *a) { return (GlideWay){ a->boss.place_x >> 8, (a->boss.place_y >> 8) - (s32)((u32)a->boss.altitude >> 9) }; }

static GlideWay parts_of(const Actor *a)
{
    const int over = (u16)whole(a->boss.altitude) >> 1;
    const GlideWay at = place_of(a);

    return (GlideWay){ at.x - whole(a->boss.place_x) * GLIDE_PARTS, at.y - (whole(a->boss.place_y) - over) * GLIDE_PARTS };
}

void even_layer_noted(const Actor *a)
{
    layer_noted = (AsLayer){ .number = (u8)actor_number(a), .at = place_of(a), .part = parts_of(a) };
}

void even_layer_shown(void) { as_layer = layer_noted; }

void even_shown(const Actor *a) { shown[actor_number(a)] = (struct Shown){ .now = true, .at = place_of(a), .part = parts_of(a) }; }


enum { EACH = 3, EVERY_OTHER = 4 };

/* Most go along circles and waves that are rounded to whole dots, a dot more in one step and a dot less in the next. The weighted middle of a few places
   leaves little of that. One who has his turn in every other step only needs an even number of them. */
static void step_big(int number)
{
    const Actor *a = &g.actors[number];
    const struct Shown *s = &shown[number];
    const GlideWay round = { g.map_wrap_width * GLIDE_PARTS, g.map_wrap_height * GLIDE_PARTS };

    GlideWay way;

    people[number].aside_before = people[number].aside;
    if (!s->now && a->boss.every_other_frame == 0) {
        track_forget(&people[number]);
        return;
    }
    track_step(&people[number], s->at, round, 1);
    way = middle_of(&people[number], round, a->boss.every_other_frame != 0 ? EVERY_OTHER : EACH);
    people[number].aside = (GlideWay){ way.x + s->part.x, way.y + s->part.y };
}

/* ---- what is thrown, shot, cast, and numbers ---- */

enum { FIRST_PART = FIGURE_HELD, PARTS_EVENED = FIGURE_PARTS - FIRST_PART, PART_PLACES = 5 };
typedef struct PartTrack {
    bool known;
    GlideWay at[PART_PLACES];                /* in whole dots, the newest first */
    GlideWay aside;
} PartTrack;
static KEEP PartTrack parts[ACTORS][PARTS_EVENED];

static void part_step(int number, int part, bool there, int x, int y, GlideWay round)
{
    enum { FAR = 24 };
    PartTrack *t = &parts[number][part - FIRST_PART];
    const GlideWay at = { x, y };
    const GlideWay none = { 0, 0 };
    const int turn = part >= FIGURE_MISSILES && part < FIGURE_FIRST_DIGIT ? 2 : 3;     /* a number has more time than a blow */
    GlideWay one, sum;

    if (!there) {
        *t = (PartTrack){ 0 };
        return;
    }
    one = (GlideWay){ short_way(t->at[0].x - x, round.x), short_way(t->at[0].y - y, round.y) };
    if (!t->known || abs(one.x) > FAR || abs(one.y) > FAR) {
        *t = (PartTrack){ .known = true, .at = { at, at, at, at, at } };
        return;
    }
    sum = none;
    for (int i = 1; i < 2 * turn - 1; i++) {
        const int counts = i < turn ? i + 1 : 2 * turn - 1 - i;

        sum.x += short_way(t->at[i - 1].x - x, round.x) * counts;
        sum.y += short_way(t->at[i - 1].y - y, round.y) * counts;
    }
    t->aside = (GlideWay){ sum.x * GLIDE_PARTS / (turn * turn), sum.y * GLIDE_PARTS / (turn * turn) };
    for (int i = PART_PLACES - 1; i > 0; i--)
        t->at[i] = t->at[i - 1];
    t->at[0] = at;
}

/* Shots and numbers are counted from him, so they follow him by themselves. */
static void step_parts(int number)
{
    const GlideWay round = { g.map_wrap_width, g.map_wrap_height }, none = { 0, 0 };
    const Actor *a = &g.actors[number];
    const bool there = actor_in_play(a), counts = there && a->effect == EFFECT_NUMBER;
    const bool held = counts || (there && a->effect == EFFECT_ON_TARGET && a->held_motion != HELD_IN_CHAIN);
    const int down = held ? spot_beside(a, a->free_x, a->free_y).y - a->screen_y + a->height + a->lift : 0;

    part_step(number, FIGURE_HELD, held, a->free_x, down, none);
    part_step(number, FIGURE_FIRST_DIGIT, counts, a->free_x, counts ? down + a->held_list_made[0].y : 0, none);
    part_step(number, FIGURE_LAST_DIGIT, counts, a->free_x, counts ? down + a->held_list_made[2].y : 0, none);
    for (int i = 0; i < ACTOR_MISSILES; i++) {
        const Missile *m = &a->missiles[i];

        part_step(number, FIGURE_MISSILES + i, there && a->missiles_fly && m->kind != 0 && m->wait == 0, m->x, m->y, round);
    }
    for (int i = 0; i < SPELL_SHOTS; i++) {
        const Shot *s = &a->shots[i];

        part_step(number, FIGURE_SHOTS + i, there && a->effect == EFFECT_SHOTS && s->kind != 0 && s->kind != SPELL_TRAIL && s->wait == 0, s->x, s->y, none);
    }
}

/* ---- who trembles ---- */

typedef struct Trembles {
    GlideWay by;                        /* so far aside has the game drawn him in this step */
    bool down;
    u8 strength, steps;
} Trembles;
static KEEP Trembles trembles[ACTORS];

void even_trembles(const Actor *a, int across, int down)
{
    trembles[actor_number(a)].by = (GlideWay){ across * GLIDE_PARTS, down * GLIDE_PARTS };
}

/* What takes its place: nothing, or a soft swaying. */
static GlideWay tremble_step(int number)
{
    enum { FULL = 4, TURN = 10, DOTS = 3 * GLIDE_PARTS / 4, TREMBLES_DOWN = 2 };
    static const s16 wave[TURN] = { 0, 150, 243, 243, 150, 0, -150, -243, -243, -150 };        /* 256 times the sine */
    const Actor *a = &g.actors[number];
    Trembles *t = &trembles[number];
    const bool now = actor_in_play(a) && (a->look_flags & OBJECT_TREMBLES);
    GlideWay way = { -t->by.x, -t->by.y };
    s32 far;

    t->by = (GlideWay){ 0, 0 };
    if (!sway_wanted())
        return (GlideWay){ 0, 0 };
    if (comfort_of(COMFORT_SHAKING) == SHAKING_OFF || (!now && t->strength == 0)) {
        t->strength = t->steps = 0;
        return way;
    }
    if (t->strength == 0)
        t->down = (a->look_flags & TREMBLES_DOWN) != 0;
    if (now && t->strength < FULL)
        t->strength++;
    else if (!now)
        t->strength--;
    t->steps = (u8)((t->steps + 1) % TURN);
    far = wave[t->steps] * DOTS / 256 * t->strength / FULL;
    if (t->down)
        way.y += far;
    else
        way.x += far;
    return way;
}

/* ---- the stride ---- */

static KEEP struct Stride {
    GlideHead made, drawn;
    Track track;                        /* of the head */
    GlideHead now;
    float lacks;                        /* how far he was from his place in the last step */
} strides[HEROES];

/* Whether a dot of a piece is one of his. */
static bool has_dot(const Actor *a, int piece, int x, int y)
{
    enum { TILE = 8, PLANES_APART = 16 };
    const u8 look = a->body_list_made[piece].look;
    const int across = look & TURNED_ACROSS ? 2 * TILE - 1 - x : x, down = look & TURNED_DOWN ? 2 * TILE - 1 - y : y;
    const u8 *tile = a->body_tiles[piece * 4 + down / TILE * 2 + across / TILE];
    const int line = down % TILE * 2, bit = TILE - 1 - across % TILE;

    return tile != NULL && ((tile[line] | tile[line + 1] | tile[line + PLANES_APART] | tile[line + PLANES_APART + 1]) >> bit & 1);
}

/* His head is the topmost lines of his picture, and stands where their middle is. */
void even_pose_made(const Actor *a)
{
    enum { SIDE = 128, MIDDLE = SIDE / 2, PIECE = 16, HEAD_LINES = 10 };
    int dots[SIDE] = { 0 }, places[SIDE] = { 0 }, top = SIDE, feet = 0, all = 0, sum = 0;
    GlideHead *made;

    if (!actor_is_hero(a) || !even_poses())
        return;
    made = &strides[actor_number(a)].made;
    for (int i = 0; i < a->body_pieces && i < BODY_PIECES; i++)
        for (int y = 0; y < PIECE; y++) {
            const int line = a->body_list_made[i].y + y + MIDDLE;

            if (line < 0 || line >= SIDE)
                continue;
            for (int x = 0; x < PIECE; x++)
                if (has_dot(a, i, x, y)) {
                    dots[line]++;
                    places[line] += a->body_list_made[i].x + x;
                    top = less(top, line);
                    feet = line > feet ? line : feet;
                }
        }
    *made = (GlideHead){ .there = feet > top + HEAD_LINES, .top = (s16)(top - MIDDLE), .feet = (s16)(feet - MIDDLE) };
    if (!made->there)
        return;
    for (int line = top; line < top + HEAD_LINES; line++) {
        all += dots[line];
        sum += places[line];
    }
    made->pose = (GlideWay){ sum * GLIDE_PARTS / all, made->top * GLIDE_PARTS };
}

void even_pose_drawn(const Actor *a)
{
    if (actor_is_hero(a))
        strides[actor_number(a)].drawn = strides[actor_number(a)].made;
}

/* Only while he stands or goes: a blow, a spell and a fall are seen as they are. */
static bool strides_on(const Actor *a)
{
    enum { LAST_OF_GOING = 4 };         /* stands, walks, runs, stands with his weapon, creeps */

    return actor_in_play(a) && a->deed == DEED_NONE && (a->effect == EFFECT_NONE || a->effect == EFFECT_NUMBER) && a->animation <= LAST_OF_GOING
        && a->set_animation == 0 && a->condition == 0 && comfort_of(COMFORT_STEPS) == STEPS_SOFT;
}

static bool has_halted(const Actor *a);

/* His head goes from the stride he has halted in to where it is when he stands just as his last piece of the way runs out: so it only ever goes
   forward. False when there is nothing left to go. */
static bool halts(struct Stride *s, float lacks)
{
    const GlideWay none = { 0, 0 };
    const float part = s->lacks > 0 ? fminf(lacks / s->lacks, 1) : 0;
    GlideWay soft = s->drawn.pose;

    if (s->lacks <= 0 || !s->now.there)
        return false;
    soft.x += (s32)lrintf((float)(s->now.soft.x - soft.x) * part);
    soft.y += (s32)lrintf((float)(s->now.soft.y - soft.y) * part);
    track_forget(&s->track);            /* if he sets out again, it is from there */
    track_step(&s->track, soft, none, 1);
    s->now = s->drawn;
    s->now.soft = soft;
    return true;
}

static void step_stride(int number)
{
    enum { TURN = 5, FAR = 9 * GLIDE_PARTS };
    const GlideWay none = { 0, 0 };
    struct Stride *s = &strides[number];
    const float lacks = hypotf((float)people[number].aside.x, (float)people[number].aside.y);
    GlideWay way;
    bool done;

    if (!s->drawn.there || !strides_on(&g.actors[number])) {
        track_forget(&s->track);
        s->now.there = false;
        s->lacks = lacks;
        return;
    }
    done = has_halted(&g.actors[number]) && halts(s, lacks);
    s->lacks = lacks;
    if (done)
        return;
    if (abs(s->drawn.pose.x - s->track.at[0].x) > FAR || abs(s->drawn.pose.y - s->track.at[0].y) > FAR)
        track_forget(&s->track);
    track_step(&s->track, s->drawn.pose, none, 1);
    way = middle_of(&s->track, none, TURN);
    s->now = s->drawn;
    s->now.soft = (GlideWay){ s->drawn.pose.x + way.x, s->drawn.pose.y + way.y };
}

GlideHead even_head(int hero) { return strides[hero].now; }

static void forget(void)
{
    memset(rooms, 0, sizeof rooms);
    memset(strides, 0, sizeof strides);
    memset(shown, 0, sizeof shown);
    memset(&as_layer, 0, sizeof as_layer);
    track_forget(&layer_track);
    memset(parts, 0, sizeof parts);
    memset(trembles, 0, sizeof trembles);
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
    for (int i = 0, pushed = MapPushedForRing(); i < LAYERS; i++)
        step_room(i, pushed != 0);
    if (!MapFrameIsOver())
        return;
    for (int i = 0; i < ACTORS; i++) {
        const Actor *a = &g.actors[i];
        const GlideWay tremble = tremble_step(i);

        step_parts(i);
        if (g.boss_in_play && !actor_is_hero(a)) {
            step_big(i);
            shown[i].now = false;
            continue;
        }
        if (!actor_in_play(a)) {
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
        people[i].aside.x += tremble.x;
        people[i].aside.y += tremble.y;
    }
    for (int i = 0; i < HEROES; i++)
        step_stride(i);
    for (int i = 0; i < LAYERS; i++)
        step_layer(i, somebody_slants() ? STAIRS_TURN : frames_of_ground());
    if (picture.second_alone) {         /* a boss, who stands on the ground. The layer goes the other way */
        const GlideWay ground = layers[FIRST_LAYER].aside;
        GlideWay way;

        if (layer_tracked != as_layer.number)
            track_forget(&layer_track);
        layer_tracked = as_layer.number;
        track_step(&layer_track, as_layer.at, round, 1);
        way = middle_of(&layer_track, round, EACH);
        layers[SECOND_LAYER].aside = (GlideWay){ ground.x - way.x - as_layer.part.x, ground.y - way.y - as_layer.part.y };
    }
}

GlideWay even_actor(int number) { return people[number].aside; }

/* What is thrown goes by itself, from the moment it has left his hand. */
GlideWay even_part(int number, int part)
{
    const bool drawn_first = g.boss_in_play && number >= HEROES && part >= FIRST_PART;
    const GlideWay his = part >= FIGURE_MISSILES && part < FIGURE_SHOTS ? (GlideWay){ 0, 0 }
                       : drawn_first ? people[number].aside_before : people[number].aside;
    const GlideWay own = part >= FIRST_PART ? parts[number][part - FIRST_PART].aside : (GlideWay){ 0, 0 };

    return (GlideWay){ his.x + own.x, his.y + own.y };
}
GlideWay even_layer(int layer)
{
    const s32 room = rooms[picture.second_alone ? FIRST_LAYER : layer].aside;

    if (room == 0)
        return layers[layer].aside;
    return (GlideWay){ layers[layer].aside.x, no_more_than(layers[layer].aside.y + room, most_down()) };
}

bool even_poses(void) { return glide_wanted() && !game_in_net(); }

static bool stands_now(const Actor *a) { return a->speed_x == 0 && a->speed_y == 0; }

/* He has stopped, and not only for a moment, as the two do again and again behind a leader who goes on. Then he stands at once, while he is still shown
   going the last dots. In his stride he leans forward: if his legs went on until he is there, he would run on the spot, and his head would come back
   when all else is at rest. So it gives way within that last piece of the way. */
static bool has_halted(const Actor *a)
{
    return stands_now(a) && (is_led(a) || g.led_hero == NULL || stands_now(g.led_hero));
}

/* By the way he has gone in the last frames. One who runs already goes on until he is clearly slower. */
Going even_going(const Actor *a, bool ran)
{
    enum { HARDLY = GLIDE_PARTS / 4, RUNS_FROM = 11 * GLIDE_PARTS / 4, RUNS_ON = 9 * GLIDE_PARTS / 4 };
    const Track *t = &people[actor_number(a)];
    int across, down, speed;

    if (!t->known || has_halted(a) || (is_led(a) && frames_of_leader(a) == frames_of_ground()))
        return GOING_BY_HIS_STEP;
    across = abs(short_way(t->at[STAIRS_TURN].x - t->at[0].x, g.map_wrap_width * GLIDE_PARTS)) / STAIRS_TURN;
    down = abs(short_way(t->at[STAIRS_TURN].y - t->at[0].y, g.map_wrap_height * GLIDE_PARTS)) / STAIRS_TURN;
    speed = across > down ? across : down;
    if (speed < HARDLY && a->speed_x == 0 && a->speed_y == 0)
        return GOING_BY_HIS_STEP;
    return speed >= (ran ? RUNS_ON : RUNS_FROM) ? GOING_AT_A_RUN : GOING_AT_A_WALK;
}
