/* Host-only regression. Inputs are two P6 frames from the pinned ICK run.
 * The offsets below are explicit fixtures for the 576 x 1152 board. */
#include "tetris_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(test) do { if (!(test)) { fprintf(stderr, "bad input or control at line %d\n", __LINE__); exit(2); } } while (0)
static unsigned int pixels[720*1600];

static void check_frame(const char *path, const char *header, int w, int h, int added, int offset) {
    FILE *in = fopen(path, "rb");
    REQUIRE(in != NULL);
    for (const char *s = header; *s; ++s) REQUIRE(fgetc(in) == *s);
    mock_theta_render_rgba(pixels, w, h, w, added, offset);
    for (int i = 0; i < w*h; ++i)
        for (int shift = 0; shift <= 16; shift += 8)
            REQUIRE(fgetc(in) == (int)((pixels[i] >> shift) & 255u));
    REQUIRE(fgetc(in) == EOF && !ferror(in));
    REQUIRE(fclose(in) == 0);
}

static unsigned int rgb(int x, int y) {
    return pixels[y*576 + x] & 0xffffffu;
}

static int green_pixels(void) {
    int count = 0;
    for (int y = 333; y < 449; ++y)
        for (int x = 103; x < 473; ++x)
            count += rgb(x, y) == 0x283416u;
    return count;
}

int main(int argc, char **argv) {
    REQUIRE(argc == 3);
    check_frame(argv[2], "P6\n720 1600\n255\n", 720, 1600, 4, 180);
    check_frame(argv[1], "P6\n576 1152\n255\n", 576, 1152, 5, 0);
    puts("control\tboth ICK host frames match byte for byte");

    const int heights[10] = {15,5,5,6,6,7,2,2,1,1};
    const int expected[10] = {15,-5,-5,-4,-4,-3,2,2,1,1};
    printf("final coefficients from 50 signs");
    for (int d = 0; d < 10; ++d) {
        int sum = 0;
        for (int level = 0; level < heights[d]; ++level) {
            int x = 121 + 37*d, y = 1022 - 37*level;
            REQUIRE(rgb(x,y) == 0xf9f7f6u);
            sum += rgb(x,y-6) == 0xf9f7f6u ? 1 : -1;
        }
        REQUIRE(sum == expected[d]);
        printf("\t%d",sum);
    }
    puts("");
    printf("A2 and A1 colors (RGB hex)");
    for (int level=12; level<=14; level+=2) {
        unsigned int c = rgb(109,1010-37*level);
        printf("\t%02x%02x%02x",c&255u,(c>>8)&255u,(c>>16)&255u);
    }
    puts("");

    /* A5 has one negative singleton in degrees 1..4 and its shifted
       positive counterpart in degrees 6..9. Both copies track row j. */
    mock_theta_render_rgba(pixels,576,1152,576,0,0);
    int diagonal = 0, first_row = 0;
    for (int j = 1; j <= 4; ++j) {
        for (int copy = 0; copy < 2; ++copy) {
            int x = 121 + (j + 5*copy)*37;
            diagonal += rgb(x,129+37*j) == 0xf9f7f6u;
            first_row += rgb(x,129) == 0xf9f7f6u;
        }
    }
    printf("A5 diagonal signs (expected 8)\t%d\nA5 singletons in row zero (expected 0)\t%d\n",diagonal,first_row);
    int green = green_pixels();
    REQUIRE(green > 0);
    struct mock_theta_game game;
    mock_theta_reset(&game);
    REQUIRE(mock_theta_pointer(&game,576,1152,MOCK_THETA_POINTER_DOWN,7,121,129));
    REQUIRE(mock_theta_pointer(&game,576,1152,MOCK_THETA_POINTER_MOVE,7,121,282));
    mock_theta_render_rgba(pixels,576,1152,576,game.added_count,game.preview_offset_y);
    int before = green_pixels();
    REQUIRE(mock_theta_pointer(&game,576,1152,MOCK_THETA_POINTER_MOVE,7,121,333));
    mock_theta_render_rgba(pixels,576,1152,576,game.added_count,game.preview_offset_y);
    int at = green_pixels();
    REQUIRE(mock_theta_pointer(&game,576,1152,MOCK_THETA_POINTER_UP,7,121,333));
    REQUIRE(game.added_count == 1);
    printf("green pixels at rest, 51 px before target, on target\t%d\t%d\t%d\n",green,before,at);
    printf("committed panels\t%d\n",game.added_count);
    return (diagonal == 8 && first_row == 0 && before > 0 && at > 0) ? 0 : 1;
}
