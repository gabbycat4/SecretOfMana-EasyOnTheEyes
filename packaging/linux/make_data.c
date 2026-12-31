/* make_data.c: game.dat from the player's own cartridge, for the AppImage's first start (AppRun).
 *
 *   som-data --check ROM         says nothing and ends with 0 if it is the right one; else says why not, and ends with 1
 *   som-data ROM GAME.DAT        writes the game's data
 *
 * The converter is the game's own (native/som/tools/convert), and what it makes is what native/som/tools/convert.py makes of this ROM.
 * Of the ROM nothing is kept. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "setup.h"
#include "som_convert.h"

enum { COPIER_HEADER = 512 };

static const struct { const char *md5, *is; } known[] = {
    { "10a894199a9adc50ff88815fd9853e19", NULL },
    { "0836745a2275bad48e0f98a7925fe4a2", "This is the Japanese version, Seiken Densetsu 2. The American one, Secret of Mana (USA), is needed." },
    { "5e1602019d4e337b9c6a714a6224ba1d", "This is the French version. The American one, Secret of Mana (USA), is needed." },
    { "b57303407986c0d28f2d78f931efc59c", "This is the German version. The American one, Secret of Mana (USA), is needed." },
};

static uint8_t *read_rom(const char *path, const char **why)
{
    static uint8_t block[SOM_ROM_BYTES + COPIER_HEADER + 1];
    FILE *f = fopen(path, "rb");
    const size_t n = f != NULL ? fread(block, 1, sizeof block, f) : 0;
    uint8_t *rom = block, sum[16];
    char hex[33];
    setup_md5 md5;

    if (f == NULL) {
        *why = "The file cannot be opened.";
        return NULL;
    }
    fclose(f);
    if (n >= 4 && (memcmp(block, "PK\3\4", 4) == 0 || memcmp(block, "7z\xBC\xAF", 4) == 0)) {
        *why = "This is a compressed archive. Unpack it first, and choose the .sfc or .smc file in it.";
        return NULL;
    }
    if (n == SOM_ROM_BYTES + COPIER_HEADER) {
        rom = block + COPIER_HEADER;
    } else if (n != SOM_ROM_BYTES) {
        *why = "This is not a Secret of Mana ROM: that one has 2 MB (2,097,152 bytes).";
        return NULL;
    }
    setup_md5_init(&md5);
    setup_md5_update(&md5, rom, SOM_ROM_BYTES);
    setup_md5_final(&md5, sum);
    setup_md5_hex(sum, hex);
    for (size_t i = 0; i < sizeof known / sizeof known[0]; i++) {
        if (strcmp(hex, known[i].md5) == 0) {
            *why = known[i].is;
            return known[i].is == NULL ? rom : NULL;
        }
    }
    *why = "This is not an unchanged Secret of Mana (USA) ROM. Patched and translated ones, and bad copies, do not work.";
    return NULL;
}

/* Beside its place first and then moved there, so that half a file is never found. */
static bool write_whole(const char *path, const uint8_t *game, size_t game_bytes, const uint8_t *art, size_t art_bytes)
{
    char beside[4096];
    FILE *f;
    bool good;

    if (snprintf(beside, sizeof beside, "%s.new", path) >= (int)sizeof beside || (f = fopen(beside, "wb")) == NULL)
        return false;
    good = fwrite(game, 1, game_bytes, f) == game_bytes && fwrite(art, 1, art_bytes, f) == art_bytes;
    good = fclose(f) == 0 && good && rename(beside, path) == 0;
    if (!good)
        unlink(beside);
    return good;
}

int main(int count, char **words)
{
    const bool only_check = count == 3 && strcmp(words[1], "--check") == 0;
    const char *why_not = NULL;
    char why[400] = "";
    uint8_t *rom, *game, *art;
    size_t game_bytes, art_bytes;

    if (count != 3) {
        fprintf(stderr, "usage: som-data --check ROM, or som-data ROM GAME.DAT\n");
        return 2;
    }
    rom = read_rom(words[only_check ? 2 : 1], &why_not);
    if (rom == NULL) {
        fprintf(stderr, "%s\n", why_not);
        return 1;
    }
    if (only_check)
        return 0;
    game = som_convert(rom, SOM_US, &game_bytes, why, sizeof why, NULL);
    art = game != NULL ? som_art(game, game_bytes, NULL, &art_bytes, why, sizeof why) : NULL;
    if (art == NULL) {
        fprintf(stderr, "The game's data could not be made: %s\n", why);
        return 1;
    }
    if (!write_whole(words[2], game, game_bytes, art, art_bytes)) {
        fprintf(stderr, "The game's data could not be written to %s\n", words[2]);
        return 1;
    }
    return 0;
}
