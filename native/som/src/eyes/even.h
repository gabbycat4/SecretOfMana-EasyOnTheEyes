/*
 * even.h: Easy on the Eyes: where everybody and the ground are shown, when the game moves them by fits and starts.
 *
 *  - Townspeople take a step in one frame of two, three or more and stand in the others (Actor.pace).
 *  - The two heroes that nobody leads go a little faster than the leader, and halt when they are near him.
 *  - On stairs everybody walks for four frames and stands for four, and the picture with him.
 *
 * So each is shown at the middle of the places he had in the last frames, as many as make whole turns of his rhythm: that leaves nothing of
 * it to be seen. He sets out and stops softly for it. Of the leader and the ground, which stay together, that is done on stairs alone: a turn
 * there is 8 frames for all. Who has stood for so many frames is shown where he is, on a whole dot.
 *
 * The places are kept with the game's state, so that a step run ahead (system/kept.h) leaves nothing behind; but the game itself never asks for
 * them: walls, talk and blows go by its own places. In a network game nothing is evened.
 */
#ifndef SOM_EYES_EVEN_H
#define SOM_EYES_EVEN_H

#include "eyes/glide.h"

enum { EVEN_MARGIN = 8 };               /* so many dots can the ground be shown aside of where it is, so what is as near to the picture is drawn */

/* The heroes also changed between walking, running and standing with every halt, on stairs seven times a second. So on stairs they go on walking, and
   the two who follow have the pose that suits the speed they are shown at. It is the one thing here that the game keeps (Actor.animation); little
   but the picture comes of it. */
bool even_poses(void);
typedef enum Going { GOING_BY_HIS_STEP, GOING_AT_A_WALK, GOING_AT_A_RUN } Going;
struct Actor;
Going even_going(const struct Actor *a, bool ran);

void even_step(void);                   /* behind each step of the game, when the view has followed */

/* What is to be added to the place on the map, in 256ths of a dot. */
GlideWay even_actor(int number);
GlideWay even_layer(int layer);

#endif
