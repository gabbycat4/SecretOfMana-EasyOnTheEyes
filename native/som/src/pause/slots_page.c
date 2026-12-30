/* slots_page.c: the lists of the save states (slots_page.h). */
#include "pause/slots_page.h"

#include <stdio.h>
#include <string.h>

#include "data/data.h"
#include "pause/letters.h"
#include "system/language.h"

enum { LINE = 16, ROW = 12, LEFT = 8, WIDE = SCREEN_ACROSS - 2 * LEFT, HIGH = 208, ASIDE = 8 };
static const Area page = { LEFT, (SCREEN_DOWN - HIGH) / 2, WIDE, HIGH };

static bool is_there(int item, bool saves) { return item != SLOT_UNDO || !saves; }

/* The rows close up where one is not there; Back stands a little apart. */
static Area box_of(int item, bool saves)
{
    enum { APART = 4 };
    const int row = item - (saves && item > SLOT_UNDO), top = page.y + WINDOW_CELL + PAGE_HEAD;

    return (Area){ page.x + WINDOW_CELL, top + row * ROW + (item == SLOTS_BACK ? APART : 0), page.w - 2 * WINDOW_CELL, ROW };
}

void slots_look(SlotsLook *look, bool saves, int chosen)
{
    look->saves = saves;
    look->chosen = chosen;
    for (int slot = 0; slot < SLOTS; slot++) {
        const SavedGame *shown = quick_save_shown(slot);
        int leader = 0;

        look->slots[slot].kind = (u8)quick_save_kind(slot);
        if (quick_save_kind(slot) == SLOT_EMPTY)
            continue;
        while (leader < HEROES - 1 && !shown->members[leader].in_party)
            leader++;
        look->slots[slot].level = (u8)(shown->members[leader].level + 1);
        look->slots[slot].place = shown->place;
        if (!quick_save_date(slot, look->slots[slot].date))
            snprintf(look->slots[slot].date, SAVE_DATE, "%s", SAYS("NO DATE", "ひづけなし", "Sans date", "Ohne Datum"));
    }
}

static void draw_slot(Canvas *c, const SlotsLook *look, int slot)
{
    enum { DATE_AT = 36, LEVEL_AT = 104, PLACE_AT = 132, PLACES = 64, NAME_MOST = 24 };
    static const Ink inks[] = { [SLOT_EMPTY] = INK_DIM, [SLOT_EXACT] = INK_GREEN, [SLOT_PLACE] = INK_YELLOW, [SLOT_LOST] = INK_DIM };
    const Area box = box_of(slot, look->saves);
    const int x = box.x + ASIDE, y = box.y + (ROW - LINE) / 2, right = box.x + box.w;
    const Ink ink = inks[look->slots[slot].kind];
    char text[NAME_MOST * 3 + 1];

    snprintf(text, sizeof text, "%d", slot);
    canvas_text(c, slot == SLOT_QUICK ? "F5" : slot == SLOT_UNDO ? SAYS("UNDO", "もどす", "Annuler", "Zurück") : text, x, y, right, INK_WHITE);
    if (look->slots[slot].kind == SLOT_EMPTY) {
        canvas_text(c, SAYS("EMPTY", "なし", "Vide", "Leer"), x + DATE_AT, y, right, ink);
        return;
    }
    canvas_text(c, look->slots[slot].date, x + DATE_AT, y, x + LEVEL_AT, ink);
    snprintf(text, sizeof text, "%s%d", SAYS("L", "L", "N", "L"), look->slots[slot].level);
    canvas_text(c, text, x + LEVEL_AT, y, x + PLACE_AT, ink);
    letters_of_game(data_at(SET_PLACE_NAMES, data.place_name_pointers[look->slots[slot].place % PLACES]), NAME_MOST, text, sizeof text);
    canvas_text(c, text, x + PLACE_AT, y, right, ink);
}

static const char *hint_of(const SlotsLook *look)
{
    if (look->chosen == SLOTS_BACK)
        return "";
    if (look->saves)
        return look->slots[look->chosen].kind == SLOT_EMPTY ? SAYS("SAVE HERE.", "ここにセーブします", "Sauvegarder ici.", "Hier speichern.")
                                                            : SAYS("SAVE OVER THIS ONE.", "うわがきします", "Remplacer celle-ci.", "Diesen überschreiben.");
    switch (look->slots[look->chosen].kind) {
    case SLOT_EMPTY:
        return SAYS("NOTHING IS SAVED HERE.", "なにもありません", "Rien n'est sauvé ici.", "Hier ist nichts gespeichert.");
    case SLOT_EXACT:
        return SAYS("GOES ON FROM THIS VERY MOMENT.", "このしゅんかんからつづきます", "Reprend à cet instant précis.", "Geht genau hier weiter.");
    case SLOT_PLACE:
        return SAYS("OLDER VERSION: GOES ON FROM THE WAY IN.", "ふるいバージョン: いりぐちからつづきます",
                    "Autre version : reprend à l'entrée.", "Andere Version: geht am Eingang weiter.");
    default:
        return SAYS("OLDER VERSION: IT CANNOT BE LOADED.", "ふるいバージョン: ロードできません",
                    "Autre version : impossible à charger.", "Andere Version: nicht ladbar.");
    }
}

void slots_draw(Canvas *c, const SlotsLook *look)
{
    const Area back = box_of(SLOTS_BACK, look->saves), chosen = box_of(look->chosen, look->saves);

    canvas_clear(c);
    canvas_page(c, page, look->saves ? SAYS("SAVE STATE", "ステートセーブ", "Sauver l'instant", "Stand speichern")
                                     : SAYS("LOAD STATE", "ステートロード", "Charger l'instant", "Stand laden"));
    for (int slot = 0; slot < SLOTS; slot++)
        if (is_there(slot, look->saves))
            draw_slot(c, look, slot);
    canvas_text(c, SAYS("BACK", "戻る", "Retour", "Zurück"), back.x + ASIDE, back.y + (ROW - LINE) / 2, back.x + back.w, INK_WHITE);
    canvas_text_centred(c, hint_of(look), (Area){ page.x, page.y + page.h - WINDOW_CELL - LINE, page.w, LINE }, INK_WHITE);
    canvas_corners(c, chosen);
}

int slots_begin(bool saves)
{
    const int newest = quick_save_newest();

    for (int slot = SLOT_FIRST; saves && slot <= SLOT_LAST; slot++)
        if (quick_save_kind(slot) == SLOT_EMPTY)
            return slot;
    if (newest != SLOTS)
        return newest;
    return saves ? SLOT_FIRST : quick_save_can_load(SLOT_UNDO) ? SLOT_UNDO : SLOT_QUICK;
}

int slots_at(int x, int y, bool saves)
{
    for (int item = 0; item <= SLOTS_BACK; item++) {
        const Area box = box_of(item, saves);

        if (is_there(item, saves) && x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h)
            return item;
    }
    return -1;
}

int slots_beside(int item, int step, bool saves)
{
    do
        item = (item + step + SLOTS_BACK + 1) % (SLOTS_BACK + 1);
    while (!is_there(item, saves));
    return item;
}
