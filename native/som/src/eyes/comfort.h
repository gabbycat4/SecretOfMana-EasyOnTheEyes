/*
 * comfort.h: Easy on the Eyes: what the player has chosen on the pause menu's page of that name (pause/comfort_page.h).
 *
 * It is about what is shown, but for one: even slanting ways change how far the leader goes. The choices are a file of their own, "eyes.sav", beside the saved games.
 */
#ifndef SOM_EYES_COMFORT_H
#define SOM_EYES_COMFORT_H

#include "system/types.h"

/* The rows of the page. The first choice of each is the usual one, and behind the last comes the first. A new row goes to the end. */
typedef enum Comfort { COMFORT_CAMERA, COMFORT_SLANTS, COMFORT_FLASHES, COMFORT_SHAKING, COMFORT_STEPS, COMFORT_SOFTENING, COMFORT_PICTURES,
               COMFORTS } Comfort;
enum { CAMERA_GENTLE, CAMERA_SOFT, CAMERA_INSTANT };    /* how the shown camera sets out and stops (eyes/even.h) */
enum { SLANTS_EVEN, SLANTS_ORIGINAL };                  /* slantwise as fast as straight on, or full speed both ways at once */
enum { FLASHES_CALM, FLASHES_ORIGINAL };                /* the ground white in every other step, and a beaten boss's burst (eyes/calm.h) */
enum { SHAKING_GENTLE, SHAKING_OFF, SHAKING_ORIGINAL };  /* of the ground (eyes/sway.h) */
enum { STEPS_SOFT, STEPS_ORIGINAL };                    /* a hero's head from pose to pose (eyes/even.h) */
enum { SOFTENING_OFF, SOFTENING_LIGHT, SOFTENING_MEDIUM, SOFTENING_STRONG };    /* of a picture that stands (eyes/still.h) */
enum { PICTURES_SCREEN, PICTURES_60 };                  /* a second: as many as the screen shows, or one for each step of the game */

void comfort_open(void);                /* once, in init() */
int comfort_of(Comfort row);
void comfort_turn(Comfort row, int by); /* to the next choice, or the one before with -1 */

#endif
