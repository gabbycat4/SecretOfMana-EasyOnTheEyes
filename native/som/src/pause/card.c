/* card.c: the layout is that of the game's screen before saving, MENU_SCREEN_SAVE_CONFIRM, dot for dot; the question is ours. */
#include "pause/card.h"

#include <stdio.h>

#include "data/data.h"
#include "pause/letters.h"
#include "system/language.h"

enum { LINE = 16 };

static const Area party_window = { 0, 8, 168, 160 };
static const Area question_window = { 0, 168, SCREEN_ACROSS, 48 };

/* ---- the party ---- */

/* `have` of `most`, as HP and MP are shown. */
static void put_points(Canvas *c, const char *name, int have, int most, int y)
{
    const int NAME = japanese ? 56 : 64, RIGHT = japanese ? 134 : 132;
    char points[16];

    snprintf(points, sizeof points, "%3d/%3d", have, most);
    canvas_text(c, name, NAME, y, RIGHT, INK_WHITE);
    canvas_text(c, points, RIGHT - text_width(points), y, RIGHT, INK_WHITE);
}

static void put_member(Canvas *c, int hero, const SavedMember *m)
{
    enum { FIRST_FIGURE = 4, FIGURE_CELL = 8 };                 /* the save screen's places in data.menu_figure_place */
    const int TOP = 16, LINES = 3, NAME = japanese ? 40 : 56, LEVEL = japanese ? 96 : 112, RIGHT = japanese ? 134 : 132;
    const u8 *figure = &data.menu_figure_place[(FIRST_FIGURE + hero) * 2];
    int y = TOP + hero * LINES * LINE;
    char name[64], level[8];

    if (!m->in_party)
        return;
    canvas_hero(c, hero, figure[1] * FIGURE_CELL, figure[0] * FIGURE_CELL);
    letters_of_game(m->name, sizeof m->name, name, sizeof name);
    snprintf(level, sizeof level, "%d", m->level + 1);
    canvas_text(c, name, NAME, y, LEVEL, INK_WHITE);
    canvas_text(c, SAYS("L", "L", "N", "L"), LEVEL, y, RIGHT, INK_WHITE);
    canvas_text(c, level, RIGHT - text_width(level), y, RIGHT, INK_WHITE);
    put_points(c, SAYS("HP", "HP", "PV", "KP"), m->hp, m->hp_most, y + LINE);
    if (hero != 0)                              /* the first one has no magic */
        put_points(c, SAYS("MP", "MP", "PM", "MP"), m->mp, m->mp_most, y + 2 * LINE);
}

/* ---- the windows at the right ---- */

/* What a window says: its label, and in the same line or the next one the value, from the left or to the right. */
static void put_value(Canvas *c, int top, int lines, const char *label, const char *value, bool to_the_right)
{
    const int LEFT = 168, WIDE = 88, LABEL = LEFT + (japanese ? 8 : 12), RIGHT = LEFT + WIDE - (japanese ? 9 : 12), IN = japanese ? 8 : 0;
    int y = top + WINDOW_CELL, below = y + (lines - 1) * LINE;

    canvas_window(c, (Area){ LEFT, top, WIDE, lines * LINE + 2 * WINDOW_CELL }, false, false);
    canvas_text(c, label, LABEL, y, LEFT + WIDE, INK_WHITE);
    canvas_text(c, value, to_the_right ? RIGHT - text_width(value) : LABEL + IN, below, LEFT + WIDE, INK_WHITE);
}

static void put_values(Canvas *c, const SavedGame *game)
{
    enum { PLACES = 64, NAME_MOST = 24 };
    char place[NAME_MOST * 3 + 1], money[16], number[8], mana[8];

    letters_of_game(data_at(SET_PLACE_NAMES, data.place_name_pointers[game->place % PLACES]), NAME_MOST, place, sizeof place);
    snprintf(money, sizeof money, SAYS("%uGP", "%uルク", "%uPO", "%uGM"), (unsigned)game->money);
    snprintf(number, sizeof number, "%d", game->number);
    snprintf(mana, sizeof mana, "%d", game->mana);
    put_value(c, 8, 2, SAYS("SAVE  POINT", "セーブポイント", "PT. SAUV.", "Speicherpunkt"), place, false);
    put_value(c, 56, 2, SAYS("MONEY", "おかね", "ARGENT", "Kontostand"), money, true);
    put_value(c, 104, 1, SAYS("COUNTER", "セーブ回", "COMPTOIR", "Nummer"), number, true);
    put_value(c, 136, 1, SAYS("MANA POWER", "マナエネルギー", "FORCE MANA", "Mana Kraft"), mana, true);
}

/* ---- the question ---- */

static const char *const words[][2][LANGUAGES] = {                 /* lines */
    [CARD_SAVE_OVER] = { { "SAVE OVER THIS ONE?", "うわがきしますか?", "Remplacer cette sauvegarde ?", "Diesen Stand überschreiben?" },
                         { "IT WILL BE ERASED.", "このふるいデータはきえます", "Elle sera effacée.", "Er wird dabei gelöscht." } },
    [CARD_LOAD] = { { "LOAD THIS SAVE STATE?", "このデータをロードしますか?", "Charger cette sauvegarde ?", "Diesen Stand laden?" },
                    { "“UNDO” BRINGS YOU BACK TO NOW.", "「もどす」でいまにもどれます", "“Annuler” ramène à maintenant.", "“Zurück” führt hierher zurück." } },
    [CARD_LOAD_AT_TITLE] = { { "LOAD THIS SAVE STATE?", "このデータをロードしますか?", "Charger cette sauvegarde ?", "Diesen Stand laden?" } },
    [CARD_SAVED] = { { "SAVED.", "セーブしました", "Sauvegarde effectuée.", "Gespeichert." } },
    [CARD_NOT_SAVED] = { { "IT COULD NOT BE SAVED.", "セーブできませんでした", "La sauvegarde a échoué.", "Das Speichern ist fehlgeschlagen." } },
    [CARD_NOT_LOADED] = { { "IT COULD NOT BE READ.", "ロードできませんでした", "Sauvegarde illisible.", "Der Spielstand ist nicht lesbar." } },
    [CARD_NO_NETWORK] = { { "THERE IS NO NETWORK HERE NOW.", "ネットワークがありません",
                            "Il n'y a pas de réseau ici.", "Hier gibt es gerade kein Netzwerk." } },
    [CARD_ADD_LANGUAGE] = { { "THE NEXT START WILL ASK FOR THE ROM.", "つぎのきどうでROMをえらべます",
                              "La ROM sera demandée au redémarrage.", "Der nächste Start fragt nach dem ROM." },
                            { "CLOSE THE GAME AND OPEN IT AGAIN.", "ゲームをとじて ひらいてください",
                              "Fermez le jeu, puis rouvrez-le.", "Schließe das Spiel und öffne es neu." } },
    [CARD_NOT_ASKED] = { { "THE GAME'S FOLDER CANNOT BE WRITTEN.", "ゲームのフォルダにかけません",
                           "Le dossier du jeu est protégé.", "Der Spielordner ist schreibgeschützt." } }
};

enum { ANSWER_WIDE = 40, ANSWERS_RIGHT = SCREEN_ACROSS - WINDOW_CELL };

/* Its corners in the picture; a click counts in all the height of the window. */
static Area answer_box(CardAnswer answer, bool alone)
{
    int from_right = alone ? 1 : 2 - (int)answer;

    return (Area){ ANSWERS_RIGHT - from_right * ANSWER_WIDE, question_window.y + (question_window.h - LINE) / 2, ANSWER_WIDE, LINE };
}

CardAnswer card_answer_at(int x, int y)
{
    if (y < question_window.y || y >= question_window.y + question_window.h)
        return ANSWER_NONE;
    for (CardAnswer answer = ANSWER_YES; answer <= ANSWER_NO; answer++) {
        Area box = answer_box(answer, false);

        if (x >= box.x && x < box.x + box.w)
            return answer;
    }
    return ANSWER_NONE;
}

static void put_answer(Canvas *c, const char *text, Area box, bool chosen)
{
    canvas_text_centred(c, text, box, INK_WHITE);
    if (chosen)
        canvas_corners(c, box);
}

static void put_question(Canvas *c, Card card, CardAnswer chosen)
{
    enum { ASIDE = 12 };
    int lines = words[card][1][0] != NULL ? 2 : 1;
    int y = question_window.y + (question_window.h - lines * LINE) / 2;

    canvas_window(c, question_window, false, true);         /* no gaps: the game may show its gauges behind it */
    for (int i = 0; i < lines; i++)
        canvas_text(c, words[card][i][language], ASIDE, y + i * LINE, SCREEN_ACROSS, INK_WHITE);
    if (card_asks(card)) {
        put_answer(c, SAYS("YES", "はい", "Oui", "Ja"), answer_box(ANSWER_YES, false), chosen == ANSWER_YES);
        put_answer(c, SAYS("NO", "いいえ", "Non", "Nein"), answer_box(ANSWER_NO, false), chosen == ANSWER_NO);
    } else {
        put_answer(c, "OK", answer_box(ANSWER_YES, true), true);
    }
}

void card_draw(Canvas *c, Card card, CardAnswer chosen, const SavedGame *game)
{
    canvas_clear(c);
    if (game != NULL) {
        canvas_window(c, party_window, false, false);
        for (int hero = 0; hero < HEROES; hero++)
            put_member(c, hero, &game->members[hero]);
        put_values(c, game);
    }
    put_question(c, card, chosen);
}
