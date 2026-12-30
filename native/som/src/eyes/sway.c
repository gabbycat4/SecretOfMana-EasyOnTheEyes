/* sway.c: how the picture shakes (sway.h). */
#include "eyes/sway.h"

#include <math.h>

#include "eyes/comfort.h"
#include "eyes/even.h"
#include "video/video.h"

enum { FULL = 256 };

static KEEP struct Sway {
    u32 scene;
    bool down;                          /* not across */
    u16 steps;                          /* since it began */
    u16 strength;                       /* up to FULL */
    GlideWay now;
} sway;

bool sway_wanted(void) { return comfort_of(COMFORT_SHAKING) != SHAKING_ORIGINAL && even_poses(); }

GlideWay sway_now(void) { return sway.now; }

void sway_step(bool shakes, bool down)
{
    enum { TURN = 12, DOTS = 3 * GLIDE_PARTS / 2, GROWS = 32, GOES = 20, TIRES = 2, STRONG_FOR = 60 };
    s32 far;

    if (sway.scene != picture.scene || !sway_wanted() || comfort_of(COMFORT_SHAKING) == SHAKING_OFF) {
        sway = (struct Sway){ .scene = picture.scene };
        return;
    }
    if (sway.strength == 0) {
        sway.down = down;
        sway.steps = 0;
    }
    if (shakes && down == sway.down) {
        const int goal = sway.steps < STRONG_FOR ? FULL : FULL / 2;

        if (sway.strength < goal)
            sway.strength = (u16)(sway.strength + GROWS < goal ? sway.strength + GROWS : goal);
        else
            sway.strength = (u16)(sway.strength - TIRES > goal ? sway.strength - TIRES : goal);
    } else {
        sway.strength = (u16)(sway.strength > GOES ? sway.strength - GOES : 0);
    }
    sway.steps++;
    far = (s32)lrintf(sinf((float)(sway.steps % TURN) * 6.2831853f / TURN) * (float)(DOTS * sway.strength / FULL));
    sway.now = sway.down ? (GlideWay){ 0, far } : (GlideWay){ far, 0 };
    if (sway.steps == 60 * TURN)        /* it does not count over */
        sway.steps = 10 * TURN;
}
