/* The sky in the show of Flammie's coming: its colour line by line, the sun and the clouds. */
#include "mode7/flammie_parts.h"

#include "data/data.h"
#include "eyes/even.h"
#include "video/video.h"

enum { SKY_BOTTOM = 0x320, SCREEN_LINES = 224 };

/*
 * @routine C6:41F6 FlightFlammieSkyLines
 * WHAT IT DOES: Shows the sky above and black below: with nothing climbed yet all is black.
 */
void FlightFlammieSkyLines(int climbed, u16 sky)
{
    const u16 above = climbed > 0 ? sky : 0;    /* what a higher view has over the first line */

    video_colours(0, 1, &above);
    video_line_colours_clear();
    for (int line = 0; line < SCREEN_LINES; line++)
        video_line_colour(line, 0, line < climbed ? sky : 0);
}

/* Where a thing in the sky is on the screen; false while it is above or below. One cut by the upper edge counts as above. In a larger view
   that would be seen, and it comes in line by line. */
static bool find_line(int place, int upper, int height, int *line)
{
    enum { STEP_MOST = 16 };
    int first = view_is_larger() ? -view.y - height + 1 : 0;
    int last = SCREEN_LINES + view.y + (even_poses() ? STEP_MOST : 0);      /* between two steps it is still to be seen (eyes/soar.h) */

    *line = place - upper;
    return *line >= first && *line < last;
}

/* A cloud in the game's data: column, then its line of the sky. */
typedef struct Cloud { u8 column; u16le place; } Cloud;
enum { CLOUDS = 8 };

/* The clouds that only a larger view shows, beside the original's screen: made for it, as many to a stretch of the sky as there are on it. */
static const struct { s16 column, place; } wide_beside[] = {
    { -52, 316 }, { -228, 338 }, { -104, 412 }, { -176, 486 }, { -38, 542 }, { -240, 596 }, { -130, 654 }, { -70, 738 },
    { 356, 296 }, { 474, 352 }, { 290, 404 }, { 402, 470 }, { 330, 552 }, { 486, 574 }, { 276, 676 }, { 420, 712 }
}, round_beside[] = {
    { -150, 278 }, { -84, 372 }, { -206, 428 }, { -30, 470 }, { -122, 566 }, { -190, 688 }, { -46, 610 }, { -250, 526 },
    { 300, 330 }, { 420, 392 }, { 502, 444 }, { 340, 498 }, { 446, 628 }, { 284, 604 }, { 368, 662 }, { 496, 746 }
};

/* A wide cloud is four small sprites, a round one is a large one. */
static void draw_wide_cloud(int column, int place, int upper)
{
    enum { PARTS = 4, TILE = 4, SIDE = 8 };
    int line;

    if (!find_line(place, upper, SIDE, &line))
        return;
    for (int part = 0; part < PARTS; part++)
        FlightFlammieAddSprite(column + SIDE * part, line, (u8)(TILE + part), false);
}

static void draw_round_cloud(int column, int place, int upper)
{
    enum { TILE = 8, SIDE = 16 };
    int line;

    if (find_line(place, upper, SIDE, &line))
        FlightFlammieAddSprite(column, line, TILE, true);
}

/*
 * @routine C6:4285 FlightFlammieDrawSky
 * WHAT IT DOES: Draws the sun and the sixteen clouds where the view has got to.
 * HOW: The upper edge of the view lies at line $320 of the sky less the lines climbed. The sun is four large sprites.
 */
void FlightFlammieDrawSky(int climbed)
{
    enum { SUN_PLACE = 0xD0, SUN_COLUMN = 0xB4, SUN_HALF = 16 };
    const Cloud *wide = (const Cloud *)data.flammie_wide_clouds;
    const Cloud *round = (const Cloud *)data.flammie_round_clouds;
    int upper = SKY_BOTTOM - climbed, line;

    FlightFlammieSpritesBegin();
    if (find_line(SUN_PLACE, upper, 2 * SUN_HALF, &line)) {
        FlightFlammieAddSprite(SUN_COLUMN, line, 0x00, true);
        FlightFlammieAddSprite(SUN_COLUMN + SUN_HALF, line, 0x02, true);
        FlightFlammieAddSprite(SUN_COLUMN + SUN_HALF, line + SUN_HALF, 0x22, true);
        FlightFlammieAddSprite(SUN_COLUMN, line + SUN_HALF, 0x20, true);
    }
    for (int i = 0; i < CLOUDS; i++)
        draw_wide_cloud(wide[i].column, wide[i].place, upper);
    for (int i = 0; i < CLOUDS; i++)
        draw_round_cloud(round[i].column, round[i].place, upper);
    for (int i = 0; i < COUNT(wide_beside) && view.x != 0; i++)
        draw_wide_cloud(wide_beside[i].column, wide_beside[i].place, upper);
    for (int i = 0; i < COUNT(round_beside) && view.x != 0; i++)
        draw_round_cloud(round_beside[i].column, round_beside[i].place, upper);
}
