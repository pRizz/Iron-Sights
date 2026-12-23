/* Menu rows: the cursor picks the nearest row (FORK-140). The rule in
 * port/src/port_menu_rows.c, at the sizes the Options screen and the settings
 * pages give it. ROM-free. */
#include <stdio.h>

#include "port_menu_rows.h"

static int sFailures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            sFailures++; \
        } \
    } while (0)

/* how far cy is from what a row draws, [top, top + height) */
static int distance(int cy, int top, int height)
{
    if (cy < top) return top - cy;
    if (cy >= top + height) return cy - (top + height - 1);
    return 0;
}

/* every height of a list picks a row no other row is nearer than */
static void checkNearest(int first_top, int height, int pitch, int rows)
{
    int cy;

    for (cy = first_top - 40; cy < first_top + rows * pitch + 40; cy++)
    {
        const int picked = portMenuRowNearest(cy, first_top, height, pitch, rows);
        int row;

        CHECK(picked >= 0 && picked < rows);
        for (row = 0; row < rows; row++)
        {
            if (distance(cy, first_top + row * pitch, height) < distance(cy, first_top + picked * pitch, height))
            {
                printf("FAIL: at %d of a list from %d (%d tall, %d apart, %d rows) row %d is picked and row %d is nearer\n",
                       cy, first_top, height, pitch, rows, picked, row);
                sFailures++;
            }
        }
    }
}

int main(void)
{
    int rows;
    int pitch;

    /* the Options screen: boxes 16 tall from y - 2, 32 apart; the first row at 220 in a list of three */
    CHECK(portMenuRowBandTop(250, 16, 32) == 242);
    CHECK(portMenuRowNearest(218, 218, 16, 32, 3) == 0);
    CHECK(portMenuRowNearest(241, 218, 16, 32, 3) == 0);
    CHECK(portMenuRowNearest(242, 218, 16, 32, 3) == 1);   /* 8 above the second row's box: it used to be the first row's */
    CHECK(portMenuRowNearest(249, 218, 16, 32, 3) == 1);   /* just above the second row's box */
    CHECK(portMenuRowNearest(250, 218, 16, 32, 3) == 1);
    CHECK(portMenuRowNearest(273, 218, 16, 32, 3) == 1);
    CHECK(portMenuRowNearest(274, 218, 16, 32, 3) == 2);
    /* above the first row is the first, below the last the last */
    CHECK(portMenuRowNearest(-500, 218, 16, 32, 3) == 0);
    CHECK(portMenuRowNearest(5000, 218, 16, 32, 3) == 2);
    /* a list of one row, and of none */
    CHECK(portMenuRowNearest(5000, 218, 16, 32, 1) == 0);
    CHECK(portMenuRowNearest(5000, 218, 16, 32, 0) == 0);
    for (rows = 1; rows <= 7; rows++)
    {   /* the list starts 32 higher for each row over three */
        checkNearest(218 - (rows > 3 ? (rows - 3) * 32 : 0), 16, 32, rows);
    }

    /* the settings pages: text 14 tall, 20 apart, closer when a page makes room for its help */
    CHECK(portMenuRowBandTop(53, 14, 20) == 50);    /* it was 52: one above the text and five below */
    CHECK(portMenuRowBandTop(53, 14, 16) == 52);
    CHECK(portMenuRowBandTop(53, 14, 14) == 53);    /* no space between rows: the row's own top */
    CHECK(portMenuRowBandTop(53, 14, 12) == 53);
    for (pitch = 14; pitch <= 32; pitch++)
    {
        int row;

        for (row = 0; row < 13; row++)
        {   /* the bands of a list meet: each ends where the next begins */
            CHECK(portMenuRowBandTop(53 + (row + 1) * pitch, 14, pitch) == portMenuRowBandTop(53 + row * pitch, 14, pitch) + pitch);
        }
        checkNearest(53, 14, pitch, 14);
    }

    if (sFailures)
    {
        printf("test_menu_rows: %d failure(s)\n", sFailures);
        return 1;
    }
    return 0;
}
