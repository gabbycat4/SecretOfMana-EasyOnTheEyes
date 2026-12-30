/*
 * soar.h: Easy on the Eyes: the flight, on Flammie's back and out of the cannon.
 *
 * The original gives the ground a matrix of whole 256ths and a place on a whole dot, 60 times a second: near the lower edge of the picture it jumps by
 * up to three dots for that, while it turns, sinks or goes by. Here the ground of each picture is worked out anew from where the flight is between
 * its last two steps, with fractions (nshvc_mode7_rows), and the hills, the clouds, the haze and the compass go with it.
 *
 *  - The heading and the height are at the weighted middle of their last ones, as the camera's place on a map (eyes/even.h, eyes/comfort.h): when a
 *    button is let go, the original goes on turning by fits and starts, five of them, further and further apart.
 *  - The place goes on by the true speed, of which the original takes whole dots only, and it sets out and stops within an eighth of a
 *    second. It keeps to the game's within a dot or so when it stands.
 *  - The slanted ground gets narrower from one line of the window to the next, not from one of the original's to the next.
 *  - The parts of Flammie were drawn in turn, half of them in each step, and hopped from line to line. All are drawn in each, and sway.
 *  - The shadow was there in every other step only, black: it flickered. It is there in all of them, half as dark.
 *
 * Steering, landing and all else go by the game's own numbers. What the steps leave is kept with the game's state (system/kept.h), but the game never
 * asks for it. SOM_GLIDE=0 and a network game have the original's flight.
 */
#ifndef SOM_EYES_SOAR_H
#define SOM_EYES_SOAR_H

#include "eyes/glide.h"

/* Whose sprite it is, in a flight (Sprite.figure): the creature's six parts, and what goes with the heading. */
enum { SOAR_PARTS = 6, SOAR_PART = 1, SOAR_COMPASS = SOAR_PART + SOAR_PARTS, SOAR_HOVER };

/* ---- from the game's steps ---- */
void soar_begin(void);                              /* a flight is set up */
void soar_moved(int slowness, bool backwards);      /* a step by the pad: the speed is a divisor */
void soar_part(int part, float x, float y, int put_x, int put_y);   /* where a part is, and the dot it has been drawn at */
void soar_hover(int put_x, int put_y);              /* where the hovering thing has been drawn */
void soar_step(void);                               /* the pass is over */

/* The show of Flammie's coming (mode7/flammie_show.c), of what is seen in this step: so many lines the view has climbed; and Flammie, turned by `angle` of
   72, `size` times as large (0: not there) and so far down, turning round the dot `middle` of his picture. */
void soar_arrival(int climbed, int angle, float size, int down, int middle);

/* ---- for the drawing ---- */
void soar_tell(bool flies, bool arrives);           /* a step has come: it is a flight that can be seen, or Flammie's coming, or neither */
void soar_start(float between);
bool soar_on(void);
float soar_speed(void);                             /* how many dots of the screen the ground under it has gone in the last step, in the lower middle */
int soar_horizon(void);                             /* the last line of the hills; from above the one over the picture */
void soar_ground(int first, int lines, int round);  /* the ground's rows, from this line on; it comes round after so many dots */
void soar_haze(int lines);                          /* and the haze over it, down to this line */
bool soar_arrives(void);                            /* it is that show: */
void soar_arrival_ground(int above);                /* Flammie, in a picture whose first line is so many above the original's */
int soar_climbed(void);                             /* the sky's first black line */
GlideWay soar_layer(int layer);                     /* to be added to the scroll of the hills and of the sky */
GlideWay soar_figure(int figure);                   /* and to the place of a sprite */

#endif
