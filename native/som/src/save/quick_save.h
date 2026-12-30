/*
 * quick_save.h: the save states: games held in the middle of whatever goes on, each in a file beside the saved games. The pause menu makes and
 * loads them, and so do two keys and the triggers while the game is played; docs/som/native/PAUSE.md has the rules.
 *
 * One is the game's whole state (system/kept.h), so it goes on from the very frame. That state has the form this build of the program
 * gives it, so another build cannot load it. But with it goes what the game's own saving keeps, and the door the party came in by: from these any
 * build can begin the game at that place again, if the party stood free there.
 */
#ifndef SOM_QUICK_SAVE_H
#define SOM_QUICK_SAVE_H

#include "save/save.h"

/* The one made and loaded at once, those with a number, and what was played before the last one was loaded. */
enum { SLOT_QUICK, SLOT_FIRST, SLOT_LAST = 9, SLOT_UNDO, SLOTS };

typedef enum SlotKind {
    SLOT_EMPTY,
    SLOT_EXACT,                 /* it goes on from the very frame */
    SLOT_PLACE,                 /* of another build: from the door of the place */
    SLOT_LOST                   /* of another build, and made in a fight, a talk, a flight: it cannot be loaded */
} SlotKind;

void quick_save_open(void);             /* once, when the program starts, after data_load() */
SlotKind quick_save_kind(int slot);
bool quick_save_can_load(int slot);
bool quick_save_any(void);              /* one of them is not empty */
int quick_save_newest(void);            /* of those that can be loaded, but for the one to go back; SLOTS: there is none */
const SavedGame *quick_save_shown(int slot);    /* what is in one that is not empty; its number counts how often it was made */
enum { SAVE_DATE = 24 };
bool quick_save_date(int slot, char text[SAVE_DATE]);   /* day and time; false: nobody noted them */

/* Both in a real update, between two turns of the game and with the sound held. */
bool quick_save_make(int slot);         /* false: it could not be written */
bool quick_save_load(int slot, bool keeps);     /* false: it could not be read, and nothing has changed. keeps: what is played now goes to SLOT_UNDO */

#endif
