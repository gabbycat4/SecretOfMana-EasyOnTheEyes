/*
 * slots_page.h: the pause menu's two lists of the save states (save/quick_save.h): when each was made, the leader's level and the place, in the
 * colour that says how it goes on; below them what the chosen one does, and Back. The list to save in does not have the one to go back.
 */
#ifndef SOM_PAUSE_SLOTS_PAGE_H
#define SOM_PAUSE_SLOTS_PAGE_H

#include "pause/canvas.h"
#include "save/quick_save.h"

enum { SLOTS_BACK = SLOTS };            /* what can be chosen: a slot, or this */

/* All that the picture depends on. */
typedef struct SlotsLook {
    bool saves;                         /* the list to save in, not the one to load from */
    int chosen;
    struct { u8 kind, level, place; char date[SAVE_DATE]; } slots[SLOTS];
} SlotsLook;
void slots_look(SlotsLook *look, bool saves, int chosen);
void slots_draw(Canvas *c, const SlotsLook *look);

int slots_begin(bool saves);            /* what is chosen as it opens: the first empty one that has a number, or the one made last */
int slots_at(int x, int y, bool saves);                 /* -1: none */
int slots_beside(int item, int step, bool saves);       /* down with 1, up with -1 */

#endif
