/* rate.c: how many pictures a second the screen shows (rate.h). A step of the game is a sixtieth of a second. */
#include "eyes/rate.h"

#include <stdlib.h>

#include "nshvc/nshvc.h"
#include "system/types.h"

enum { STEPS_A_SECOND = 60, STEPS_COUNTED = 2 * STEPS_A_SECOND };

static u64 first_step;
static u32 pictures;
static unsigned rate;

/* What screens are made for, and near enough to it: 239.8 is called 240. */
static unsigned usual(unsigned counted)
{
    static const u16 rates[] = { 60, 72, 75, 90, 100, 120, 144, 165, 175, 180, 200, 240, 280, 300, 360, 480, 500 };

    for (int i = 0; i < COUNT(rates); i++)
        if (abs((int)counted - rates[i]) * 50 <= rates[i])
            return rates[i];
    return counted;
}

void rate_picture(void)
{
    const u64 step = nshvc_updates(), steps = step - first_step;

    if (steps >= STEPS_COUNTED) {
        /* more steps than were asked for: the game stood still, or was hidden */
        if (steps < STEPS_COUNTED + STEPS_A_SECOND / 4)
            rate = usual((unsigned)((pictures * STEPS_A_SECOND + steps / 2) / steps));
        first_step = step;
        pictures = 0;
    }
    pictures++;
}

unsigned rate_of_screen(void) { return rate; }
