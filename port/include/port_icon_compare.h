/* Whether two captures of one weapon icon are the same picture (FORK-019).
 * The icon stage and the worker (port/fast3d/weapon_cache.cpp) draw each icon
 * twice on black and twice on white, and refuse one whose repeat differs: a
 * texture that arrived late, or something that moved. Apple's OpenGL ES, drawn
 * through Metal, draws a pixel or two of the 2048x1536 capture differently from
 * one frame to the next: in the Apple TV simulator three to six of 9.4 million
 * values differed, most by a step or two of 255 and once by 36, and that failed
 * the whole stage. So the differences are added up: a total under about one
 * pixel turned from black to white is the same picture, and cannot be seen in
 * the icon, which is a quarter of the capture's size. A late texture or a moved
 * weapon changes thousands of values. Plain C, no SDL. */
#ifndef PORT_ICON_COMPARE_H
#define PORT_ICON_COMPARE_H

#include <stddef.h>

#define PORT_ICON_DIFFER_TOTAL 1024 /* steps of 255, over every colour value */

typedef struct PortIconDifference
{
    size_t values; /* how many colour values differ */
    size_t total;  /* the differences added up, in steps of 255 */
    int most;      /* the largest difference */
} PortIconDifference;

static inline PortIconDifference portIconCompare(const unsigned char *a, const unsigned char *b, size_t size)
{
    PortIconDifference d = { 0, 0, 0 };
    size_t i;

    for (i = 0; i < size; i++)
    {
        const int step = a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];

        d.values += step != 0;
        d.total += (size_t)step;
        d.most = step > d.most ? step : d.most;
    }
    return d;
}

static inline int portIconSamePicture(PortIconDifference d)
{
    return d.total <= PORT_ICON_DIFFER_TOTAL;
}

#endif
