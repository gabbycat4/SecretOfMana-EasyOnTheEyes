/*
 * glide.h: Easy on the Eyes: the picture between two steps of the game.
 *
 * The game goes a step 60 times a second; a screen can show more pictures than that. Each picture is drawn on the way from the last step but
 * one to the last: never past it, so nothing is guessed. The picture is a step late for it, which the step run ahead gives back.
 *
 *  - A map's two layers go by where they stand on the map (Picture.wide), not by their tile maps, which are put together anew on the way.
 *  - All sprites of one figure go by the way of the spot they were put at (Sprite.figure): a pose changes at once and never tears.
 *  - Who was not there a step ago comes with the ground. A new place, or a jump of more than JUMP_DOTS, is a cut.
 *  - What stands on the screen, as the talk and the status line, stays.
 *
 * It is for drawing alone: nothing of it is the game's state, so nothing is marked KEEP, and the game never asks for it. SOM_GLIDE=0 draws the
 * picture as the game has it.
 */
#ifndef SOM_EYES_GLIDE_H
#define SOM_EYES_GLIDE_H

#include "system/types.h"

enum { GLIDE_LAYERS = 2, GLIDE_PARTS = 256 };           /* places are in 256ths of a dot */
typedef struct GlideWay { s32 x, y; } GlideWay;         /* to the right and down */

/* Whose sprite it is, by the parts that go ways of their own. 0 is nobody. */
enum { FIGURE_BODY, FIGURE_SHADOW, FIGURE_HELD, FIGURE_GATHER, FIGURE_MISSILES, FIGURE_SHOTS = FIGURE_MISSILES + 3, FIGURE_FIRST_DIGIT = FIGURE_SHOTS + 3, FIGURE_LAST_DIGIT,
       FIGURE_PARTS };                  /* the outer digits of a number swing lower than the middle one, which is what he holds */
enum { FIGURES_WANDERING = 160, FIGURES_RING = 224, FIGURES = 256 };    /* the first of those that go over the picture, and of the ring menu's sprites */

/* A hero's head goes softly from one pose to the next (even.h): where it is in this pose and where it is to be seen, both from where he stands. */
enum { GLIDE_HEADS = 3 };
typedef struct GlideHead {
    bool there;
    GlideWay pose, soft;
    s16 top, feet;                      /* first line of his picture and the last */
} GlideHead;

/* What of a step's picture moves. */
typedef struct GlideStep {
    bool glides;                        /* it is a map that can be seen */
    u32 scene;
    int ground;                         /* the layer that the heroes walk on */
    bool wide[GLIDE_LAYERS];
    GlideWay layer[GLIDE_LAYERS];       /* where each stands */
    GlideWay round[GLIDE_LAYERS];       /* and after how much it comes round */
    GlideWay layer_even[GLIDE_LAYERS];  /* so much of that is not in the game's picture (even.h) */
    bool there[FIGURES];
    GlideWay figure[FIGURES];           /* on the screen */
    GlideWay figure_even[FIGURES];      /* the same of theirs; of nobody's, one on the ground */
    GlideHead head[GLIDE_HEADS];
} GlideStep;

bool glide_wanted(void);
/* Before a picture is drawn: 0 the last step but one, 1 the last. True: a step has come since, and has to be told with glide_step(). */
bool glide_asks(void);
void glide_step(const GlideStep *step);
void glide_start(float between);
/* THE WINDOW'S PIXELS. A dot is so many of them across and down, seldom a whole number. The ground stands on whole ones in every picture: else the edges
   of its dots lie elsewhere between two pixels each time, and a fine pattern, as the paving of Northtown, shimmers while one walks. Who stands on
   the ground goes with it; who moves is where he is. */
void glide_pixels(float across, float down);
void glide_forget(void);                /* another state has been put in place */

float glide_speed(void);                /* how many dots the ground has gone in the last step, 0 where nothing glides */
bool glide_on(void);                    /* this picture glides */
GlideWay glide_layer(int layer);        /* to be added to the layer's scroll */
GlideHead glide_head(int hero);         /* soft: how far his head is to be drawn aside, his feet not at all; not there: nothing of that */
GlideWay glide_figure(int figure);      /* and to the place of a sprite; of nobody's, one on the ground */

#endif
