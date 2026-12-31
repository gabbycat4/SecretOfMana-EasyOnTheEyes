/* comfort_page.h: the pause menu's page "Easy on the Eyes": a row for each choice of eyes/comfort.h, below them what the chosen one does, and Back. */
#ifndef SOM_PAUSE_COMFORT_PAGE_H
#define SOM_PAUSE_COMFORT_PAGE_H

#include "eyes/comfort.h"
#include "pause/canvas.h"

enum { COMFORT_BACK = COMFORTS };       /* what can be chosen: a row, or this */

/* All that the picture depends on. */
typedef struct ComfortLook { int chosen; int now[COMFORTS]; unsigned rate; } ComfortLook;
void comfort_look(ComfortLook *look, int chosen);
void comfort_draw(Canvas *c, const ComfortLook *look);

int comfort_at(int x, int y);           /* -1: none */
int comfort_beside(int item, int step); /* down with 1, up with -1 */

#endif
