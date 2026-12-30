/* text_start.h: the menus that are opened from outside the field: the choice of a game behind the title, and the saving. */
#ifndef SOM_TEXT_START_H
#define SOM_TEXT_START_H

#include "system/flow.h"
#include "system/step.h"

/* A part of the game (FlowPart): shows the saved games and starts the chosen one. When the menu was left untouched too
   long (g.menu_idled_out), the title starts again. */
Progress MenuTitleChoice(void);

/* Opens the menu for saving; `map` is where the saved game will go on. */
Progress SaveMenuOpen(int map);
void StartFromCopy(const u8 *copy, WayIn way);   /* what MenuTitleChoice() does with a chosen file, with a save state's (system/step.h) */

#endif
