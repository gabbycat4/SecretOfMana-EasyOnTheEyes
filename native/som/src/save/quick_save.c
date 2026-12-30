/*
 * quick_save.c: the files of the save states.
 *
 * A head, whose form is the same in every build, then the game's state as kept_save(, link_pack) gives it and the sound's.
 */
#include "save/quick_save.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "net/session.h"
#include "nshvc/nshvc.h"

#include "audio/sound.h"
#include "data/data.h"
#include "menu/hero_names.h"
#include "save/save_slot.h"
#include "system/flow.h"
#include "system/language.h"
#include "system/print.h"
#include "system/state.h"
#include "system/step.h"
#include "video/video.h"

static const char *const files[SLOTS] = {
    "quick.sav", "state1.sav", "state2.sav", "state3.sav", "state4.sav", "state5.sav", "state6.sav", "state7.sav", "state8.sav", "state9.sav",
    "undo.sav"
};
static const char MARK[] = "SOMQUICK";

enum { OLD_FORM = 1, FORM = 2, COPY_ROOM = 772 };       /* another form whenever the head changes; the old one ended with the print */
typedef struct Head {
    char mark[8];
    u32 form, version;                  /* the version: the Language its texts are in */
    SavedGame shown;
    u32 program, data;                  /* their prints */
    u32 state_bytes, sound_bytes;       /* no bytes of sound: there was no state of it */
    u32 print;                          /* of all that follows the head */
    s64 made;                           /* seconds since 1970 */
    u32 place_print;                    /* of what is below */
    WayIn way;                          /* where another build begins it, if way.there */
    u8 copy[COPY_ROOM];                 /* the game as a saved game keeps it (save_slot.h) */
} Head;
enum { OLD_HEAD = offsetof(Head, made), PLACE_BYTES = sizeof(Head) - offsetof(Head, way) };
_Static_assert(sizeof(SavedGame) == 68 && OLD_HEAD == 104 && sizeof(WayIn) == 8 && sizeof(Head) == 896 && (int)SLOT_USED <= (int)COPY_ROOM,
               "the head has the same form in every build");

static struct { Head head; SlotKind kind; } slots[SLOTS];       /* of the files that are there */
static u32 program, game_data;          /* the prints of this run */

static u32 place_print(const Head *h) { return print_of(&h->way, PLACE_BYTES); }

static SlotKind judge(const Head *h, int bytes)
{
    if (bytes < (int)OLD_HEAD || memcmp(h->mark, MARK, sizeof h->mark) != 0 || h->version >= LANGUAGES)
        return SLOT_EMPTY;
    if (h->form == OLD_FORM)
        return SLOT_LOST;
    if (h->form != FORM || bytes < (int)sizeof *h)
        return SLOT_EMPTY;
    if (h->program == program && h->data == game_data && h->state_bytes == kept_size())
        return SLOT_EXACT;
    return h->way.there && h->place_print == place_print(h) ? SLOT_PLACE : SLOT_LOST;
}

static void look(int slot)
{
    Head *h = &slots[slot].head;

    memset(h, 0, sizeof *h);
    slots[slot].kind = judge(h, nshvc_save_read(files[slot], h, sizeof *h));
    if (h->form == OLD_FORM)
        memset((u8 *)h + OLD_HEAD, 0, sizeof *h - OLD_HEAD);    /* there stood the state */
}

void quick_save_open(void)
{
    program = program_print();
    game_data = data_print();
    for (int slot = 0; slot < SLOTS; slot++)
        look(slot);
}

SlotKind quick_save_kind(int slot) { return slots[slot].kind; }
bool quick_save_can_load(int slot) { return slots[slot].kind == SLOT_EXACT || slots[slot].kind == SLOT_PLACE; }

bool quick_save_any(void)
{
    for (int slot = 0; slot < SLOTS; slot++)
        if (slots[slot].kind != SLOT_EMPTY)
            return true;
    return false;
}

int quick_save_newest(void)
{
    int newest = SLOTS;

    for (int slot = 0; slot < SLOT_UNDO; slot++)
        if (quick_save_can_load(slot) && (newest == SLOTS || slots[slot].head.made > slots[newest].head.made))
            newest = slot;
    return newest;
}

const SavedGame *quick_save_shown(int slot)
{
    static SavedGame shown;
    const Head *h = &slots[slot].head;

    shown = h->shown;
    if (h->version != language)
        for (int hero = 0; hero < HEROES; hero++)
            HeroNameTurn(h->shown.members[hero].name, shown.members[hero].name, h->version, language);
    return &shown;
}

bool quick_save_date(int slot, char text[SAVE_DATE])
{
    static const char months[12][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    const time_t made = (time_t)slots[slot].head.made;
    const struct tm *when = slots[slot].kind != SLOT_EMPTY && made != 0 ? localtime(&made) : NULL;
    unsigned month, day, hour, minute;

    if (when == NULL)
        return false;
    month = (unsigned)when->tm_mon % 12;
    day = (unsigned)when->tm_mday % 100;
    hour = (unsigned)when->tm_hour % 100;
    minute = (unsigned)when->tm_min % 100;
    if (language == ENGLISH)
        snprintf(text, SAVE_DATE, "%s %u %02u:%02u", months[month], day, hour, minute);
    else if (japanese)
        snprintf(text, SAVE_DATE, "%u/%u %02u:%02u", month + 1, day, hour, minute);
    else
        snprintf(text, SAVE_DATE, "%02u.%02u. %02u:%02u", day, month + 1, hour, minute);
    return true;
}

/* ---- making one ---- */

static SavedGame game_now(int slot)
{
    enum { NUMBER_MOST = 99 };
    SavedGame now = save_shown_now();
    const int before = slots[slot].kind != SLOT_EMPTY ? slots[slot].head.shown.number : 0;

    now.number = before < NUMBER_MOST ? before + 1 : NUMBER_MOST;
    return now;
}

bool quick_save_make(int slot)
{
    size_t state = kept_size(), sound = sound_state_size();
    u8 *file = calloc(1, sizeof(Head) + state + sound);
    bool written = false;

    if (file == NULL)
        return false;
    if (kept_save(file + sizeof(Head), link_pack)) {
        Head new;

        memset(&new, 0, sizeof new);
        memcpy(new.mark, MARK, sizeof new.mark);
        new.form = FORM;
        new.version = (u32)language_of_game();
        new.shown = game_now(slot);
        new.program = program;
        new.data = game_data;
        new.state_bytes = (u32)state;
        if (sound_state_save(file + sizeof(Head) + state))
            new.sound_bytes = (u32)sound;
        new.print = print_of(file + sizeof(Head), state + new.sound_bytes);
        new.made = (s64)time(NULL);
        new.way = game_way_in();
        if (new.way.there)
            save_slot_write_anywhere(new.copy);
        new.place_print = place_print(&new);
        memcpy(file, &new, sizeof new);
        nshvc_save_write(files[slot], file, (u32)(sizeof new + state + new.sound_bytes));
        look(slot);                     /* waits for the file: only what stands in it is saved */
        written = slots[slot].kind == SLOT_EXACT && memcmp(&slots[slot].head, &new, sizeof new) == 0;
    }
    free(file);
    return written;
}

/* ---- loading one ---- */

/* Puts the state in place of the one that runs, if all of it is good. */
static bool take(const Head *h, u8 *file, size_t bytes, bool keeps)
{
    u8 *state = file + sizeof *h;
    void *sound = h->sound_bytes != 0 ? state + h->state_bytes : NULL;

    if (h->sound_bytes != 0 && h->sound_bytes != sound_state_size())
        return false;
    if (bytes != sizeof *h + h->state_bytes + h->sound_bytes || memcmp(file, h, sizeof *h) != 0
        || print_of(state, h->state_bytes + h->sound_bytes) != h->print)
        return false;
    if (sound != NULL && !sound_state_good(sound))
        return false;
    if (keeps)
        (void)quick_save_make(SLOT_UNDO);       /* it may be the one that is loaded: its file has been read */
    if (!kept_load(state, link_unpack))
        return false;
    flow_loaded();
    language_loaded(h->version);
    SaveCheckSlots();                   /* the four slots are those of now */
    video_show_all();
    sound_go_on_from(sound);
    session_game_is_other();
    return true;
}

static bool load_state(int slot, bool keeps)
{
    const Head h = slots[slot].head;    /* that of the undo is another one before long */
    size_t most = sizeof h + kept_size() + sound_state_size() + 1;
    u8 *file = malloc(most);
    int bytes = file != NULL ? nshvc_save_read(files[slot], file, (u32)most) : -1;
    bool taken = bytes >= (int)sizeof h && take(&h, file, (size_t)bytes, keeps);

    free(file);
    return taken;
}

static bool load_place(int slot, bool keeps)
{
    const Head h = slots[slot].head;

    if (!h.way.there || h.place_print != place_print(&h))
        return false;
    if (keeps)
        (void)quick_save_make(SLOT_UNDO);
    game_begin_at(h.copy, h.way);
    video_show_all();
    sound_begin_anew();
    session_game_is_other();
    return true;
}

/* When the state is not good after all, the place still is. */
bool quick_save_load(int slot, bool keeps)
{
    if (slots[slot].kind == SLOT_EXACT && load_state(slot, keeps))
        return true;
    return quick_save_can_load(slot) && load_place(slot, keeps);
}
