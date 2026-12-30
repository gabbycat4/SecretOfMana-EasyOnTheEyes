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
 * THE CAMERA. The game's own stands still while the leader is in the middle of the picture, and then goes at his full speed from one step to the
 * next. The one that is shown is at the weighted middle of its last places (eyes/comfort.h): Gentle of 15 and Soft of 31, which are twice 8 and
 * twice 16 taken together, so that nothing of the stairs is left in it either. Its speed grows and shrinks evenly, it is never where the game's
 * has not been, and it comes to rest exactly where that one is. How far it stays behind has an end, so that nobody walks out of the picture.
 * It takes a view that is put together anew (map_view.c); in one of the original's size the picture has no room for it.
 *
 * ENEMIES AND WHAT FLIES. The big enemies have their places in parts of a dot, and are shown there and not at the whole dot below. What is thrown, shot or
 * cast, and a number over a head, go a whole number of dots in each step, now one more and now one less: they are shown at the weighted middle of their
 * last places. Whoever is struck trembles, a dot in every other step: he sways softly instead, as the ground does (eyes/sway.h).
 *
 * THE RING MENU. For it the game pushes the map up to 28 dots down in two steps, and back again behind it. It is shown going there in half a second, with
 * everybody on it, while the ring comes in to where it will be.
 *
 * The places are kept with the game's state, so that a step run ahead (system/kept.h) leaves nothing behind; but the game itself never asks for
 * them: walls, talk and blows go by its own places. In a network game nothing is evened.
 */
#ifndef SOM_EYES_EVEN_H
#define SOM_EYES_EVEN_H

#include "eyes/glide.h"

/* So many dots can the ground be shown aside of where it is, at the most; what is as near to the picture is therefore drawn too. */
int even_reach_across(void);
int even_reach_down(void);

/* The heroes also changed between walking, running and standing with every halt, on stairs seven times a second. So on stairs they go on walking, and
   the two who follow have the pose that suits the speed they are shown at. It is the one thing here that the game keeps (Actor.animation); little
   but the picture comes of it. */
bool even_poses(void);
typedef enum Going { GOING_BY_HIS_STEP, GOING_AT_A_WALK, GOING_AT_A_RUN } Going;
struct Actor;
Going even_going(const struct Actor *a, bool ran);

/* A step of the leader that goes across and down at once is shortened so that he is as fast as straight on, if the player wants it (eyes/comfort.h): 11
   dots in 8 steps in place of 16, dashing 17 in place of 24. They are whole dots, so for walls and doors there is nothing new, and he is shown at the
   parts of a dot between them. One who goes along a wall has his full speed. This one changes the game, so a network game has none of it. */
void even_slant(const struct Actor *a, s8 *across, s8 *down);

void even_step(void);                   /* behind each step of the game, when the view has followed */

/* What the drawing tells: a big enemy is shown at his place (Actor.boss), and somebody is drawn so far aside because he trembles. */
void even_shown(const struct Actor *a);
void even_trembles(const struct Actor *a, int across, int down);
void even_layer_noted(const struct Actor *a);           /* the second layer is this one, */
void even_layer_shown(void);                            /* and is placed where he was then */

/* THE STRIDE. A hero's picture changes every fifth step, and in the wide stride his head is up to 5 dots lower than in the pose before: he goes evenly,
   but his head hops. If the player wants it (eyes/comfort.h) the head goes there within a few steps, his feet stay where they are, and what is between
   gives way line by line (video.c). Told when his picture has been made, and when it is drawn. */
void even_pose_made(const struct Actor *a);
void even_pose_drawn(const struct Actor *a);
GlideHead even_head(int hero);

/* What is to be added to the place on the map, in 256ths of a dot. */
GlideWay even_actor(int number);
GlideWay even_part(int number, int part);       /* the same of what is his: FIGURE_ (eyes/glide.h) */
GlideWay even_layer(int layer);
GlideWay even_room(void);               /* so much of the ground's is the way to where the ring menu has moved it */

#endif
