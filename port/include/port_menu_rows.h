/* Menu rows: the cursor picks the nearest row (FORK-140). The Options screen
 * and the settings pages give each row a band of the list's height to be
 * pointed at. A band used to start at its row's top, so the empty space
 * under a row was all that row's and none of the space above it was: a cursor
 * a little above a row's text picked the row before. A band now takes half
 * of the space above its row and half of the space below, as the original
 * game's own mode screen has its three rows (243 and 275 between rows at 220,
 * 252 and 284).
 *
 * Plain C types only. */
#ifndef PORT_MENU_ROWS_H
#define PORT_MENU_ROWS_H

/* The top of a row's band. row_top is where what the row draws begins,
 * row_height how tall that is and pitch the distance from one row to the
 * next: the band starts half of the space between two rows above row_top and
 * is pitch tall, so the bands of a list meet with none of it left over. Rows
 * with no space between them keep row_top. Pure. */
int portMenuRowBandTop(int row_top, int row_height, int pitch);

/* The row of a list whose band holds cy: the row nearest to it. first_top is
 * the first row's row_top. Above the first row is still the first and below
 * the last still the last, as the original game's menus have it. 0 for a
 * list with no rows. Pure. */
int portMenuRowNearest(int cy, int first_top, int row_height, int pitch, int rows);

#endif
