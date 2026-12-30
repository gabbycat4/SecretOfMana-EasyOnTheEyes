/*
 * pause.c: the pause menu: opening and shutting it, going about in it, and what its items do. How it looks is in panel.c.
 *
 * Its own controls are fixed and never go through the bindings, so nothing bound can lock a player out: the arrows, the cross or the
 * stick move, Return or the lower button chooses, Escape, Backspace, the right button or the menu button go back, on any controller;
 * a click or a finger chooses what it is on. The card of a save state (card.h) takes the menu's place, and has the same controls.
 * While the game is played F5 or the left trigger saves a state at once, and F6 or the right one loads it, without the menu.
 */
#include "pause/pause.h"

#include <stdio.h>
#include <string.h>

#include "audio/sound.h"
#include "engine/pads.h"
#include "engine/players.h"
#include "input/bindings.h"
#include "input/controls.h"
#include "input/told.h"
#include "input/touch.h"
#include "menu/menu_screens.h"
#include "menu/text.h"
#include "nshvc/nshvc.h"
#include "net/session.h"
#include "net/steps.h"
#include "pause/card.h"
#include "pause/comfort_page.h"
#include "pause/games.h"
#include "pause/notice.h"
#include "pause/panel.h"
#include "pause/slots_page.h"
#include "save/quick_save.h"
#include "system/settings.h"
#include "system/state.h"
#include "system/language.h"

enum { KEY_BACKSPACE = 0x08, KEY_RETURN = 0x0D, KEY_ESCAPE = 0x1B, KEY_LEFT = 0x25, KEY_UP, KEY_RIGHT, KEY_DOWN };
enum { NOTHING = -1 };

/* A phone's system ends its programs itself. */
#if defined(__ANDROID__) || (defined(__APPLE__) && defined(__ENVIRONMENT_IPHONE_OS_VERSION_MIN_REQUIRED__))
static const bool can_quit = false;
#else
static const bool can_quit = true;
#endif

static struct {
    bool open;
    bool on_title;
    int player;                 /* whose controls are shown */
    int chosen;
    int awaiting;               /* the control that waits for its key or button, or NOTHING */
    int asked_again;            /* what wants to be chosen a second time, or NOTHING: a way out, or the end of hosting */
    int opening;                /* updates since it opened, up to PANEL_OPEN */
    Card card;                  /* shown in the menu's place */
    CardAnswer answer;          /* the one the card's corners are on */
    bool on_games;              /* the page of the games that can be joined is shown in the menu's place */
    int game;                   /* what is chosen there */
    bool on_controls;           /* the page of the controls is */
    bool on_comfort;            /* the page "Easy on the Eyes" */
    int comfort;                /* what is chosen there */
    bool on_slots;              /* a list of the save states */
    bool saves;                 /* that to save in, not that to load from */
    int slot;                   /* what is chosen there, and what the card shows */
} menu = { .awaiting = NOTHING, .asked_again = NOTHING };

/* ---- the menu's own controls ---- */

/* What went down in this update. */
typedef struct Presses {
    u16 direction;              /* one BUTTON_ bit, or 0; a held one comes again and again */
    bool choose, back, escape;
    int menu_by;                /* the player whose menu button it was, or NOTHING */
    u16 on_controller[PLAYERS];         /* the buttons themselves, without the stick */
    bool click;                 /* the mouse's button, or a finger that landed */
    float click_x, click_y;
} Presses;

static bool key_pressed(const nshvc_input *in, int key) { return NSHVC_KEY_PRESSED(in, key); }

/* Held, or pressed and already let go again. */
static bool key_down(const nshvc_input *in, int key) { return NSHVC_KEY_HELD(in, key) || key_pressed(in, key); }

static u16 directions_down(const nshvc_input *in)
{
    static const struct { u8 key; u16 on_controller, direction; } ways[] = {
        { KEY_UP, NSHVC_CTL_UP, BUTTON_UP }, { KEY_DOWN, NSHVC_CTL_DOWN, BUTTON_DOWN }, { KEY_LEFT, NSHVC_CTL_LEFT, BUTTON_LEFT },
        { KEY_RIGHT, NSHVC_CTL_RIGHT, BUTTON_RIGHT }
    };
    u16 on_controllers = 0, down = 0;

    for (int player = 0; player < PLAYERS; player++)
        on_controllers |= controls_on_controller(player);
    for (int i = 0; i < COUNT(ways); i++)
        if (key_down(in, ways[i].key) || on_controllers & ways[i].on_controller)
            down |= ways[i].direction;
    return down;
}

/* A new direction at once; the same one again after 24 updates, and then after every 6. */
static u16 direction_wanted(u16 down)
{
    enum { FIRST_WAIT = 24, NEXT_WAIT = 6 };
    static u16 before, repeats;
    static int wait;
    u16 fresh = down & (u16)~before;

    before = down;
    if (fresh != 0) {
        repeats = fresh & (u16)-fresh;
        wait = FIRST_WAIT;
        return repeats;
    }
    if (!(down & repeats)) {
        repeats = 0;
        return 0;
    }
    if (--wait > 0)
        return 0;
    wait = NEXT_WAIT;
    return repeats;
}

/* Read in every update, open or not, so that what is held when the menu opens is no press in it. */
static Presses read_presses(const nshvc_input *in)
{
    static bool pointer_before;
    bool pointer = in->pointer.buttons & 1;
    Presses now = {
        .direction = direction_wanted(directions_down(in)), .choose = key_pressed(in, KEY_RETURN),
        .back = key_pressed(in, KEY_BACKSPACE), .escape = key_pressed(in, KEY_ESCAPE), .menu_by = NOTHING,
        .click = pointer && !pointer_before && in->pointer.inside, .click_x = in->pointer.x, .click_y = in->pointer.y
    };
    float x, y;

    pointer_before = pointer;
    if (touch_landed(&x, &y)) {
        now.click = true;
        now.click_x = x;
        now.click_y = y;
        now.escape |= touch_on_pause() && !menu.open;           /* open, the menu stands over the button */
    }
    for (int player = 0; player < PLAYERS; player++) {
        u16 pressed = controls_pressed_on_controller(player);

        now.on_controller[player] = pressed;
        now.choose |= (pressed & NSHVC_CTL_SOUTH) != 0;
        now.back |= (pressed & NSHVC_CTL_EAST) != 0;
        if (pressed & NSHVC_CTL_MENU && now.menu_by == NOTHING)
            now.menu_by = player;
    }
    return now;
}

/* ---- the items ---- */

/* Start lets a player out of the game, to watch it only. Who plays by touch has none, and does it here; the way back in is on the glass. */
static bool may_watch(void)
{
    int players = 0;

    for (int player = 0; player < PLAYERS; player++)
        players += g.player_hero_bits[player] != 0;
    return !controls_can_be_set(0) && steps_run() && players > 1 && g.player_hero_bits[player_here()] != 0;
}

/* The players whose controls can be set. */
static int players_to_set(void)
{
    int count = 0;

    for (int player = 0; player < PLAYERS; player++)
        count += controls_can_be_set(player);
    return count;
}

/* The page of the controls has nothing but them. */
static u32 controls_there(void)
{
    u32 there = ((1u << BUTTONS) - 1) | 1u << ITEM_DEFAULTS | 1u << ITEM_BACK;

    for (int player = 0; player < PLAYERS && players_to_set() > 1; player++)
        if (controls_can_be_set(player))
            there |= 1u << (ITEM_PLAYER_1 + player);
    return there;
}

static u32 items_there(void)
{
    u32 there = (1u << ITEM_DEFAULTS) - (1u << ITEM_RESUME);

    if (menu.on_controls)
        return controls_there();
    if (!full_screen_offered())
        there &= ~(1u << ITEM_FULL_SCREEN);
    if (!language_offered())
        there &= ~(1u << ITEM_LANGUAGE);
    if (!menu.on_title || language_ask_later == NULL)
        there &= ~(1u << ITEM_ADD_LANGUAGE);
    if (players_to_set() == 0)
        there &= ~(1u << ITEM_CONTROLS);
    if (menu.on_title)
        there &= ~(1u << ITEM_TITLE | 1u << ITEM_QUICK_SAVE);
    if (!quick_save_any())
        there &= ~(1u << ITEM_QUICK_LOAD);
    if (session_state() != SESSION_HOSTS && !session_can_host())
        there &= ~(1u << ITEM_HOST);
    if (!may_watch())
        there &= ~(1u << ITEM_WATCH);
    if (session_is_guest())             /* it is another's game */
        there &= ~(1u << ITEM_QUICK_SAVE | 1u << ITEM_QUICK_LOAD | 1u << ITEM_HOST | 1u << ITEM_LANGUAGE | 1u << ITEM_TITLE);
    else
        there &= ~(1u << ITEM_LEAVE);
    if (!can_quit)
        there &= ~(1u << ITEM_QUIT);
    return there;
}

/* A controller has come or gone while the menu was open, or it was opened by one who has none. */
static void look_who_plays(void)
{
    for (int player = 0; player < PLAYERS && !controls_can_be_set(menu.player); player++)
        if (controls_can_be_set(player))
            menu.player = player;
    if (!controls_can_be_set(menu.player)) {
        menu.awaiting = NOTHING;
        menu.on_controls = false;
    }
    if (!(items_there() >> menu.chosen & 1))
        menu.chosen = menu.on_controls ? ITEM_BACK : ITEM_RESUME;
}

/* The button that does this now: the game has a menu of its own where buttons change places. */
static u16 bound_button(int control)
{
    u16 does = control_button(control);

    return menu.on_title ? does : pad_button_for(menu.player, does);
}

static void open_menu(int player, bool on_title)
{
    menu.open = true;
    menu.on_title = on_title;
    menu.player = player;
    menu.chosen = ITEM_RESUME;
    menu.awaiting = menu.asked_again = NOTHING;
    menu.opening = 0;
    menu.card = CARD_NONE;
    menu.on_games = false;
    menu.on_controls = false;
    menu.on_comfort = false;
    menu.on_slots = false;
    look_who_plays();
    if (!steps_run())                   /* a network game goes on behind it */
        sound_hold(true);
}

/* The last guest has gone, or is put out, while it is open: now it holds the game, and so the sound. */
static void hold_sound_again(void)
{
    static bool went_on;

    if (went_on && !steps_run())
        sound_hold(true);
    went_on = steps_run();
}

static void shut_menu(void)
{
    menu.open = false;
    controls_let_go_first();
    sound_hold(false);
}

/* A way out loses what has not been saved, so it is chosen twice. */
static bool chosen_twice(int item)
{
    if (menu.asked_again == item)
        return true;
    menu.asked_again = item;
    return false;
}

/* ---- the save states ---- */

static void show_card(Card card)
{
    menu.card = card;
    menu.answer = ANSWER_YES;
}

static void make_quick_save(void) { show_card(quick_save_make(menu.slot) ? CARD_SAVED : CARD_NOT_SAVED); }

/* The game that is loaded goes on at once, in this very update. What was played is kept, but at the title nothing is. */
static PauseSays take_quick_save(void)
{
    if (!quick_save_load(menu.slot, !menu.on_title)) {
        show_card(CARD_NOT_LOADED);
        return PAUSE_GAME_HELD;
    }
    shut_menu();
    return PAUSE_GAME_RUNS;
}

static PauseSays answer_card(CardAnswer answer)
{
    Card card = menu.card;

    menu.card = CARD_NONE;
    if (answer == ANSWER_YES && card == CARD_SAVE_OVER)
        make_quick_save();
    if (answer == ANSWER_YES && (card == CARD_LOAD || card == CARD_LOAD_AT_TITLE))
        return take_quick_save();
    return PAUSE_GAME_HELD;
}

/* A click anywhere puts away a card that only tells. */
static PauseSays go_about_card(const Presses *now)
{
    if (now->click) {
        CardAnswer answer = ANSWER_YES;
        int x, y;

        place_on_screen(now->click_x, now->click_y, &x, &y);
        if (card_asks(menu.card))
            answer = card_answer_at(x, y);
        return answer == ANSWER_NONE ? PAUSE_GAME_HELD : answer_card(answer);
    }
    if (now->escape || now->back || now->menu_by != NOTHING)
        return answer_card(ANSWER_NO);
    if (now->direction == BUTTON_LEFT || now->direction == BUTTON_RIGHT)
        menu.answer = menu.answer == ANSWER_YES ? ANSWER_NO : ANSWER_YES;
    return now->choose ? answer_card(menu.answer) : PAUSE_GAME_HELD;
}

static void open_slots(bool saves)
{
    menu.on_slots = true;
    menu.saves = saves;
    menu.slot = slots_begin(saves);
}

/* Over an older one only when that has been shown and asked about. */
static void choose_slot(int item)
{
    menu.slot = item;
    if (item == SLOTS_BACK)
        menu.on_slots = false;
    else if (!menu.saves && quick_save_can_load(item))
        show_card(menu.on_title ? CARD_LOAD_AT_TITLE : CARD_LOAD);
    else if (menu.saves && quick_save_kind(item) != SLOT_EMPTY)
        show_card(CARD_SAVE_OVER);
    else if (menu.saves)
        make_quick_save();
}

static PauseSays go_about_slots(const Presses *now)
{
    if (now->click) {
        int x, y, item;

        place_on_screen(now->click_x, now->click_y, &x, &y);
        item = slots_at(x, y, menu.saves);
        if (item != NOTHING)
            choose_slot(item);
    } else if (now->escape || now->back || now->menu_by != NOTHING) {
        menu.on_slots = false;
    } else if (now->direction == BUTTON_UP || now->direction == BUTTON_DOWN) {
        menu.slot = slots_beside(menu.slot, now->direction == BUTTON_DOWN ? 1 : -1, menu.saves);
    } else if (now->choose) {
        choose_slot(menu.slot);
    }
    return PAUSE_GAME_HELD;
}

/* ---- F5 and F6: saving and loading at once, while the game is played ---- */

static enum AtOnce { DOES_NOTHING, SAVES, LOADS } at_once;
static int waited;                      /* updates: the driver of the sound puts its state aside meanwhile, and the game stands still */

static PauseSays go_on_at_once(bool on_title)
{
    enum { WAITS_MOST = 30 };

    if (!sound_state_ready() && waited < WAITS_MOST) {
        waited++;
        return PAUSE_GAME_HELD;
    }
    if (at_once == SAVES)
        notice_say(quick_save_make(SLOT_QUICK) ? SAYS("SAVED", "セーブしました", "Sauvé", "Gespeichert")
                                               : SAYS("NOT SAVED", "セーブできませんでした", "Non sauvé", "Nicht gespeichert"));
    else
        notice_say(quick_save_load(SLOT_QUICK, !on_title) ? SAYS("LOADED", "ロードしました", "Chargé", "Geladen")
                                                          : SAYS("NOT LOADED", "ロードできませんでした", "Non chargé", "Nicht geladen"));
    at_once = DOES_NOTHING;
    sound_hold(false);
    return PAUSE_GAME_RUNS;
}

/* Not in a network game, which cannot stand still for it. */
static bool begins_at_once(bool on_title)
{
    if (steps_run() || session_is_guest())
        return false;
    if (controls_save_pressed() && !on_title) {
        at_once = SAVES;
    } else if (controls_load_pressed()) {
        if (!quick_save_can_load(SLOT_QUICK)) {
            notice_say(quick_save_kind(SLOT_QUICK) == SLOT_EMPTY ? SAYS("NOTHING SAVED", "なにもありません", "Rien de sauvé", "Nichts gespeichert")
                                                                 : SAYS("OLDER VERSION", "ふるいバージョンです", "Autre version", "Andere Version"));
            return false;
        }
        at_once = LOADS;
    }
    if (at_once == DOES_NOTHING)
        return false;
    waited = 0;
    sound_hold(true);
    return true;
}

/* ---- the games that can be joined ---- */

void pause_open_games(void)
{
    if (menu.open && menu.on_games)
        return;
    open_menu(0, true);
    menu.on_games = true;
    menu.game = GAMES_BACK;
}

/* With a message of why it ended, back is to the search; from there it is to the title. */
static void leave_games(void)
{
    const SessionState state = session_state();

    session_leave();
    if (state == SESSION_OFF || state == SESSION_JOINS) {
        if (session_why() != WHY_NO_NETWORK && session_search())
            return;
    }
    shut_menu();
}

static void choose_on_games(int item)
{
    menu.game = item;
    if (item == GAMES_BACK)
        leave_games();
    else if (session_state() == SESSION_SEARCHES && search_found(item) != NULL)
        session_join(search_found(item));
}

static PauseSays go_about_games(const Presses *now)
{
    static int count_before;
    const int count = session_state() == SESSION_SEARCHES ? search_count() : 0;

    if (session_state() == SESSION_PLAYS) {
        shut_menu();
        return PAUSE_GAME_RUNS;
    }
    if (count_before == 0 && count > 0)         /* the first that is found is at hand */
        menu.game = 0;
    if (menu.game >= count)
        menu.game = GAMES_BACK;
    count_before = count;
    if (now->click) {
        int x, y, item;

        place_on_screen(now->click_x, now->click_y, &x, &y);
        item = games_at(x, y, menu.game);
        if (item != NOTHING)
            choose_on_games(item);
    } else if (now->escape || now->back || now->menu_by != NOTHING) {
        leave_games();
    } else if (now->direction != 0) {
        menu.game = games_beside(menu.game, now->direction);
    } else if (now->choose) {
        choose_on_games(menu.game);
    }
    return PAUSE_GAME_HELD;
}

/* ---- easy on the eyes ---- */

static void choose_on_comfort(int item, int by)
{
    menu.comfort = item;
    if (item == COMFORT_BACK)
        menu.on_comfort = false;
    else
        comfort_turn((Comfort)item, by);
}

static PauseSays go_about_comfort(const Presses *now)
{
    if (now->click) {
        int x, y, item;

        place_on_screen(now->click_x, now->click_y, &x, &y);
        item = comfort_at(x, y);
        if (item != NOTHING)
            choose_on_comfort(item, 1);
    } else if (now->escape || now->back || now->menu_by != NOTHING) {
        menu.on_comfort = false;
    } else if (now->direction == BUTTON_UP || now->direction == BUTTON_DOWN) {
        menu.comfort = comfort_beside(menu.comfort, now->direction == BUTTON_DOWN ? 1 : -1);
    } else if (now->direction != 0 && menu.comfort != COMFORT_BACK) {
        choose_on_comfort(menu.comfort, now->direction == BUTTON_RIGHT ? 1 : -1);
    } else if (now->choose) {
        choose_on_comfort(menu.comfort, 1);
    }
    return PAUSE_GAME_HELD;
}

/* ---- choosing ---- */

static void leave_controls(void)
{
    menu.on_controls = false;
    menu.chosen = ITEM_CONTROLS;
}

static PauseSays choose(int item)
{
    if (item != menu.asked_again)
        menu.asked_again = NOTHING;
    menu.chosen = item;
    switch (item) {
    case ITEM_RESUME:
        shut_menu();
        return PAUSE_GAME_RUNS;
    case ITEM_QUICK_SAVE:
        open_slots(true);
        break;
    case ITEM_QUICK_LOAD:
        open_slots(false);
        break;
    case ITEM_DEFAULTS:
        bindings_set_defaults(menu.player);
        settings_save();
        break;
    case ITEM_FULL_SCREEN:
        full_screen_set(!full_screen_on());
        break;
    case ITEM_FILTER:
        cathode_ray_set(!cathode_ray_on());
        break;
    case ITEM_HOST:
        if (session_state() == SESSION_HOSTS && !chosen_twice(item))
            break;                      /* all who have joined are put out */
        menu.asked_again = NOTHING;
        if (!session_host(session_state() != SESSION_HOSTS))
            show_card(CARD_NO_NETWORK);
        break;
    case ITEM_WATCH:
        shut_menu();
        touch_wish_for(WISH_LEAVE, PlayerHero(player_here()));
        return PAUSE_GAME_RUNS;
    case ITEM_LANGUAGE:
        language_want(language_next());
        settings_save();
        break;
    case ITEM_ADD_LANGUAGE:
        show_card(language_ask_later() ? CARD_ADD_LANGUAGE : CARD_NOT_ASKED);
        break;
    case ITEM_CONTROLS:
        menu.on_controls = true;
        menu.chosen = ITEM_BACK;
        break;
    case ITEM_COMFORT:
        menu.on_comfort = true;
        menu.comfort = 0;
        break;
    case ITEM_BACK:
        leave_controls();
        break;
    case ITEM_LEAVE: case ITEM_TITLE:
        if (!chosen_twice(item))
            break;
        shut_menu();
        return PAUSE_TO_TITLE;
    case ITEM_QUIT:
        if (chosen_twice(item))
            nshvc_quit();
        break;
    case ITEM_PLAYER_1: case ITEM_PLAYER_2: case ITEM_PLAYER_3:
        menu.player = item - ITEM_PLAYER_1;
        break;
    default:
        menu.awaiting = item;
        break;
    }
    return PAUSE_GAME_HELD;
}

/* The control that waits takes the first key, which is the first player's alone and none on a phone, or button of the player's own controller. */
static void await_binding(const nshvc_input *in, const Presses *now)
{
    enum { KEYS = 256, KEY_SHIFT = 0x10, LEFT_SHIFT = 0xA0, RIGHT_SHIFT = 0xA1 };
    u16 button = bound_button(menu.awaiting);
    u16 pressed = now->on_controller[menu.player] & (u16)~NSHVC_CTL_MENU;

    if (pressed != 0) {
        binding_take_on_controller(menu.player, button, pressed & (u16)-pressed);
        menu.awaiting = NOTHING;
    }
    for (int key = 1; key < KEYS && menu.player == 0 && !TOUCH_DEVICE && menu.awaiting != NOTHING; key++) {
        if (!key_pressed(in, key) || !binding_key_allowed(key))
            continue;
        binding_take_key(button, key == LEFT_SHIFT || key == RIGHT_SHIFT ? KEY_SHIFT : key);
        menu.awaiting = NOTHING;
    }
    if (menu.awaiting == NOTHING)
        settings_save();
}

static int item_clicked(const Presses *now)
{
    int x, y;

    place_on_screen(now->click_x, now->click_y, &x, &y);
    return item_at(x, y, items_there());
}

static PauseSays go_about(const nshvc_input *in, const Presses *now)
{
    bool leaves = now->escape || now->menu_by != NOTHING;

    if (menu.opening < PANEL_OPEN)
        menu.opening++;
    hold_sound_again();
    look_who_plays();
    if (menu.card != CARD_NONE)
        return go_about_card(now);
    if (menu.on_games)
        return go_about_games(now);
    if (menu.on_comfort)
        return go_about_comfort(now);
    if (menu.on_slots)
        return go_about_slots(now);
    if (now->click) {
        int item = item_clicked(now);

        if (menu.awaiting != NOTHING && (item == ITEM_DEFAULTS || item == ITEM_BACK))
            item = NOTHING;             /* the prompt stands there */
        menu.awaiting = NOTHING;
        return item == NOTHING ? PAUSE_GAME_HELD : choose(item);
    }
    if (menu.awaiting != NOTHING) {
        if (leaves)
            menu.awaiting = NOTHING;
        else
            await_binding(in, now);
        return PAUSE_GAME_HELD;
    }
    if ((leaves || now->back) && menu.on_controls) {
        leave_controls();
        return PAUSE_GAME_HELD;
    }
    if (leaves || now->back) {
        shut_menu();
        return PAUSE_GAME_RUNS;
    }
    if (now->direction != 0) {
        menu.chosen = item_beside(menu.chosen, now->direction, items_there(), menu.player);
        menu.asked_again = NOTHING;
    }
    return now->choose ? choose(menu.chosen) : PAUSE_GAME_HELD;
}

/* The menu button is Start for one who can join, and where a name is entered: the game's own text there says to press Start. */
static bool is_start(int player, bool on_map)
{
    return (on_map && player_may_join(player)) || (g.text_mode == TEXT_IN_MENU && g.menu_screen == MENU_SCREEN_NAME_ENTRY);
}

PauseSays pause_update(const nshvc_input *in, bool on_title, bool on_map)
{
    Presses now = read_presses(in);

    full_screen_update();
    notice_update();
    if (session_holds_game())
        pause_open_games();             /* the host has left his game, for a while at least */
    if (menu.open)
        return go_about(in, &now);
    if (at_once != DOES_NOTHING)
        return go_on_at_once(on_title);
    if (begins_at_once(on_title))
        return PAUSE_GAME_HELD;
    if (now.escape || (in->returned && !on_title)) {
        open_menu(0, on_title);
    } else if (now.menu_by != NOTHING) {
        if (is_start(now.menu_by, on_map))
            controls_start_while_held(now.menu_by);
        else
            open_menu(now.menu_by, on_title);
    }
    return menu.open ? PAUSE_GAME_HELD : PAUSE_GAME_RUNS;
}

bool pause_is_open(void) { return menu.open; }

/* ---- the picture ---- */

/* What the players are to do for the control that waits. */
static void say_prompt(char lines[PROMPT_LINES][sizeof ((PanelLook *)0)->prompt[0]])
{
    enum { SIZE = sizeof lines[0] };
    const char *name = control_name(menu.awaiting);
    bool by_controller = controls_controller(menu.player) >= 0;
    char menu_button[24];

    if (menu.player > 0 && !by_controller)
        snprintf(lines[0], SIZE, SAYS("CONNECT PLAYER %d'S CONTROLLER.", "プレイヤー%dのコントローラーがない",
                                      "Branchez la manette du joueur %d.", "Schließe den Controller von Spieler %d an."), menu.player + 1);
    else if (menu.player > 0 || TOUCH_DEVICE)
        snprintf(lines[0], SIZE, SAYS("PRESS A BUTTON FOR “%s”.", "「%s」のボタンを押す",
                                      "Appuyez sur un bouton pour “%s”.", "Drücke einen Knopf für “%s”."), name);
    else if (by_controller)
        snprintf(lines[0], SIZE, SAYS("PRESS A KEY OR BUTTON FOR “%s”.", "「%s」のキーかボタンを押す",
                                      "Une touche ou un bouton pour “%s” ?", "Drücke Taste oder Knopf für “%s”."), name);
    else
        snprintf(lines[0], SIZE, SAYS("PRESS A KEY FOR “%s”.", "「%s」のキーを押す",
                                      "Appuyez sur une touche pour “%s”.", "Drücke eine Taste für “%s”."), name);
    if (by_controller) {
        on_controller_name(menu.player, NSHVC_CTL_MENU, menu_button, sizeof menu_button);
        if (!TOUCH_DEVICE)
            snprintf(lines[1], SIZE, SAYS("PRESS ESCAPE OR %s TO CANCEL.", "ESCAPEか%sで戻る",
                                          "ESCAPE ou %s pour annuler.", "Abbrechen mit ESCAPE oder %s."), menu_button);
        else
            snprintf(lines[1], SIZE, SAYS("PRESS %s TO CANCEL.", "%sで戻る", "%s pour annuler.", "Abbrechen mit %s."), menu_button);
    } else {
        snprintf(lines[1], SIZE, SAYS("PRESS ESCAPE TO CANCEL.", "ESCAPEで戻る", "ESCAPE pour annuler.", "Abbrechen mit ESCAPE."));
    }
}

/* All that the picture depends on. */
typedef struct MenuLook {
    PanelLook panel;
    Card card;
    CardAnswer answer;
    SavedGame game;                             /* what the card shows, */
    bool game_there;                            /* if there is one */
    bool on_games;
    GamesLook games;
    bool on_comfort;
    ComfortLook comfort;
    bool on_slots;
    SlotsLook slots;
} MenuLook;

static void look_at_panel(PanelLook *look)
{
    look->items_there = items_there();
    look->player = menu.player;
    look->chosen = menu.chosen;
    look->awaiting = menu.awaiting;
    look->asked_again = menu.asked_again;
    look->full_screen = full_screen_on();
    look->cathode_ray = cathode_ray_on();
    look->hosting = session_state() == SESSION_HOSTS;
    look->guests = session_guests() > 0;
    look->language = language;
    look->opening = menu.opening;
    for (int item = 0; item < BUTTONS; item++) {
        if (menu.player == 0 && controls_last_by_keyboard() && !TOUCH_DEVICE)
            binding_name_key(bound_button(item), look->bound_to[item], sizeof look->bound_to[item]);
        else
            binding_name_on_controller(menu.player, bound_button(item), look->bound_to[item], sizeof look->bound_to[item]);
    }
    if (menu.awaiting != NOTHING)
        say_prompt(look->prompt);
}

static void look_now(MenuLook *look)
{
    memset(look, 0, sizeof *look);              /* all of it, as it is compared byte for byte */
    look_at_panel(&look->panel);
    look->card = menu.card;
    look->answer = menu.answer;
    look->on_games = menu.on_games;
    if (menu.on_games)
        games_look(&look->games, menu.game);
    look->on_comfort = menu.on_comfort;
    if (menu.on_comfort)
        comfort_look(&look->comfort, menu.comfort);
    look->on_slots = menu.on_slots;
    if (menu.on_slots)
        slots_look(&look->slots, menu.saves, menu.slot);
    look->game_there = menu.on_slots && menu.slot != SLOTS_BACK && quick_save_kind(menu.slot) != SLOT_EMPTY;
    if (look->game_there)
        memcpy(&look->game, quick_save_shown(menu.slot), sizeof look->game);
}

static void draw_look(Canvas *c, const MenuLook *look)
{
    if (look->card != CARD_NONE)
        card_draw(c, look->card, look->answer, look->game_there ? &look->game : NULL);
    else if (look->on_games)
        games_draw(c, &look->games);
    else if (look->on_comfort)
        comfort_draw(c, &look->comfort);
    else if (look->on_slots)
        slots_draw(c, &look->slots);
    else
        panel_draw(c, &look->panel);
}

void pause_draw(void)
{
    static Canvas canvas;
    static Sheet sheet;
    static MenuLook drawn;
    MenuLook look;

    notice_draw(menu.open);
    if (!menu.open) {
        sheet_lift(OVERLAY_MENU);
        return;
    }
    look_now(&look);
    if (!sheet_fits(&sheet) || memcmp(&look, &drawn, sizeof look) != 0 || look.panel.opening == 0) {
        draw_look(&canvas, &look);              /* the first one always: the windows can have another style now */
        sheet_take(&sheet, &canvas);
        drawn = look;
    }
    sheet_lay(&sheet, OVERLAY_MENU);
}
