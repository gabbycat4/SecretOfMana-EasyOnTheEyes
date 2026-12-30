/* flight_horizon.h: the far hills and the sky above the ground, two layers that move past as the flyer turns. */
#ifndef SOM_ENGINE_FLIGHT_HORIZON_H
#define SOM_ENGINE_FLIGHT_HORIZON_H

#include "system/types.h"

/* Draws more clouds into TILES_FLIGHT, behind the tiles of the game's data, for a view that is wider than the original's. */
void FlightMakeClouds(void);

/* The layers for g.flight_heading, which it makes a multiple of 4; their scroll begins at 0. */
void FlightPlaceHorizon(void);

/* One frame's turn, to the right or the left. The near layer goes by 7 dots and the far one by 5 with steps 4, by half
   of that with any other number. A new column that comes into sight is on the screen at once. */
void FlightTurnHorizon(bool right, int steps);

/* Sets the picture's scroll across of layers 1 and 2 to where the horizon stands. */
void FlightHorizonShow(void);
/* The same of layer 0 or 1, in 256ths of a dot, going on where the map comes round. */
s32 FlightHorizonScroll(int layer);

#endif
