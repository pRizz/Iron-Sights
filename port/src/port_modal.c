#include "port_modal.h"
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
static volatile LONG modalDepth;
void portModalBegin(void) { InterlockedIncrement(&modalDepth); }
void portModalEnd(void) { InterlockedDecrement(&modalDepth); }
int portModalActive(void) { return InterlockedCompareExchange(&modalDepth,0,0)>0; }

#define SLOW_STEPS 8 /* at once: a few nested ones on the main and the render thread */
typedef struct SlowStep {
    const char *what; /* NULL: free */
    DWORD began;
    DWORD limit;
} SlowStep;
static SRWLOCK slowLock = SRWLOCK_INIT;
static SlowStep slowSteps[SLOW_STEPS];
static unsigned int slowEvents;

int portSlowStepBegin(const char *what, unsigned int seconds)
{
    int step = -1;

    if (what == NULL) return -1;
    AcquireSRWLockExclusive(&slowLock);
    slowEvents++;
    for (int i = 0; i < SLOW_STEPS && step < 0; i++) {
        if (slowSteps[i].what != NULL) continue;
        slowSteps[i].what = what;
        slowSteps[i].began = GetTickCount();
        slowSteps[i].limit = seconds * 1000;
        step = i;
    }
    ReleaseSRWLockExclusive(&slowLock);
    return step;
}

void portSlowStepEnd(int step)
{
    if (step < 0 || step >= SLOW_STEPS) return;
    AcquireSRWLockExclusive(&slowLock);
    slowEvents++;
    slowSteps[step].what = NULL;
    ReleaseSRWLockExclusive(&slowLock);
}

int portSlowStepProgress(const char **what)
{
    static unsigned int seen; /* the watchdog's thread alone calls this */
    const DWORD now = GetTickCount();
    int progress;

    *what = NULL;
    AcquireSRWLockExclusive(&slowLock);
    progress = slowEvents != seen;
    seen = slowEvents;
    for (int i = 0; i < SLOW_STEPS; i++) {
        if (slowSteps[i].what != NULL && now - slowSteps[i].began < slowSteps[i].limit) *what = slowSteps[i].what;
    }
    ReleaseSRWLockExclusive(&slowLock);
    return progress || *what != NULL;
}

void portSlowStepOverdue(char *text, unsigned int size)
{
    const DWORD now = GetTickCount();

    text[0] = '\0';
    AcquireSRWLockExclusive(&slowLock);
    for (int i = 0; i < SLOW_STEPS; i++) {
        const SlowStep *step = &slowSteps[i];
        if (step->what == NULL || now - step->began < step->limit) continue;
        snprintf(text, size, "%s, %lu s of %lu", step->what, (unsigned long)((now - step->began) / 1000),
                 (unsigned long)(step->limit / 1000));
    }
    ReleaseSRWLockExclusive(&slowLock);
}
#else
void portModalBegin(void) {}
void portModalEnd(void) {}
int portModalActive(void) { return 0; }
#endif
