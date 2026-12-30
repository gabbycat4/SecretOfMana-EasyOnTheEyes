/*
 * comfort.h: Easy on the Eyes: what the player has chosen on the pause menu's page of that name (pause/comfort_page.h).
 *
 * It is about what is shown, not about the game. The choices are a file of their own, "eyes.sav", beside the saved games.
 */
#ifndef SOM_EYES_COMFORT_H
#define SOM_EYES_COMFORT_H

#include "system/types.h"

/* The rows of the page. The first choice of each is the usual one, and behind the last comes the first. A new row goes to the end. */
typedef enum Comfort { COMFORT_CAMERA, COMFORTS } Comfort;
enum { CAMERA_GENTLE, CAMERA_SOFT, CAMERA_INSTANT };    /* how the shown camera sets out and stops (eyes/even.h) */

void comfort_open(void);                /* once, in init() */
int comfort_of(Comfort row);
void comfort_turn(Comfort row, int by); /* to the next choice, or the one before with -1 */

#endif
