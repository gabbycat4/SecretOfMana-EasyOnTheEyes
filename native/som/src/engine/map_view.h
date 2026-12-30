/* map_view.h: the map in a view larger than the original's screen. docs/som/native/VIEW.md has the rules. */
#ifndef SOM_ENGINE_MAP_VIEW_H
#define SOM_ENGINE_MAP_VIEW_H

#include "engine/map_parts.h"
#include "video/view.h"

/* ---- what the drawing of the map tells: these fields now look as they are laid ---- */
void MapViewRowDrawn(const MapLayer *layer, int row);
void MapViewFieldDrawn(const MapLayer *layer, int row, int column);
void MapViewAllDrawn(void);
void MapViewLaid(void);                 /* the map's fields were laid anew: its edges and rooms are to be worked out again */
void MapViewForget(void);               /* it is another map */
void MapViewTurned(void);               /* it is seen from another place (engine/views.h) */

void MapViewEmptied(void);              /* video_init() has emptied the two wide maps */

/* ---- the end of a frame ---- */
void MapViewFollow(void);               /* the scrolls just set belong to where the layers stand now */
void MapViewUpdate(void);               /* at the end of every update: brings picture.wide and its maps up to date */

/* ---- where the view lies ---- */
/* The original's screen goes with the hero and never sees the end of a map, for each was made just large enough for it. A wider view would, so it stops
   there: it lies aside of the original's screen, so many dots to the right, or to the left below 0. The game knows nothing of it, all places on
   "the screen" are those on the original's. 0 on everything that is no map, and in a view that is not wider. */
int MapViewAside(void);
int MapViewAsideOf(u16 scroll_x);       /* for another scroll than the one in g */
/* The first column of the view, and the first behind it, counted from the original's screen. */
int MapViewSpare(void);                  /* fields put together on each side of the view, for a camera that is shown behind (eyes/even.h) and for the shaking */
static inline int MapViewLeft(void) { return MapViewAside() - view.x; }
static inline int MapViewRight(void) { return MapViewAside() + SCREEN_ACROSS + view.x; }

/* ---- for the objects ---- */
/* The place on a layer of the map that is at the screen's left or upper edge, which can lie before the first field. False: the map comes round there, or
   the view is not larger, and the scroll alone tells it. */
bool MapViewEdgeAcross(bool second_plane, int *at);
bool MapViewEdgeDown(bool second_plane, int *at);
/* Whether a place on the screen lies beside the original's one, on a field that is not shown as itself. */
bool MapViewHidesPlace(bool second_plane, int x, int y);
/* Whether a field belongs to a room that is not shown from here. Never in a view of the original's size. */
bool MapViewHidesField(bool second_plane, int column, int row);

#endif
