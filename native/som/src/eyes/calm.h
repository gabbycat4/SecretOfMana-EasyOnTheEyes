/*
 * calm.h: Easy on the Eyes: two flashes of the game in a calm form, if the player wants it (eyes/comfort.h).
 *
 *  - 22 scenes, and the scripts of some people, make the ground white in every other step (SCREEN_FLICKERS): 30 times a second. In its place the
 *    ground gets a little lighter, slowly, and as slowly dark again. Everything that waits for the flicker waits as long as before.
 *  - A beaten boss's colours go round in every step for almost a second, among blasts that are white and then red, and then it bursts into dots
 *    that change between red and white in every step. The colours stand still, the blasts are softer, and each dot keeps one colour.
 *
 * Others stay as they are. In a network game all are the original's.
 */
#ifndef SOM_EYES_CALM_H
#define SOM_EYES_CALM_H

#include "system/types.h"

bool calm_flashes(void);
void calm_step(bool flickers);          /* in each frame of a map: whether the ground would flicker now. Sets picture.glow */

#endif
