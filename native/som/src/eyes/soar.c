/* soar.c: the flight between two steps (soar.h). */
#include "eyes/soar.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "engine/flight_horizon.h"
#include "engine/flight_parts.h"
#include "engine/flight_shows.h"
#include "eyes/comfort.h"
#include "eyes/even.h"
#include "nshvc/nshvc.h"
#include "system/state.h"

enum { CIRCLE = 1024, WORLD = 65536, HILLS = 2, KEPT = 32, MIDDLE_X = 128 };

/* What is shown at the middle of its last ones. */
typedef enum Quantity { HEADING, HEIGHT, SCALE, NEAR_HILLS, FAR_HILLS, PLACE_X, PLACE_Y, QUANTITIES } Quantity;
typedef struct Spot { float x, y; } Spot;

/* A flight as it is seen after a step. The heading and the hills go on counting where the game's begin again. */
typedef struct Sight {
    bool there, above, first;
    double value[QUANTITIES];
    double x, y;                        /* the place in the world, at its true speed; shown is the middle of the last ones */
    Spot part[SOAR_PARTS], part_put[SOAR_PARTS];    /* on the screen: where to be seen, and the dot it has been drawn at */
    Spot hover, hover_put;
    bool hovers;
    bool arrives;                       /* the show of its coming */
    float climbed, angle, size, down;
    int middle;
} Sight;

enum { PLACE_TURN = 8 };
enum { TURN_STEPS = 72 };
enum { SWINGS = 8 };                    /* the parts are at the middle of so many of their places: twice what one swing takes */

static KEEP Sight sight;
static KEEP double last[KEPT][QUANTITIES];          /* the newest at `newest`, the older behind it */
static KEEP u8 newest;
static KEEP u8 parts_known;
static KEEP Spot parts[SWINGS][SOAR_PARTS];         /* where they were */
static KEEP Spot part_now[SOAR_PARTS];
static KEEP Spot moved;                 /* by the pad, in this step */

static double way_round(double way, double all) { return way - all * floor(way / all + 0.5); }

static double way_on(double way, double all) { return way - all * floor(way / all); }

/* ---- the steps ---- */

void soar_begin(void)
{
    memset(&sight, 0, sizeof sight);
    sight.first = true;
    parts_known = 0;
    moved = (Spot){ 0, 0 };
}

void soar_moved(int slowness, bool backwards)
{
    const int quarter = g.flight_heading >> 8 & 3;
    float across = 0, down = 0;

    if (slowness != FLIGHT_STANDS) {
        across = (float)abs(g.flight_sine) / (float)slowness;
        down = (float)abs(g.flight_cosine) / (float)slowness;
    }
    if (quarter >= 2)
        across = -across;
    if (quarter == 1 || quarter == 2)
        down = -down;
    moved = backwards ? (Spot){ across, down } : (Spot){ -across, -down };
}

void soar_part(int part, float x, float y, int put_x, int put_y)
{
    part_now[part] = (Spot){ x, y };
    sight.part_put[part] = (Spot){ (float)put_x, (float)put_y };
}

void soar_hover(int put_x, int put_y)
{
    sight.hover_put = (Spot){ (float)put_x, (float)put_y };
    sight.hovers = true;
}

/* The heroes fly without the creature. */
static bool is_thrown(void) { return g.flight_by_itself && !(g.flight_kind & FLIGHT_WITH_CREATURE); }

/* In circles the height falls by one, and so does the width, in every eighth frame: so much of it is still to come. */
static double of_eight(void)
{
    const int left = g.flight_show.frames_left & 7;

    return left == 0 ? 0 : (8 - left) / 8.0;
}

static double height_now(void)
{
    if (g.flight_by_itself && g.flight_kind & FLIGHT_CIRCLES)
        return g.flight_height - of_eight();
    if (g.flight_by_itself && g.flight_kind & FLIGHT_TO_GOAL)
        return 0x10 + g.flight_show.frames_left / 2.0 * 0xD0 / 256;
    return g.flight_height;
}

/* How many 128ths of a dot of the world a dot of the screen is, from above: make_ground_from_above() (engine/flight_ground.c) without its cuts. */
static double scale_now(void)
{
    if (is_thrown()) {
        enum { HALF_TIME = 0x100, HIGHEST = 0xF8 };
        const int left = g.flight_show.frames_left, angle = left >= HALF_TIME ? 0x1FF - left : left;

        return 1.5 * (1 + HIGHEST * sin(angle * M_PI / 512));
    }
    if (g.flight_spin == SPIN_UP)
        return 0x3F - g.flight_spin_count;
    if (g.flight_spin == SPIN_DOWN)
        return (0x3F - g.flight_spin_count) * 3 / 8.0 + 0.5;
    return g.flight_height + 4;
}

static void find_place(void)
{
    enum { FAR = 16, SLOWLY = 16 };
    const FlightShow *show = &g.flight_show;
    double x = g.world_x, y = g.world_y;

    if (g.flight_by_itself && g.flight_kind & FLIGHT_CIRCLES) {
        const double turn = g.flight_heading * 2 * M_PI / CIRCLE, radius = show->radius - of_eight();

        x = show->middle_x + sin(turn) * radius;
        y = show->middle_y + cos(turn) * radius;
    } else if (g.flight_by_itself) {
        x += (show->across.back ? -show->across.part : show->across.part) / 256.0;
        y += (show->down.back ? -show->down.part : show->down.part) / 256.0;
    } else if (!sight.first) {
        const double to_x = sight.x + moved.x, to_y = sight.y + moved.y;
        const double lacks_x = way_round(x - to_x, WORLD), lacks_y = way_round(y - to_y, WORLD);

        if (fabs(lacks_x) < FAR && fabs(lacks_y) < FAR) {
            x = to_x + lacks_x / SLOWLY;
            y = to_y + lacks_y / SLOWLY;
        }
    }
    sight.x = x;
    sight.y = y;
    moved = (Spot){ 0, 0 };
}

/* The turn that is taken twice (even.c). */
static int turn_of_camera(void)
{
    switch (comfort_of(COMFORT_CAMERA)) {
    case CAMERA_INSTANT:
        return 1;
    case CAMERA_SOFT:
        return 16;
    default:
        return 8;
    }
}

static void find_middles(void)
{
    const int turn = turn_of_camera();
    double now[QUANTITIES] = {
        [HEADING] = g.flight_heading, [HEIGHT] = height_now(), [SCALE] = scale_now(),
        [NEAR_HILLS] = FlightHorizonScroll(0) / 256.0, [FAR_HILLS] = FlightHorizonScroll(1) / 256.0,
        [PLACE_X] = sight.x, [PLACE_Y] = sight.y
    };

    if (sight.first) {
        for (int i = 0; i < KEPT; i++)
            memcpy(last[i], now, sizeof now);
    } else {
        now[HEADING] = last[newest][HEADING] + way_round(now[HEADING] - last[newest][HEADING], CIRCLE);
        now[PLACE_X] = last[newest][PLACE_X] + way_round(now[PLACE_X] - last[newest][PLACE_X], WORLD);
        now[PLACE_Y] = last[newest][PLACE_Y] + way_round(now[PLACE_Y] - last[newest][PLACE_Y], WORLD);
        newest = (u8)((newest + KEPT - 1) % KEPT);
        memcpy(last[newest], now, sizeof now);
    }
    for (int q = 0; q < QUANTITIES; q++) {
        double sum = 0;

        for (int ago = 0; ago < 2 * turn - 1; ago++)
            sum += (last[(newest + ago) % KEPT][q] - now[q]) * (turn - abs(ago - (turn - 1)));
        sight.value[q] = now[q] + sum / (turn * turn);
        if (q >= PLACE_X && turn > 1) {         /* it only sets out and stops softly, and once is enough for that: the flight is seen near where it is */
            sum = 0;
            for (int ago = 0; ago < PLACE_TURN; ago++)
                sum += last[(newest + ago) % KEPT][q] - now[q];
            sight.value[q] = now[q] + sum / PLACE_TURN;
        }
    }
}

static void find_parts(void)
{
    if (sight.above != g.flight_from_above)
        parts_known = 0;
    for (int i = SWINGS - 1; i > 0; i--)
        memcpy(parts[i], parts[i - 1], sizeof parts[i]);
    memcpy(parts[0], part_now, sizeof parts[0]);
    if (parts_known < SWINGS)
        parts_known++;
    for (int p = 0; p < SOAR_PARTS; p++) {
        Spot sum = { 0, 0 };

        for (int i = 0; i < parts_known; i++) {
            sum.x += parts[i][p].x;
            sum.y += parts[i][p].y;
        }
        sight.part[p] = (Spot){ sum.x / (float)parts_known, sum.y / (float)parts_known };
    }
}

static double horizon_of(double height) { return 0x4C + 31 - height / 8; }

/* project() of engine/flight_hover.c for the flight as it is seen, without its cuts. */
static void find_hover(void)
{
    enum { WORLD_AROUND = 4096, HOVER_HEIGHT = 0xD0, NEAREST = 8, UP = 32, MOST = 24 };
    const double turn = sight.value[HEADING] * 2 * M_PI / CIRCLE;
    const double dx = way_round(g.flight_hover_x - sight.value[PLACE_X], WORLD_AROUND), dy = way_round(g.flight_hover_y - sight.value[PLACE_Y], WORLD_AROUND);
    const double side = dx * cos(turn) - dy * sin(turn), depth = -(dy * cos(turn) + dx * sin(turn)), half = fmax(depth, NEAREST) / 2;
    const double x = MIDDLE_X + side * 3 / 8 / (half + (256 - half) / 8);
    const double y = horizon_of(sight.value[HEIGHT]) - 0.5 - (HOVER_HEIGHT - sight.value[HEIGHT]) / 8 * 256 / half - UP;

    sight.hover = (Spot){ (float)x, (float)y };
    if (fabs(x - sight.hover_put.x) > MOST || fabs(y - sight.hover_put.y) > MOST)
        sight.hover = sight.hover_put;
}

void soar_arrival(int climbed, int angle, float size, int down, int middle)
{
    sight.arrives = even_poses();
    sight.climbed = (float)climbed;
    sight.angle = (float)angle;
    sight.size = size;
    sight.down = (float)down;
    sight.middle = middle;
}

void soar_step(void)
{
    if (!even_poses()) {
        sight.hovers = false;
        sight.there = false;
        sight.first = true;
        return;
    }
    find_place();
    find_middles();
    find_parts();
    find_hover();
    sight.above = g.flight_from_above;
    sight.first = false;
    sight.there = true;
}

/* ---- the drawing: nothing below is the game's state ---- */

static Sight seen[2], now_seen;         /* after the last step, after the one before; and in this picture */
static bool on;
static int heading_put;                 /* the heading that the compass has been drawn for */
static GlideWay hills_put[HILLS];       /* where the picture has the hills and the sky */

void soar_tell(bool flies, bool arrives)
{
    seen[1] = seen[0];
    seen[0] = sight;
    seen[0].there = flies && sight.there;
    seen[0].arrives = arrives && sight.arrives;
    if (!seen[1].hovers)
        seen[1].hover = seen[0].hover;
    heading_put = g.flight_heading;
    for (int i = 0; i < HILLS; i++)
        hills_put[i] = (GlideWay){ picture.scroll[i].x, picture.scroll[i].y };
}

static double on_way(double before, double after, float between) { return after - (after - before) * (1 - between); }
static Spot spot_on_way(Spot before, Spot after, float between)
{
    return (Spot){ (float)on_way(before.x, after.x, between), (float)on_way(before.y, after.y, between) };
}

void soar_start(float between)
{
    const Sight *after = &seen[0], *before = &seen[1];

    on = after->there;
    now_seen = *after;
    between = between < 0 ? 0 : between > 1 ? 1 : between;
    if (after->arrives && before->arrives) {
        now_seen.climbed = (float)on_way(before->climbed, after->climbed, between);
        if (before->size > 0 && before->middle == after->middle) {
            now_seen.angle = after->angle - (float)way_round(after->angle - before->angle, TURN_STEPS) * (1 - between);
            now_seen.size = after->size * powf(before->size / after->size, 1 - between);
            now_seen.down = (float)on_way(before->down, after->down, between);
        }
    }
    if (!on || !before->there || fabs(after->value[HEADING] - before->value[HEADING]) > CIRCLE / 8)
        return;
    for (int q = 0; q < QUANTITIES; q++)
        now_seen.value[q] = on_way(before->value[q], after->value[q], between);
    for (int p = 0; p < SOAR_PARTS && before->above == after->above; p++)
        now_seen.part[p] = spot_on_way(before->part[p], after->part[p], between);
    now_seen.hover = spot_on_way(before->hover, after->hover, between);
}

bool soar_on(void) { return on; }

static double flat_scale(double line);

float soar_speed(void)
{
    enum { LINE = 160, ASIDE = 64 };
    const Sight *after = &seen[0], *before = &seen[1];
    double scale, away;

    if (after->arrives)
        return before->arrives ? fabsf(after->climbed - before->climbed) : 0;
    if (!before->there)
        return 0;
    scale = after->above ? fmax(after->value[SCALE], 0.25) / 128 : flat_scale(LINE);
    away = hypot(way_round(after->value[PLACE_X] - before->value[PLACE_X], WORLD), way_round(after->value[PLACE_Y] - before->value[PLACE_Y], WORLD));
    return (float)(away / scale + fabs(after->value[HEADING] - before->value[HEADING]) * 2 * M_PI / CIRCLE * ASIDE);
}
bool soar_arrives(void) { return now_seen.arrives; }
int soar_climbed(void) { return (int)lrintf(now_seen.climbed); }

/* The original's sum with a true sine and size. */
void soar_arrival_ground(int above)
{
    enum { COLUMN = -180 };
    static nshvc_mode7_row rows[LINES + 2 * VIEW_Y_MOST];
    const int lines = LINES + 2 * above;
    const double turn = now_seen.angle * 2 * M_PI / TURN_STEPS, scale = 128 / fmaxf(now_seen.size, 1);
    const double a = cos(turn) * scale, b = sin(turn) * scale, middle = now_seen.middle;
    const double x = COLUMN - middle, y = 1 - above + now_seen.down - middle;

    if (now_seen.size <= 0)
        return;
    for (int i = 0; i < lines; i++)
        rows[i] = (nshvc_mode7_row){ .xx = a, .xy = b, .x0 = middle + a * x + b * y, .yx = -b, .yy = a, .y0 = middle - b * x + a * y };
    nshvc_mode7_rows(0, (u32)lines, 1, rows);
}

int soar_horizon(void) { return now_seen.above ? -VIEW_Y_MOST - 1 : (int)ceil(horizon_of(now_seen.value[HEIGHT])); }

/* The dots of the world to a dot of the screen, and how far down the ground a line lies from the flight: lay_lines() of engine/flight_ground.c, without
   its cuts, for the upper edge of a line. */
static double flat_scale(double line)
{
    const double high = now_seen.value[HEIGHT] / 4;

    return 2.5 * high / (high + 1 + line - horizon_of(now_seen.value[HEIGHT]));
}

static double flat_down(double line)
{
    enum { ROWS_AHEAD = 0x128 };
    const double under = line - horizon_of(now_seen.value[HEIGHT]);

    return line + 1 + (under + 1) * 15 / (now_seen.value[HEIGHT] / 4) - ROWS_AHEAD;
}

/* A part of a line, `high` of it, of the slanted ground is as wide as its middle; from its upper edge to its lower one it goes to where the next
   begins. */
static void lay_row(nshvc_mode7_row *row, double line, double high, double x, double y)
{
    enum { FROM_ABOVE = 111 };
    const double turn = now_seen.value[HEADING] * 2 * M_PI / CIRCLE, sine = sin(turn), cosine = cos(turn);
    double scale, down, step;

    if (now_seen.above) {
        scale = fmax(now_seen.value[SCALE], 0.25) / 128;
        step = scale;
        down = (line - FROM_ABOVE) * scale;
    } else {
        const double lower = flat_down(line + high) * flat_scale(line + high);

        scale = flat_scale(line + high / 2);
        down = flat_down(line) * flat_scale(line);
        step = (lower - down) / high;
    }
    /* across: scale (at - 128); down: `down` and `step` for each line under the upper edge */
    row->xx = scale * cosine;
    row->xy = step * sine;
    row->x0 = x - scale * cosine * MIDDLE_X + (down - step * line) * sine;
    row->yx = -scale * sine;
    row->yy = step * cosine;
    row->y0 = y + scale * sine * MIDDLE_X + (down - step * line) * cosine;
}

/* So many parts of a line as it has lines of the window. */
static int parts_of_line(void)
{
    enum { MOST = 8 };
    const int high = nshvc_display_info().height, lines = SCREEN_DOWN + 2 * view.y;
    const int each = (high + lines - 1) / lines;

    return now_seen.above || each < 1 ? 1 : each > MOST ? MOST : each;
}

void soar_ground(int first, int lines, int round)
{
    enum { ROWS = (LINES + 2 * VIEW_Y_MOST) * 8 };
    static nshvc_mode7_row rows[ROWS];
    const int each = parts_of_line();
    const double x = way_on(now_seen.value[PLACE_X], round), y = way_on(now_seen.value[PLACE_Y], round);

    if (lines <= 0 || lines * each > ROWS)
        return;
    for (int i = 0; i < lines * each; i++)
        lay_row(&rows[i], first + (double)i / each, 1.0 / each, x, y);
    nshvc_mode7_rows(first, (u32)lines, (u32)each, rows);
}

void soar_haze(int lines)
{
    enum { HAZE_LINES = 64, MOST = 31 * 32, HIGHEST = 0xE0 };
    static u32 fade[LINES + VIEW_Y_MOST];
    const double height = now_seen.value[HEIGHT], from = fmax(HIGHEST - height, 0) * 3 / 16;
    const int first = soar_horizon() + 1;

    if (now_seen.above || first < 0)
        return;
    for (int line = first; line < lines; line++) {
        const double near_by = HAZE_LINES - from - (line - horizon_of(height));
        const u32 strength = near_by <= 0 ? 0 : (u32)fmin(near_by * near_by / 144 * 32, MOST);

        fade[line - first] = NSHVC_FADE(strength, strength, strength);
    }
    nshvc_fixed_fade((u32)first, (u32)(lines - first), fade);
}

static GlideWay in_parts(double x, double y) { return (GlideWay){ (s32)lrint(x * GLIDE_PARTS), (s32)lrint(y * GLIDE_PARTS) }; }

GlideWay soar_layer(int layer)
{
    enum { ACROSS = 1024 };
    const double lines = now_seen.value[HEIGHT] / 8;
    const double x = now_seen.value[layer == 0 ? NEAR_HILLS : FAR_HILLS], y = layer == 0 ? 31 - lines : lines * 1.5 - 1;

    if (layer >= HILLS || now_seen.above)
        return (GlideWay){ 0, 0 };
    return in_parts(way_round(x - hills_put[layer].x, ACROSS), y - hills_put[layer].y);
}

GlideWay soar_figure(int figure)
{
    const Spot *shown, *put;

    if (now_seen.arrives)
        return in_parts(0, now_seen.climbed - seen[0].climbed);

    if (figure == SOAR_COMPASS) {
        const double way = way_round(now_seen.value[HEADING] - heading_put, CIRCLE) * 1.5;

        return in_parts(heading_put & 1 ? way - 0.5 : way, 0);
    }
    if (figure == SOAR_HOVER) {
        shown = &now_seen.hover;
        put = &now_seen.hover_put;
    } else if (figure >= SOAR_PART && figure < SOAR_PART + SOAR_PARTS) {
        shown = &now_seen.part[figure - SOAR_PART];
        put = &now_seen.part_put[figure - SOAR_PART];
    } else {
        return (GlideWay){ 0, 0 };
    }
    return in_parts(shown->x - put->x, shown->y - put->y);
}
