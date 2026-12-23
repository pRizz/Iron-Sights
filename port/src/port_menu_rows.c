/* Menu rows: the cursor picks the nearest row (FORK-140). See
 * port_menu_rows.h. */
#include "port_menu_rows.h"

int portMenuRowBandTop(int row_top, int row_height, int pitch)
{
    const int space = pitch - row_height;

    return (space > 0) ? row_top - space / 2 : row_top;
}

int portMenuRowNearest(int cy, int first_top, int row_height, int pitch, int rows)
{
    int picked = 0;
    int row;

    for (row = 1; row < rows; row++)
    {
        if (portMenuRowBandTop(first_top + row * pitch, row_height, pitch) <= cy)
        {
            picked = row;
        }
    }
    return picked;
}
