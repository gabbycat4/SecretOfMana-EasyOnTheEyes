/* calm.c: two flashes of the game in a calm form (calm.h). */
#include "eyes/calm.h"

#include "eyes/comfort.h"
#include "eyes/even.h"
#include "video/video.h"

bool calm_flashes(void) { return comfort_of(COMFORT_FLASHES) == FLASHES_CALM && even_poses(); }

/* Most flickers are over after a few frames. So that there is something to be seen of them the light grows to LEAST in any case. */
void calm_step(bool flickers)
{
    enum { GROWS = 2, GOES = 1, LEAST = 40, MOST = 80 };         /* in 256ths of the way to white */
    static KEEP bool grows;

    if (!calm_flashes()) {
        grows = false;
        picture.glow = 0;
        return;
    }
    grows = flickers || (grows && picture.glow < LEAST);
    if (grows)
        picture.glow = (u8)(picture.glow + GROWS < MOST ? picture.glow + GROWS : MOST);
    else if (picture.glow > 0)
        picture.glow -= GOES;
}
