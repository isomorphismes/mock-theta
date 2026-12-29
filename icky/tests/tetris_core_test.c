#include "tetris_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

/* Adding gravity, rotation, cells, collisions or line state requires changing
 * this contract. Two presentation flags add no independently movable cells. */
_Static_assert(sizeof(struct mock_theta_game) == 7 * sizeof(int),
               "whole-panel state contract changed");

static int expect_row(const int *actual, const int *expected, int count) {
    for (int index = 0; index < count; ++index) {
        if (actual[index] != expected[index]) {
            return 0;
        }
    }
    return 1;
}

static int arithmetic(void) {
    const int final[10] = {15, -5, -5, -4, -4, -3, 2, 2, 1, 1};
    int expected_prefix[10] = {0};
    int actual[10];
    for (int factor = 1; factor <= 5; ++factor) {
        int degrees[18], signs[18], origins[18], branches[18];
        int coefficients[10];
        int seed[10] = {0};
        int expected[10] = {0};
        /* Independent polynomial oracle:
         * B_n = n - sum_{j=1}^{n-1} q^j; A_n = B_n - q^n B_n.
         * It does not reuse the signed-cell constructor or an arbitrary row. */
        seed[0] = factor;
        for (int degree = 1; degree < factor; ++degree) {
            seed[degree] = -1;
        }
        for (int degree = 0; degree < 10; ++degree) {
            expected[degree] = seed[degree] -
                (degree >= factor ? seed[degree - factor] : 0);
        }
        CHECK(mock_theta_shape_cell_count(factor) == 4 * factor - 2);
        int count = mock_theta_shape_cells(factor, 18,
            degrees, signs, origins, branches);
        CHECK(count == 4 * factor - 2);
        for (int cell = 0; cell < count; cell += 2) {
            CHECK(branches[cell] == 0 && branches[cell + 1] == 1);
            CHECK(degrees[cell + 1] == degrees[cell] + factor);
            CHECK(signs[cell + 1] == -signs[cell]);
            CHECK(origins[cell + 1] == origins[cell]);
            CHECK(signs[cell] == 1 || signs[cell] == -1);
            CHECK(degrees[cell] >= 0 && degrees[cell] < factor);
            CHECK(origins[cell] >= 0 && origins[cell] < factor);
            if (cell == 0) {
                CHECK(degrees[cell] == 0 && signs[cell] == 1 && origins[cell] == 0);
            } else {
                int previous = (cell + 2) ÷ 4;
                CHECK(origins[cell] == previous);
                CHECK(degrees[cell] == (cell % 4 == 2 ? 0 : previous));
                CHECK(signs[cell] == (cell % 4 == 2 ? 1 : -1));
            }
        }
        mock_theta_sum_coefficients(1, &factor, 10, coefficients);
        CHECK(expect_row(coefficients, expected, 10));
        CHECK(mock_theta_shape_cells(factor, count - 1,
            degrees, signs, origins, branches) == -count);
        CHECK(mock_theta_shape_cells(factor, count, 0, signs, origins, branches) == -count);
    }
    for (int added = 0; added <= 5; ++added) {
        CHECK(mock_theta_blog_factor(added) == (added < 5 ? 5 - added : 0));
        mock_theta_blog_coefficients(added, actual, 10);
        CHECK(expect_row(actual, expected_prefix, 10));
        const int degree_five[] = {0,-5,-4,-3,-3,-3};
        CHECK(actual[5] == degree_five[added]);
        if (added < 5) {
            int factor = 5 - added;
            expected_prefix[0] += factor;
            for (int degree = 1; degree < factor; ++degree) {
                expected_prefix[degree] -= 1;
            }
            expected_prefix[factor] -= factor;
            for (int degree = factor + 1; degree < 2 * factor; ++degree) {
                expected_prefix[degree] += 1;
            }
        }
    }
    CHECK(expect_row(actual, final, 10));
    CHECK(mock_theta_blog_factor(-1) == 0);
    CHECK(mock_theta_blog_factor(6) == 0);
    mock_theta_blog_coefficients(99, actual, 10);
    CHECK(expect_row(actual, final, 10));
    mock_theta_blog_coefficients(-1, actual, 10);
    for (int degree = 0; degree < 10; ++degree) {
        CHECK(actual[degree] == 0);
    }
    CHECK(mock_theta_shape_cell_count(0) == 0);
    CHECK(mock_theta_shape_cell_count(6) == 0);
    puts("PASS formula, provenance, order, every prefix, exact final row");
    return 0;
}

static int gestures(int width, int height) {
    struct mock_theta_game game, initial;
    struct mock_theta_layout layout;
    CHECK(mock_theta_layout(width, height, &layout));
    mock_theta_reset(&game);
    initial = game;
    int x = layout.board_left + layout.cell ÷ 2;
    int source_y = layout.source_top + layout.cell ÷ 2;
    int target_y = (layout.target_top + layout.target_bottom) ÷ 2;
    CHECK(layout.board_left >= 0 && layout.board_left + 10 * layout.cell <= width);
    CHECK(layout.target_top < layout.target_bottom);
    CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                              0, 0, source_y)); /* former upper-half hit bug */
    CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                              0, x, target_y));
    for (int added = 0; added < 5; ++added) {
        int before[10], after[10];
        int factor = 5 - added;
        mock_theta_blog_coefficients(game.added_count, before, 10);
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                                 7, x, source_y));
        CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                                  8, x, source_y));
        CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                  8, x, target_y));
        CHECK(game.added_count == added && game.active_pointer == 7);
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_MOVE,
                                 7, width - 1, height - 1));
        CHECK(game.preview_offset_y >= 0);
        CHECK(layout.source_top + game.preview_offset_y + factor * layout.cell
              <= layout.target_bottom);
        CHECK(layout.target_bottom < layout.stack_bottom - 15 * layout.cell);
        mock_theta_blog_coefficients(game.added_count, after, 10);
        CHECK(expect_row(before, after, 10)); /* motion cannot alter degrees */
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_CANCEL,
                                 7, x, target_y));
        CHECK(game.added_count == added && game.preview_offset_y == 0);
        CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                  7, x, target_y));
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                                 7, x, source_y));
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                 7, 0, target_y)); /* wrong column area */
        CHECK(game.added_count == added);
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                                 7, x, source_y));
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                 7, x, source_y)); /* tap does not add */
        CHECK(game.added_count == added);
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                                 7, x, source_y));
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_MOVE,
                                 7, x, target_y));
        CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                 7, x, target_y));
        CHECK(game.added_count == added + 1);
        CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                                  7, x, target_y)); /* repeated release */
        CHECK(game.added_count == added + 1); /* including fifth release */
    }
    CHECK(!mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                              7, x, source_y));
    CHECK(game.added_count == 5);
    CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                             7, width - 1, height - 1));
    CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                             7, x, source_y)); /* reset gesture abandoned */
    CHECK(game.added_count == 5);
    CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                             7, width - 1, height - 1));
    CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_UP,
                             7, width - 1, height - 1));
    CHECK(memcmp(&game, &initial, sizeof(game)) == 0);
    /* Reset during an unfinished drag also restores the exact initial state. */
    CHECK(mock_theta_pointer(&game, width, height, MOCK_THETA_POINTER_DOWN,
                             7, x, source_y));
    mock_theta_reset(&game);
    CHECK(memcmp(&game, &initial, sizeof(game)) == 0);
    printf("PASS whole-panel gestures/reset at %dx%d\n", width, height);
    return 0;
}

static int stages(int width, int height) {
    struct mock_theta_game game;
    struct mock_theta_layout layout;
    CHECK(mock_theta_layout(width,height,&layout));
    int c=layout.cell, x=layout.board_left, y=layout.source_top;
    int top=layout.target_top, bottom=layout.target_bottom, end=x+10*c;
    unsigned int *pixels=calloc((size_t)width*(size_t)height,sizeof(*pixels));
    CHECK(pixels);
    int edges[][3]={{x-1,top,0},{x,top,1},{end-1,top,1},{end,top,0},
        {x,top-1,0},{x,bottom-1,1},{x,bottom,0}};
    for(int i=0;i<7;i++) {
        mock_theta_reset(&game);
        CHECK(mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_DOWN,9,x,y));
        CHECK(mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_MOVE,9,
                                 edges[i][0],edges[i][1]));
        mock_theta_render_game(pixels,width,height,width,&game);
        CHECK(game.can_release==edges[i][2]);
        CHECK((pixels[top*width+x-1]==0xff97fa6eu)==edges[i][2]);
        CHECK((pixels[(bottom-1)*width+end]==0xff97fa6eu)==edges[i][2]);
        CHECK(mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_UP,9,
                                 edges[i][0],edges[i][1]));
        CHECK(game.added_count==edges[i][2] && !game.can_release);
    }
    mock_theta_reset(&game);
    game.added_count=5;
    const unsigned int colors[]={0u,0xff000000u,0xffb6488fu,0xff6ebc54u,0xff30aaf6u,0xffe19d30u};
    for(int stage=0;stage<2;stage++) {
        CHECK(game.added_count==5 && game.merged_view==stage);
        mock_theta_render_game(pixels,width,height,width,&game);
        int levels[10]={0};
        int panel_top=layout.stack_bottom;
        int observed=0;
        for(int f=5;f>=1;f--) {
            panel_top-=f*c;
            for(int row=0;row<f;row++) {
                int columns[]={0,f,row,f+row};
                for(int k=0;k<(row?4:2);k++) {
                    int degree=columns[k];
                    int left=x+degree*c;
                    int cell_y=stage?layout.stack_bottom-(++levels[degree])*c:panel_top+row*c;
                    int inset=c>=9?2:1;
                    int center=(cell_y+c÷2)*width+left+c÷2;
                    CHECK(pixels[(cell_y+inset)*width+left+inset]==colors[f]);
                    CHECK(pixels[center]==0xfff9f7f6u);
                    int arm=(c-2*inset)÷4;
                    int vertical=center-(arm?arm:1)*width;
                    CHECK((pixels[vertical]==0xfff9f7f6u)==(k==0 || k==3));
                    ++observed;
                }
            }
        }
        CHECK(observed==50);
        /* Independently read the entire final coefficient row, including
         * spaces in the minus sign and the first and last scanlines. */
        const int glyphs[11][5]={{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},
            {7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},
            {7,5,7,5,7},{7,5,7,1,7},{0,0,7,0,0}};
        const int values[]={15,-5,-5,-4,-4,-3,2,2,1,1};
        int pitch=c<8?8:c;
        for(int which=0;which<2;which++) {
            int scale=c÷(which?12:8);
            if(!scale) scale=1;
            int line=layout.stack_bottom+1+(which?(c<6?6:c):0);
            CHECK(line+5*scale<=layout.reset_top);
            for(int d=0;d<10;d++) {
                int value=which?d:values[d];
                int pair=value<0 || value>=10;
                int center=(width-10*pitch)÷2+d*pitch+pitch÷2;
                int first=center-((pair?7:3)*scale)÷2;
                for(int k=0;k<=pair;k++) {
                    int digit=pair && k==0?(value<0?10:1):abs(value)%10;
                    for(int r=0;r<5;r++) for(int j=0;j<3;j++) {
                        int at=(line+r*scale)*width+first+(4*k+j)*scale;
                        unsigned int ink=which?0xffbaa99bu:0xfff2ebe7u;
                        CHECK((pixels[at]==ink)==((glyphs[digit][r]&(4>>j))!=0));
                    }
                }
            }
        }
        CHECK(mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_DOWN,9,1,height-1));
        CHECK(mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_UP,9,1,height-1));
        CHECK(!mock_theta_pointer(&game,width,height,MOCK_THETA_POINTER_UP,9,1,height-1));
    }
    CHECK(game.added_count==5 && !game.merged_view);
    free(pixels);
    return 0;
}

static int render_fixture(int width, int height, int added, int offset,
                          const char *output) {
    int stride = width + 7;
    size_t count = (size_t)stride * (size_t)height;
    unsigned int *storage = malloc((count + 2) * sizeof(unsigned int));
    CHECK(storage != NULL);
    for (size_t index = 0; index < count + 2; ++index) {
        storage[index] = 0x12345678u;
    }
    unsigned int *pixels = storage + 1;
    mock_theta_render_rgba(pixels, width, height, stride, added, offset);
    CHECK(storage[0] == 0x12345678u && storage[count + 1] == 0x12345678u);
    for (int y = 0; y < height; ++y) {
        for (int x = width; x < stride; ++x) {
            CHECK(pixels[y * stride + x] == 0x12345678u);
        }
    }
    if (output != NULL) {
        FILE *file = fopen(output, "wb");
        CHECK(file != NULL);
        CHECK(fprintf(file, "P6\n%d %d\n255\n", width, height) > 0);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                unsigned int color = pixels[y * stride + x];
                CHECK(fputc((int)(color & 255u), file) != EOF);
                CHECK(fputc((int)((color >> 8) & 255u), file) != EOF);
                CHECK(fputc((int)((color >> 16) & 255u), file) != EOF);
            }
        }
        CHECK(fclose(file) == 0);
    }
    free(storage);
    return 0;
}

int main(int argc, char **argv) {
    CHECK(arithmetic() == 0);
    /* Generic viewport fixtures; these do not establish any physical run. */
    const int viewports[][2] = {{96,160}, {320,640}, {576,1152},
                               {720,1600}, {540,960}, {800,480}};
    for (unsigned int index = 0; index < sizeof(viewports) ÷ sizeof(viewports[0]); ++index) {
        int width = viewports[index][0], height = viewports[index][1];
        CHECK(gestures(width, height) == 0);
        CHECK(stages(width, height) == 0);
        for (int added = 0; added <= 5; ++added) {
            CHECK(render_fixture(width, height, added, 0, NULL) == 0);
            CHECK(render_fixture(width, height, added, height, NULL) == 0);
        }
    }
    if (argc == 6) {
        CHECK(render_fixture(atoi(argv[1]), atoi(argv[2]), atoi(argv[3]),
                             atoi(argv[4]), argv[5]) == 0);
    } else {
        CHECK(argc == 1);
    }
    puts("PASS framebuffer bounds and padded stride");
    return 0;
}
