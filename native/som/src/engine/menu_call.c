/* menu_call.c: from the field into the ring menu and back: palettes and sprite colours kept meanwhile. */
#include "engine/menu_call.h"

#include "engine/screen_colours.h"
#include "eyes/even.h"
#include "menu/ring_menu.h"

enum { FIRST_OF_FIELD = 64, PALETTE = 0x0E00, PALETTE_4 = 0x0800 };

static KEEP u16 looks[SPRITES];         /* of the field's sprites, before the menu's palettes */

static void keep_looks(void)
{
    for (int i = FIRST_OF_FIELD; i < SPRITES; i++)
        looks[i] = g.sprites[i].look;
}

/* A palette of the half that the menu uses becomes the first of the other. */
static u16 menu_look(u16 look)
{
    const bool upper = (look & PALETTE) >= PALETTE_4;

    if (upper == g.object_palettes_swapped)
        return look;
    return (u16)((look & ~PALETTE) | (upper ? 0 : PALETTE_4));
}

/* Only those that are still as the menu's palettes made them: a screen that came from the ring may have drawn others. */
static void looks_back(void)
{
    for (int i = FIRST_OF_FIELD; i < SPRITES; i++)
        if (g.sprites[i].look == menu_look(looks[i]))
            g.sprites[i].look = looks[i];
}

static void change_palettes(void)
{
    for (int i = FIRST_OF_FIELD; i < SPRITES; i++)
        g.sprites[i].look = menu_look(g.sprites[i].look);
}

/*
 * @routine C1:CB38 MenuOpenRing
 * WHAT IT DOES: Opens the ring menu from the field and carries out what was chosen there. A movement of all colours stands
 * still meanwhile, and the menu shows the plain ones.
 */
Progress MenuOpenRing(Actor *opener, Actor *owner)
{
    enum { BEGIN, OPEN, RING, LEAVE };
    static KEEP Step step;
    static KEEP Actor *for_opener, *for_owner;
    KEPT_LINK(for_opener);
    KEPT_LINK(for_owner);
    static KEEP ColourShift shift;      /* only its marks count: the colours reached stay in g.colour_shift */

    switch (step_at(&step)) {
    case BEGIN:
        for_opener = opener;
        for_owner = owner;
        /* Easy on the Eyes: the sprites change their palettes together with the colours in them. In the original they do it a frame before, and get them
           back a frame after: everybody but the heroes is in wrong colours for a moment, twice. */
        if (even_poses())
            ScreenSpriteColoursKeep();
        else
            ScreenKeepColours();
        g.blank_wanted = WANT_FRAME;
        step_to(&step, OPEN);
        return WAITING;

    case OPEN:
        shift = g.colour_shift;
        ScreenColoursExchange();
        g.colour_shift.on = false;
        g.colour_shift.sprites_too = false;
        g.colour_shift.goes_back = false;
        g.colour_shift.takes_away = false;
        if (even_poses()) {
            keep_looks();
            change_palettes();
        }
        step_to(&step, RING);
        /* fall through */
    case RING:
        if (RingOpenMember(!g.object_palettes_swapped, for_owner, for_opener) == WAITING)
            return WAITING;
        g.blank_wanted = 0;
        g.colour_shift.on = shift.on;
        g.colour_shift.sprites_too = shift.sprites_too;
        g.colour_shift.goes_back = shift.goes_back;
        g.colour_shift.takes_away = shift.takes_away;
        ScreenColoursExchange();
        ScreenSpriteColoursBack();
        MenuActionStart();
        g.blank_wanted = WANT_BLANK | WANT_COLOURS;
        if (even_poses()) {
            looks_back();
            g.blank_wanted |= WANT_SPRITES;
        }
        step_to(&step, LEAVE);
        return WAITING;

    case LEAVE:
        break;
    }
    return step_end(&step);
}

/*
 * @routine C1:CB88 ScreenKeepColours
 * @routine C1:CB82 ScreenKeepColoursFar
 * WHAT IT DOES: Keeps the sprite palettes and gives the field's sprites on the screen the first palette of the half that the
 * menu leaves alone.
 */
void ScreenKeepColours(void)
{
    ScreenSpriteColoursKeep();
    change_palettes();
}
