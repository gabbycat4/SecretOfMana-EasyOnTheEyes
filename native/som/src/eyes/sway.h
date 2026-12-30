/*
 * sway.h: Easy on the Eyes: how the picture shakes, if the player wants it other than in the original (eyes/comfort.h).
 *
 * The original throws the ground two dots aside in every other step, 30 times a second, and leaves the people on it where they are. That is too
 * fast to be seen as a movement: it is a blur. GENTLE: the ground and everybody on it sway together, five times a second and a dot and a half to
 * either side. It sets in and ends softly, and one that lasts is half as strong after a while. OFF: nothing moves.
 *
 * Everything else about the shaking, how long it lasts and what waits for it, is as before. In a network game it is the original's.
 */
#ifndef SOM_EYES_SWAY_H
#define SOM_EYES_SWAY_H

#include "eyes/glide.h"

bool sway_wanted(void);                         /* the original's shaking is not to be shown */
void sway_step(bool shakes, bool down);         /* in each frame of a map */
GlideWay sway_now(void);                        /* to be added to where the ground is seen from */

#endif
