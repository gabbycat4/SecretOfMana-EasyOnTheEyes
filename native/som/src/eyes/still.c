/* still.c: a picture that stands still looks as one that moves (still.h). */
#include "eyes/still.h"

#include "eyes/comfort.h"
#include "eyes/glide.h"
#include "eyes/soar.h"
#include "nshvc/nshvc.h"

static u64 step_number;
static float now, before;               /* how much of the softness the last step had, and the one before: 1 stands */
static float shown;

static float strength(void)
{
    static const float strengths[] = { [SOFTENING_OFF] = 0, [SOFTENING_LIGHT] = 0.25f, [SOFTENING_MEDIUM] = 0.4f, [SOFTENING_STRONG] = 0.65f };

    return glide_wanted() ? strengths[comfort_of(COMFORT_SOFTENING)] : 0;
}

/*
 * What is lacking. The two kinds of softness add up by the squares of their widths. The mean of 1 2 1 at a distance of d has a square of d * d / 2, of
 * which `strength` is taken. Eyes that follow v dots a step see each of its 4 pictures smeared over v / 4: a square of v * v / (12 * 4 * 4).
 */
static float lacking(void)
{
    enum { PICTURES = 4, SMEAR = 12 * PICTURES * PICTURES };
    const float speed = soar_on() || soar_arrives() ? soar_speed() : glide_speed();
    const float all = strength() * STILL_REACH * STILL_REACH / 2, has = speed * speed / SMEAR;

    return all <= 0 || has >= all ? 0 : 1 - has / all;
}

void still_start(float between)
{
    const float most = 1.0f / 6;        /* a step: it never pops, whatever the ground does */
    const u64 number = nshvc_updates();

    if (number != step_number) {
        const float wanted = lacking();

        step_number = number;
        before = now;
        now = wanted > now + most ? now + most : wanted < now - most ? now - most : wanted;
    }
    shown = before + (now - before) * (between <= 0 ? 0 : between >= 1 ? 1 : between);
}

float still_softening(void) { return strength() * shown; }
