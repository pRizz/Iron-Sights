/* What the weapon icon progress screen shows (FORK-019); see
 * port/include/port_icon_progress.h. */
#include <stdio.h>

#include "port_icon_progress.h"

void portIconProgressBegin(PortIconProgress *p, int total)
{
    p->visible = 1;
    p->completed = 0;
    p->total = total > 0 ? total : 0;
}

void portIconProgressStep(PortIconProgress *p, int completed)
{
    if (!p->visible)
    {
        return;
    }
    if (completed < 0)
    {
        completed = 0;
    }
    p->completed = completed > p->total ? p->total : completed;
}

void portIconProgressEnd(PortIconProgress *p)
{
    p->visible = 0;
}

int portIconProgressLabel(const PortIconProgress *p, char *out, size_t size)
{
    if (size == 0)
    {
        return p->visible;
    }
    if (!p->visible)
    {
        out[0] = '\0';
        return 0;
    }
    snprintf(out, size, "Preparing weapon icons %d/%d", p->completed, p->total);
    return 1;
}

float portIconProgressFraction(const PortIconProgress *p)
{
    if (p->total < 1)
    {
        return 0.0f;
    }
    return (float) p->completed / (float) p->total;
}

int portIconProgressShows(const PortIconProgress *p, int stage_busy)
{
    return p->visible && stage_busy;
}
