#include <gb/gb.h>
#include <stdint.h>

/*
 * ExpLoRe - a tiny Game Boy DMG platformer
 * Built with GBDK-2020.
 *
 * Controls:
 *   LEFT / RIGHT : move
 *   A or B       : jump
 *   START        : restart
 */

#define SCREEN_W 160
#define SCREEN_H 144
#define MAP_W 20
#define MAP_H 18

/* DMG tile pixels, two bytes per row: low plane then high plane. */
static const uint8_t background_tiles[] = {
    /* Tile 0: blank */
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,
    0x00,0x00, 0x00,0x00, 0x00,0x00, 0x00,0x00,

    /* Tile 1: ground block */
    0xFF,0x00, 0x81,0x00, 0xBD,0x00, 0xA5,0x00,
    0xA5,0x00, 0xBD,0x00, 0x81,0x00, 0xFF,0x00,

    /* Tile 2: exit marker */
    0x18,0x00, 0x3C,0x00, 0x7E,0x00, 0xDB,0x00,
    0xFF,0x00, 0x3C,0x00, 0x3C,0x00, 0x3C,0x00
};

/* A simple 8x8 explorer sprite. */
static const uint8_t player_tile[] = {
    0x3C,0x00,
    0x7E,0x00,
    0xDB,0x00,
    0xFF,0x00,
    0x3C,0x00,
    0x3C,0x00,
    0x66,0x00,
    0xC3,0x00
};

/* 20 columns x 18 rows. Tile 1 is solid, tile 2 is the exit. */
static const uint8_t level[MAP_W * MAP_H] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
};

static uint8_t player_x = 16;
static uint8_t player_y = 120;
static int8_t velocity_y = 0;
static uint8_t grounded = 0;
static uint8_t won = 0;

static uint8_t is_solid(int16_t pixel_x, int16_t pixel_y) {
    uint8_t tx;
    uint8_t ty;

    if (pixel_x < 0 || pixel_x >= SCREEN_W || pixel_y < 0 || pixel_y >= SCREEN_H) {
        return 0;
    }

    tx = (uint8_t)pixel_x >> 3;
    ty = (uint8_t)pixel_y >> 3;

    if (tx >= MAP_W || ty >= MAP_H) return 0;
    return level[(uint16_t)ty * MAP_W + tx] == 1;
}

static void reset_game(void) {
    player_x = 16;
    player_y = 120;
    velocity_y = 0;
    grounded = 0;
    won = 0;
    move_sprite(0, player_x, player_y);
}

void main(void) {
    uint8_t keys;
    uint8_t previous_keys = 0;
    int16_t next_x;
    int16_t next_y;

    DISPLAY_OFF;

    BGP_REG = 0xE4; /* DMG shades: white, light gray, dark gray, black */
    OBP0_REG = 0xE4;

    set_bkg_data(0, 3, background_tiles);
    set_bkg_tiles(0, 0, MAP_W, MAP_H, level);

    set_sprite_data(0, 1, player_tile);
    set_sprite_tile(0, 0);
    move_sprite(0, player_x, player_y);

    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;

    while (1) {
        keys = joypad();

        if (keys & J_START) {
            reset_game();
        }

        if (!won) {
            /* Horizontal movement, with a simple side collision check. */
            next_x = player_x;
            if (keys & J_LEFT)  next_x -= 2;
            if (keys & J_RIGHT) next_x += 2;

            if (next_x < 0) next_x = 0;
            if (next_x > 152) next_x = 152;

            if (!is_solid(next_x, player_y + 2) &&
                !is_solid(next_x, player_y + 7)) {
                player_x = (uint8_t)next_x;
            }

            /* Jump only on a fresh A/B press while standing on a platform. */
            if (grounded && ((keys & J_A) || (keys & J_B)) &&
                !((previous_keys & J_A) || (previous_keys & J_B))) {
                velocity_y = -6;
                grounded = 0;
            }

            /* Gravity and vertical collision. */
            velocity_y += 1;
            if (velocity_y > 4) velocity_y = 4;
            next_y = (int16_t)player_y + velocity_y;

            if (velocity_y >= 0 &&
                (is_solid(player_x + 2, next_y + 7) ||
                 is_solid(player_x + 6, next_y + 7))) {
                player_y = (uint8_t)(((next_y + 7) >> 3) << 3) - 8;
                velocity_y = 0;
                grounded = 1;
            } else if (velocity_y < 0 &&
                       (is_solid(player_x + 2, next_y) ||
                        is_solid(player_x + 6, next_y))) {
                velocity_y = 0;
            } else {
                player_y = (uint8_t)next_y;
                grounded = 0;
            }

            /* Falling off the screen sends the explorer back to the start. */
            if (player_y > 136) {
                reset_game();
            }

            /* Reach the far-right side to finish this first test level. */
            if (player_x >= 144 && player_y >= 112) {
                won = 1;
            }

            move_sprite(0, player_x, player_y);
        }

        previous_keys = keys;
        wait_vbl_done();
    }
}
