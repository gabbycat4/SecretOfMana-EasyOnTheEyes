/* The flight: the far hills and the sky above the ground, which move past as the flyer turns. */
#include "engine/flight_horizon.h"

#include <string.h>

#include "data/data.h"
#include "system/state.h"
#include "video/video.h"

enum { COLUMN_TILES = 16, SCREEN_COLUMNS = 32, MAP_COLUMNS = 128, MAP_ROWS = 64, TILE_DOTS = 8 };

/* The two layers above the horizon turn at different speeds, each with a picture that comes round after its columns. */
typedef struct HorizonLayer {
    TileMap map;
    DataSet picture;
    int columns;
    s32 scroll;                 /* across, in 256ths of a dot */
    int shown;                  /* the scroll when a column was put in last, in dots, a multiple of 8 */
    int column;                 /* the picture's column at the left edge */
} HorizonLayer;

static KEEP HorizonLayer near_layer = { .map = MAP_FLIGHT_1, .picture = SET_FLIGHT_HORIZON_NEAR, .columns = 224 };
static KEEP HorizonLayer far_layer = { .map = MAP_FLIGHT_2, .picture = SET_FLIGHT_HORIZON_FAR, .columns = 160 };

/* A column of the picture goes into the map. */
static void put_column(const HorizonLayer *layer, int x, int column)
{
    u16 tiles[COLUMN_TILES];

    memcpy(tiles, data_at(layer->picture, (u16)(column * sizeof tiles)), sizeof tiles);
    video_map(layer->map, x, 0, 1, COLUMN_TILES, tiles);
}

/* Moves a layer and, if a new column of tiles comes into sight, puts it into the map. */
static void turn_layer(HorizonLayer *layer, bool right, int step)
{
    layer->scroll += right ? step : -step;
    int shown = layer->scroll >> 8 & 0x3F8;     /* the map comes round after 1024 dots */
    if (shown == layer->shown)
        return;
    layer->shown = shown;

    int x = shown / 8;
    int column;
    if (right) {
        layer->column = (layer->column + 1) % layer->columns;
        column = (layer->column + SCREEN_COLUMNS) % layer->columns;
        x = (x + SCREEN_COLUMNS) % MAP_COLUMNS;
    } else {
        layer->column = (layer->column + layer->columns - 1) % layer->columns;
        column = layer->column;
    }

    put_column(layer, x, column);
}

/*
 * More clouds for a wider view. The pictures have one dark streak eleven times, and four white banks that are all put together from the same
 * tiles. The original's screen shows two of them at a time, a wider view up to five beside each other. There the first of each kind stays, and
 * the others are drawn anew from its dots: stretched here and squeezed there, higher or lower, so that each has its own length and outline.
 */
enum { STREAK_ROWS = 2, BANK_ROWS = 3, FIRST_CLOUD = 2, CLOUD_COLUMNS = 16, CLOUD_DOTS = CLOUD_COLUMNS * TILE_DOTS };
enum { OWN_TILES = 128, MORE_TILES = 422, MOST_KNOTS = 7 };           /* the tiles of the game's data; those of the new clouds follow */

/* What one place of a new cloud shows: this column of dots of the first one, so many 16ths as high, and at which line the middle of the first
   one is. Between two places all three go over from one to the other; the places are evenly spaced. */
typedef struct CloudKnot { u8 from, height, line; } CloudKnot;
typedef struct Cloud { u8 column, row, columns, knots; CloudKnot shape[MOST_KNOTS]; } Cloud;

/* The clouds of a layer: where the first one is, the line that is its middle, the tile where nothing is, and the new ones. */
typedef struct Clouds { DataSet picture; u8 row, rows, middle, back, empty, count; const Cloud *all; } Clouds;

static const Cloud streaks[] = {
    { 13, 6, 12, 4, { { 0, 13, 9 }, { 40, 17, 8 }, { 90, 14, 7 }, { 127, 13, 8 } } },
    { 22, 1, 20, 6, { { 0, 9, 9 }, { 18, 10, 9 }, { 44, 15, 8 }, { 66, 10, 7 }, { 90, 13, 6 }, { 127, 10, 6 } } },
    { 36, 8, 9, 4, { { 0, 10, 6 }, { 50, 12, 7 }, { 95, 10, 8 }, { 127, 10, 9 } } },
    { 49, 2, 15, 5, { { 0, 11, 5 }, { 40, 18, 7 }, { 64, 16, 8 }, { 96, 9, 9 }, { 127, 8, 10 } } },
    { 67, 1, 18, 6, { { 0, 9, 8 }, { 28, 8, 8 }, { 60, 11, 8 }, { 84, 17, 8 }, { 110, 14, 7 }, { 127, 10, 7 } } },
    { 82, 4, 11, 4, { { 0, 16, 10 }, { 30, 19, 9 }, { 80, 12, 8 }, { 127, 10, 6 } } },
    { 108, 0, 22, 7, { { 0, 8, 8 }, { 20, 12, 9 }, { 36, 16, 8 }, { 62, 9, 7 }, { 84, 12, 7 }, { 108, 16, 8 }, { 127, 10, 9 } } },
    { 137, 0, 13, 4, { { 0, 9, 7 }, { 60, 9, 7 }, { 100, 17, 8 }, { 127, 12, 8 } } },
    { 168, 6, 8, 3, { { 0, 12, 7 }, { 55, 13, 8 }, { 127, 11, 8 } } },
    { 196, 6, 17, 6, { { 0, 10, 9 }, { 34, 16, 9 }, { 58, 17, 8 }, { 72, 12, 8 }, { 98, 10, 7 }, { 127, 9, 6 } } },
};
static const Cloud banks[] = {
    { 63, 11, 11, 6, { { 1, 9, 20 }, { 30, 13, 20 }, { 52, 9, 20 }, { 70, 8, 20 }, { 100, 11, 20 }, { 127, 8, 20 } } },
    { 89, 11, 19, 7, { { 1, 8, 20 }, { 20, 12, 20 }, { 48, 17, 20 }, { 70, 11, 20 }, { 90, 10, 20 }, { 110, 14, 20 }, { 127, 9, 20 } } },
    { 128, 11, 14, 6, { { 1, 8, 20 }, { 22, 8, 20 }, { 48, 11, 20 }, { 70, 17, 20 }, { 96, 16, 20 }, { 127, 9, 20 } } },
};
static const Clouds layer_clouds[] = {
    { SET_FLIGHT_HORIZON_NEAR, 3, STREAK_ROWS, 8, 0, 0, COUNT(streaks), streaks },
    { SET_FLIGHT_HORIZON_FAR, 11, BANK_ROWS, 21, 15, 1, COUNT(banks), banks },
};

enum { TILE_NUMBER = 0x3FF };

static u16 word_at(DataSet picture, int column, int row) { return data_u16(data_at(picture, (u16)((column * COLUMN_TILES + row) * sizeof(u16)))); }

/* The dots of the first cloud of a layer, as numbers of colours. */
static void read_first(const Clouds *clouds, u8 dots[BANK_ROWS * TILE_DOTS][CLOUD_DOTS])
{
    enum { PLANES = 4 };

    for (int y = 0; y < clouds->rows * TILE_DOTS; y++) {
        for (int x = 0; x < CLOUD_DOTS; x++) {
            int tile = word_at(clouds->picture, FIRST_CLOUD + x / TILE_DOTS, clouds->row + y / TILE_DOTS) & TILE_NUMBER;
            const u8 *lines = data_at(SET_FLIGHT_HORIZON_TILES, (u16)(tile * PLANES * TILE_DOTS));

            dots[y][x] = 0;
            for (int plane = 0; plane < PLANES; plane++)
                dots[y][x] |= (u8)((lines[plane / 2 * TILE_DOTS * 2 + y % TILE_DOTS * 2 + plane % 2] >> (TILE_DOTS - 1 - x % TILE_DOTS) & 1) << plane);
        }
    }
}

/* Between two values, `part` 256ths of the way; in 256ths. */
static int between(int one, int other, int part) { return one * (256 - part) + other * part; }

/* The dot at a place of a new cloud. */
static int cloud_dot(const Clouds *clouds, const Cloud *cloud, u8 dots[BANK_ROWS * TILE_DOTS][CLOUD_DOTS], int x, int y)
{
    int at = x * (cloud->knots - 1) * 256 / (cloud->columns * TILE_DOTS), part = at & 0xFF;
    const CloudKnot *left = &cloud->shape[at >> 8], *right = left + 1;
    int column = between(left->from, right->from, part) >> 8;
    int away = y * 256 + 128 - between(left->line, right->line, part);      /* from the middle, in 256ths */
    int line = clouds->middle + (away * 16 * 256 / between(left->height, right->height, part) >> 8);

    return line < 0 || line >= clouds->rows * TILE_DOTS ? clouds->back : dots[line][column];
}

/* Draws the new clouds. Their tiles follow each other as they stand in the lists, row by row. */
void FlightMakeClouds(void)
{
    enum { TILE_BYTES = 32 };
    u8 tiles[MORE_TILES][TILE_BYTES];
    int count = 0;

    memset(tiles, 0, sizeof tiles);
    for (const Clouds *clouds = layer_clouds; clouds < layer_clouds + COUNT(layer_clouds); clouds++) {
        u8 dots[BANK_ROWS * TILE_DOTS][CLOUD_DOTS];

        read_first(clouds, dots);
        for (const Cloud *cloud = clouds->all; cloud < clouds->all + clouds->count; cloud++) {
            for (int i = 0; i < clouds->rows * cloud->columns; i++) {
                u8 *lines = tiles[count++];

                for (int dot = 0; dot < TILE_DOTS * TILE_DOTS; dot++) {
                    int x = dot % TILE_DOTS, y = dot / TILE_DOTS;
                    int colour = cloud_dot(clouds, cloud, dots, i % cloud->columns * TILE_DOTS + x, i / cloud->columns * TILE_DOTS + y);

                    for (int plane = 0; plane < 4; plane++)
                        lines[plane / 2 * TILE_DOTS * 2 + y * 2 + plane % 2] |= (u8)((colour >> plane & 1) << (TILE_DOTS - 1 - x));
                }
            }
        }
    }
    video_tiles(TILES_FLIGHT, OWN_TILES, tiles, count);
}

/* A field of the picture that belongs to a cloud other than the first: it is one of the streaks, which are all that the near layer has, or stands
   where a bank was. */
static bool is_old_cloud(const Clouds *clouds, int column, int row)
{
    static const struct { u8 column, columns; } old_banks[] = { { 60, 17 }, { 89, 19 }, { 128, 14 } };

    if (clouds->picture == SET_FLIGHT_HORIZON_NEAR)
        return column < FIRST_CLOUD || column >= FIRST_CLOUD + CLOUD_COLUMNS || row < clouds->row || row >= clouds->row + clouds->rows;
    for (int i = 0; i < COUNT(old_banks); i++) {
        if (column >= old_banks[i].column && column < old_banks[i].column + old_banks[i].columns)
            return row >= clouds->row && row < clouds->row + clouds->rows;
    }
    return false;
}

/* Puts the new clouds into a column of a layer, in place of the old ones. */
static void put_clouds(const HorizonLayer *layer, int column, u16 tiles[COLUMN_TILES])
{
    int first = OWN_TILES;

    for (const Clouds *clouds = layer_clouds; clouds < layer_clouds + COUNT(layer_clouds); clouds++) {
        const u16 look = word_at(clouds->picture, FIRST_CLOUD + CLOUD_COLUMNS / 2, clouds->row) & ~TILE_NUMBER;

        for (int row = 0; row < COLUMN_TILES && clouds->picture == layer->picture; row++) {
            if (is_old_cloud(clouds, column, row))
                tiles[row] = look | clouds->empty;
        }
        for (const Cloud *cloud = clouds->all; cloud < clouds->all + clouds->count; cloud++) {
            const int across = column - cloud->column;

            for (int row = 0; row < clouds->rows && clouds->picture == layer->picture && across >= 0 && across < cloud->columns; row++)
                tiles[cloud->row + row] = (u16)(look | (first + row * cloud->columns + across));
            first += clouds->rows * cloud->columns;
        }
    }
}

/* A view larger than the screen shows more columns on both sides, and above the picture the sky's highest row again. */
static void fill_view(const HorizonLayer *layer)
{
    int beside = view.x / TILE_DOTS + 2;
    int above = view.y == 0 ? 0 : view.y / TILE_DOTS + 1;

    for (int i = -beside; i <= SCREEN_COLUMNS + beside; i++) {
        int column = (layer->column + i + layer->columns) % layer->columns;
        int x = (layer->shown / TILE_DOTS + i + MAP_COLUMNS) % MAP_COLUMNS;
        u16 tiles[COLUMN_TILES], highest[VIEW_Y_MOST / TILE_DOTS + 1];

        memcpy(tiles, data_at(layer->picture, (u16)(column * sizeof tiles)), sizeof tiles);
        if (view.x > 0)
            put_clouds(layer, column, tiles);
        video_map(layer->map, x, 0, 1, COLUMN_TILES, tiles);
        if (above == 0)
            continue;
        highest[0] = layer->map == MAP_FLIGHT_1 ? 0 : tiles[0];     /* of the clouds nothing goes on upwards */
        for (int row = 1; row < above; row++)
            highest[row] = highest[0];
        video_map(layer->map, x, MAP_ROWS - above, 1, above, highest);
    }
}

/*
 * @routine C0:8455 FlightTurnHorizon
 * WHAT IT DOES: Moves the two layers above the horizon by one frame's turn.
 * HOW: The near one goes by 7 dots, the far one by 5, or half of that for a slow turn. Every 8 dots a new column of
 * 16 tiles is needed at the edge that comes into sight: at the left one, or 32 columns further.
 */
void FlightTurnHorizon(bool right, int steps)
{
    int part = steps == 4 ? 256 : 128;

    turn_layer(&near_layer, right, 7 * part);
    turn_layer(&far_layer, right, 5 * part);
}

/* What the heading lacks to a full circle, times the width of the picture, gives its column. */
static void place_layer(HorizonLayer *layer, int lacks)
{
    layer->scroll = 0;
    layer->shown = 0;
    layer->column = lacks * layer->columns >> 8;
}

/*
 * @routine C0:8566 FlightPlaceHorizon
 * WHAT IT DOES: Finds the columns of the two layers above the horizon for the heading.
 */
void FlightPlaceHorizon(void)
{
    g.flight_heading &= 0x3FC;
    int lacks = (0x3FF - g.flight_heading) >> 2;
    place_layer(&near_layer, lacks);
    place_layer(&far_layer, lacks);
}

s32 FlightHorizonScroll(int layer) { return layer == 0 ? near_layer.scroll : far_layer.scroll; }

void FlightHorizonShow(void)
{
    if (view_is_larger()) {
        fill_view(&near_layer);
        fill_view(&far_layer);
    }
    picture.scroll[0].x = (s16)(near_layer.scroll >> 8);
    picture.scroll[1].x = (s16)(far_layer.scroll >> 8);
}
