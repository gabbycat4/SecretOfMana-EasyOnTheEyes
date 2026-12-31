/* comfort_page.c: the page "Easy on the Eyes" of the pause menu (comfort_page.h). */
#include "pause/comfort_page.h"

#include <stdio.h>

#include "eyes/rate.h"
#include "system/language.h"

enum { LINE = 16, ROW = 14, HINT_LINES = 2, LEFT = 24, BACK_WIDE = 72 };
enum { WIDE = SCREEN_ACROSS - 2 * LEFT, INSIDE = PAGE_HEAD + COMFORTS * ROW + HINT_LINES * LINE };
enum { HIGH = (2 * WINDOW_CELL + INSIDE + 2 * WINDOW_CELL - 1) / (2 * WINDOW_CELL) * (2 * WINDOW_CELL), BACK_HIGH = LINE + 2 * WINDOW_CELL };

static const Area page = { LEFT, (SCREEN_DOWN - HIGH - BACK_HIGH) / 2, WIDE, HIGH };

static Area box_of(int item)
{
    if (item == COMFORT_BACK)
        return (Area){ (SCREEN_ACROSS - BACK_WIDE) / 2, page.y + page.h, BACK_WIDE, BACK_HIGH };
    return (Area){ page.x + WINDOW_CELL, page.y + WINDOW_CELL + PAGE_HEAD + item * ROW, page.w - 2 * WINDOW_CELL, ROW };
}

static const char *name_of(int row)
{
    switch (row) {
    case COMFORT_CAMERA:
        return SAYS("CAMERA", "カメラ", "Caméra", "Kamera");
    case COMFORT_SLANTS:
        return SAYS("DIAGONALS", "ななめ", "Diagonales", "Diagonalen");
    case COMFORT_FLASHES:
        return SAYS("FLASHES", "フラッシュ", "Éclairs", "Blitze");
    case COMFORT_SHAKING:
        return SAYS("SHAKING", "ゆれ", "Secousses", "Beben");
    case COMFORT_STEPS:
        return SAYS("STEPS", "あるきかた", "Pas", "Schritte");
    case COMFORT_SOFTENING:
        return SAYS("STILL SOFTENING", "せいしのやわらかさ", "Douceur à l'arrêt", "Weich im Stand");
    case COMFORT_PICTURES:
        return SAYS("FRAME RATE", "フレームレート", "Images par seconde", "Bilder pro Sekunde");
    default:
        return "";
    }
}

static const char *choice_of(int row, int now)
{
    switch (row) {
    case COMFORT_CAMERA:
        return now == CAMERA_GENTLE ? SAYS("GENTLE", "やさしい", "Douce", "Sanft")
             : now == CAMERA_SOFT ? SAYS("SOFT", "とてもやさしい", "Très douce", "Sehr sanft") : SAYS("INSTANT", "すぐ", "Directe", "Sofort");
    case COMFORT_SLANTS:
        return now == SLANTS_EVEN ? SAYS("EVEN", "おなじはやさ", "Égales", "Gleichmäßig") : SAYS("ORIGINAL", "オリジナル", "Original", "Original");
    case COMFORT_FLASHES:
        return now == FLASHES_CALM ? SAYS("CALM", "おだやか", "Calmes", "Ruhig") : SAYS("ORIGINAL", "オリジナル", "Original", "Original");
    case COMFORT_SHAKING:
        return now == SHAKING_GENTLE ? SAYS("GENTLE", "やさしい", "Douces", "Sanft")
             : now == SHAKING_OFF ? SAYS("OFF", "なし", "Non", "Aus") : SAYS("ORIGINAL", "オリジナル", "Original", "Original");
    case COMFORT_STEPS:
        return now == STEPS_SOFT ? SAYS("SOFT", "ソフト", "Doux", "Weich") : SAYS("ORIGINAL", "オリジナル", "Original", "Original");
    case COMFORT_SOFTENING:
        return now == SOFTENING_MEDIUM ? SAYS("MEDIUM", "ふつう", "Moyenne", "Mittel") : now == SOFTENING_STRONG ? SAYS("STRONG", "つよい", "Forte", "Stark")
             : now == SOFTENING_OFF ? SAYS("OFF", "なし", "Non", "Aus") : SAYS("LIGHT", "よわい", "Légère", "Leicht");
    case COMFORT_PICTURES:
        return now == PICTURES_60 ? "60" : SAYS("SMOOTH", "なめらか", "Fluide", "Flüssig");
    default:
        return "";
    }
}

static const char *hint_of(int row, int line)
{
    switch (row) {
    case COMFORT_CAMERA:
        return line == 0 ? SAYS("HOW THE PICTURE SETS OUT AND STOPS.", "がめんのうごきだしととまりかた", "Départ et arrêt de l'image.", "Wie das Bild anfährt und anhält.")
                         : SAYS("INSTANT IS THE ORIGINAL'S WAY.", "「すぐ」はオリジナル", "Directe : comme l'original.", "Sofort ist wie im Original.");
    case COMFORT_SLANTS:
        return line == 0 ? SAYS("EVEN: AS FAST AS STRAIGHT ON.", "まっすぐとおなじはやさ", "Égales : comme tout droit.", "So schnell wie geradeaus.")
                         : SAYS("ORIGINAL: NEARLY HALF AS FAST AGAIN.", "オリジナルはもっとはやい", "Original : presque moitié plus vite.", "Original: fast um die Hälfte schneller.");
    case COMFORT_FLASHES:
        return line == 0 ? SAYS("OF STORY SCENES AND OF BEATEN BOSSES.", "イベントとたおしたボス", "Des scènes et des boss vaincus.", "Von Szenen und besiegten Bossen.")
                         : SAYS("OTHERS STAY AS THEY ARE.", "ほかはそのまま", "Les autres restent.", "Andere bleiben, wie sie sind.");
    case COMFORT_SHAKING:
        return line == 0 ? SAYS("OF EARTHQUAKES, BOSSES AND SPELLS.", "じしん、ボス、まほう", "Séismes, boss et sorts.", "Bei Erdbeben, Bossen und Zaubern.")
                         : SAYS("ORIGINAL: 30 TIMES A SECOND.", "オリジナルは1びょうに30かい", "Original : 30 fois par seconde.", "Original: 30-mal in der Sekunde.");
    case COMFORT_STEPS:
        return line == 0 ? SAYS("A HERO'S HEAD RISES AND SINKS SOFTLY.", "あるくとき、あたまがゆっくりうごく", "La tête des héros monte et descend", "Die Köpfe der Helden heben und")
                         : SAYS("ORIGINAL: IT HOPS WITH EACH POSE.", "オリジナルはきゅうにうごく", "en douceur. Original : par bonds.", "senken sich weich. Original: ruckweise.");
    case COMFORT_SOFTENING:
        return line == 0 ? SAYS("A STILL PICTURE LOOKS AS A MOVING ONE:", "とまっても、うごくときとおなじみえかた", "À l'arrêt comme en marche :", "Im Stand wie in Bewegung:")
                         : SAYS("NO FLASH WHEN YOU SET OUT OR STOP.", "うごきだしのちらつきをおさえる", "pas d'éclat au départ ni à l'arrêt.", "kein Aufblitzen beim Losgehen.");
    case COMFORT_PICTURES:
        return line == 0 ? SAYS("SMOOTH: AS MANY AS THE SCREEN SHOWS.", "なめらか: がめんにあわせます", "Fluide : autant que l'écran en montre.", "Flüssig: so viele der Bildschirm zeigt.")
                         : SAYS("60: ONE FOR EACH STEP OF THE GAME.", "60: ゲームの1ステップに1まい", "60 : une par pas du jeu.", "60: eines für jeden Schritt des Spiels.");
    default:
        return "";
    }
}

void comfort_look(ComfortLook *look, int chosen)
{
    look->chosen = chosen;
    for (int row = 0; row < COMFORTS; row++)
        look->now[row] = comfort_of((Comfort)row);
    look->rate = rate_of_screen();
}

void comfort_draw(Canvas *c, const ComfortLook *look)
{
    enum { ASIDE = 8 };
    const Area back = box_of(COMFORT_BACK);

    canvas_clear(c);
    canvas_page(c, page, SAYS("EASY ON THE EYES", "めにやさしく", "Doux pour les yeux", "Augenschonend"));
    for (int row = 0; row < COMFORTS; row++) {
        const Area box = box_of(row);
        const char *now = choice_of(row, look->now[row]);
        char smooth[32];

        if (row == COMFORT_PICTURES && look->now[row] == PICTURES_SCREEN && look->rate != 0) {
            snprintf(smooth, sizeof smooth, "%s %u", now, look->rate);
            now = smooth;
        }

        const int right = box.x + box.w - ASIDE, y = box.y + (ROW - LINE) / 2;

        canvas_text(c, name_of(row), box.x + ASIDE, y, right, INK_WHITE);
        canvas_text(c, now, right - text_width(now), y, right, INK_YELLOW);
        if (row == look->chosen)
            canvas_corners(c, box);
    }
    for (int line = 0; line < HINT_LINES; line++)
        canvas_text_centred(c, hint_of(look->chosen, line),
                            (Area){ page.x, page.y + page.h - WINDOW_CELL - (HINT_LINES - line) * LINE, page.w, LINE }, INK_GREY);
    canvas_window(c, back, look->chosen == COMFORT_BACK, true);
    canvas_text_centred(c, SAYS("BACK", "戻る", "Retour", "Zurück"), (Area){ back.x, back.y + WINDOW_CELL, back.w, LINE }, INK_WHITE);
}

int comfort_at(int x, int y)
{
    for (int item = 0; item <= COMFORT_BACK; item++) {
        const Area box = box_of(item);

        if (x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h)
            return item;
    }
    return -1;
}

int comfort_beside(int item, int step) { return (item + step + COMFORT_BACK + 1) % (COMFORT_BACK + 1); }
