/* comfort.c: the choices of Easy on the Eyes, and their file (comfort.h). */
#include "eyes/comfort.h"

#include <string.h>

#include "nshvc/nshvc.h"

/* A file from before a row was there has 0 for it, which is what is usual. The version goes up when something else becomes usual. */
enum { MEDIUM_WAS_USUAL = 1, FILE_VERSION = 2, ROWS_MOST = 32 };
typedef struct SavedComfort { u32 version; u8 rows[ROWS_MOST]; } SavedComfort;
_Static_assert((int)COMFORTS <= (int)ROWS_MOST, "each has its byte");

static const char FILE_NAME[] = "eyes.sav";
static const u8 choices[COMFORTS] = { [COMFORT_CAMERA] = 3, [COMFORT_SLANTS] = 2, [COMFORT_FLASHES] = 2, [COMFORT_SHAKING] = 3, [COMFORT_STEPS] = 2,
                                       [COMFORT_SOFTENING] = 4, [COMFORT_PICTURES] = 2 };
static SavedComfort chosen = { .version = FILE_VERSION };

void comfort_open(void)
{
    SavedComfort file;

    memset(&file, 0, sizeof file);
    if (nshvc_save_read(FILE_NAME, &file, sizeof file) != (int)sizeof file)
        return;
    if (file.version == MEDIUM_WAS_USUAL) {     /* whoever had chosen strong or light keeps it; the others have what is usual now */
        enum { OLD_STRONG = 1, OLD_LIGHT = 3 };
        const u8 old = file.rows[COMFORT_SOFTENING];

        file.rows[COMFORT_SOFTENING] = old == OLD_STRONG ? SOFTENING_STRONG : old == OLD_LIGHT ? SOFTENING_LIGHT : SOFTENING_OFF;
    } else if (file.version != FILE_VERSION) {
        return;
    }
    for (int row = 0; row < COMFORTS; row++)
        chosen.rows[row] = file.rows[row] < choices[row] ? file.rows[row] : 0;
}

int comfort_of(Comfort row) { return chosen.rows[row]; }

void comfort_turn(Comfort row, int by)
{
    chosen.rows[row] = (u8)((chosen.rows[row] + by + choices[row]) % choices[row]);
    nshvc_save_write(FILE_NAME, &chosen, sizeof chosen);
}
