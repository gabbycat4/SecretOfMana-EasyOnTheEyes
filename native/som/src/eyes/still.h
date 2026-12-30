/*
 * still.h: Easy on the Eyes: a picture that stands still looks as one that moves.
 *
 * A monitor holds each picture until the next one comes. Eyes that follow the ground go on meanwhile, so what moves looks a little soft, and the moment
 * it stops, razor sharp: a small flash at every start and stop, the more the finer the pattern is, as the paving of Northtown. So a picture that stands
 * is softened a little (nshvc_screen.soften), the less the faster the ground goes: as much as is still lacking to the softness that the motion makes by
 * itself. With "Strong" that is what walking has, two dots a step.
 *
 * How far the softness reaches goes by the game's dots, not by the window's pixels: a quarter of a dot, whatever the monitor. The pause menu stays sharp.
 * It is for drawing alone: nothing of it is the game's state, and SOM_GLIDE=0 has none of it.
 */
#ifndef SOM_EYES_STILL_H
#define SOM_EYES_STILL_H

#define STILL_REACH 0.25f

void still_start(float between);        /* before a picture, when it is known how it glides */
float still_softening(void);            /* for this picture, 0 to 1 */

#endif
