/* The journal of a Mac app's install: its lines, written and read
 * (port_update_bundle_plan.h, FORK-095 UPD-006). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <sys/stat.h>
#endif

#include "port_update_bundle_plan.h"

#ifdef _WIN32

unsigned long long portUpdateIdOf(const char *path)
{
    (void) path;
    return 0;
}

#else

unsigned long long portUpdateIdOf(const char *path)
{
    struct stat st;

    return lstat(path, &st) == 0 ? (unsigned long long) st.st_ino : 0;
}

int portUpdatePlanPlace(struct PortUpdatePlan *plan, const struct PortUpdatePaths *paths, const char *tag,
                        const char *name)
{
    return portUpdateJoin(plan->dir, sizeof(plan->dir), paths->dir, tag) &&
           portUpdateJoin(plan->previous, sizeof(plan->previous), plan->dir, "/previous") &&
           snprintf(plan->staged, sizeof(plan->staged), "%s/staged/%s", plan->dir, name) <
               (int) sizeof(plan->staged) &&
           portUpdatePathSafe(plan->staged + strlen(paths->dir));
}

/* 1 when the journal has KEY's number. A 0 has to be written out: it says that
 * nothing was there, which a line that cannot be read does not. */
static int readId(const char *text, const char *key, unsigned long long *id)
{
    char value[32];

    *id = 0;
    if (!portUpdateKeyValue(text, key, value, sizeof(value))) {
        return 0;
    }
    *id = strtoull(value, NULL, 10);
    return *id != 0 || strcmp(value, "0") == 0;
}

int portUpdatePlanRead(const struct PortUpdatePaths *paths, struct PortUpdatePlan *plan)
{
    static const char end[] = "\ninstalled\n";
    char tag[64], number[32], staged[PORT_UPDATE_PATH];
    const char *name;
    size_t size;
    char *text = portUpdateReadFile(paths->journal, 1u << 20, &size);

    memset(plan, 0, sizeof(*plan));
    if (text == NULL) {
        return 0;
    }
    plan->build = portUpdateKeyValue(text, "build", number, sizeof(number)) ? strtol(number, NULL, 10) : 0;
    plan->tagged = portUpdateKeyValue(text, "tag", tag, sizeof(tag)) && portUpdateTagValid(tag) &&
                   portUpdatePlanPlace(plan, paths, tag, "x");
    plan->whole = plan->tagged && strstr(text, "\nplanned\n") != NULL &&
                  portUpdateKeyValue(text, "app", plan->app, sizeof(plan->app)) &&
                  portUpdateKeyValue(text, "staged", staged, sizeof(staged)) &&
                  (name = strrchr(staged, '/')) != NULL && portUpdatePlanPlace(plan, paths, tag, name + 1) &&
                  readId(text, "old_id", &plan->oldId) && readId(text, "new_id", &plan->newId) &&
                  plan->newId != 0;
    plan->installed = plan->whole && size >= sizeof(end) - 1 && strcmp(text + size - (sizeof(end) - 1), end) == 0;
    /* Whatever follows "installed", a line cut short too, was a rollback's. */
    plan->rollingBack = plan->whole && !plan->installed && strstr(text, end) != NULL;
    free(text);
    return 1;
}

/* 1 when the journal's line KEY gives back VALUE. */
static int readsBack(const char *text, const char *key, const char *value)
{
    char read[PORT_UPDATE_PATH];

    return portUpdateKeyValue(text, key, read, sizeof(read)) && strcmp(read, value) == 0;
}

/* 1 when the journal, as it is on the disk, says what PLAN does. A path with a
 * line break in it, or a blank at its end, does not come back as it was. */
static int planReadsBack(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan)
{
    struct PortUpdatePlan back;
    size_t size;
    char *text = portUpdateReadFile(paths->journal, 1u << 20, &size);
    const int same = text != NULL && readsBack(text, "app", plan->app) && readsBack(text, "staged", plan->staged) &&
                     readsBack(text, "previous", plan->previous);

    free(text);
    return same && portUpdatePlanRead(paths, &back) && back.whole && back.build == plan->build &&
           strcmp(back.staged, plan->staged) == 0 && strcmp(back.previous, plan->previous) == 0 &&
           back.oldId == plan->oldId && back.newId == plan->newId;
}

int portUpdatePlanWrite(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, const char *tag)
{
    char header[PORT_UPDATE_PATH * 3 + 256];
    const int n = snprintf(header, sizeof(header),
                           "tag=%s\nbuild=%ld\napp=%s\nstaged=%s\nprevious=%s\nold_id=%llu\nnew_id=%llu\nplanned", tag,
                           plan->build, plan->app, plan->staged, plan->previous, plan->oldId, plan->newId);

    portUpdateRemove(paths->attempts);  /* an earlier install's count */
    return n > 0 && (size_t) n < sizeof(header) && portUpdateMakeParents(paths->journal) &&
           portUpdateJournalOpen(paths->journal, header) && planReadsBack(paths, plan);
}

int portUpdatePlanAdd(const struct PortUpdatePaths *paths, const char *word, const char *path)
{
    const int written = portUpdateJournalReopen(paths->journal) && portUpdateJournalLine(word, path);

    return portUpdateJournalClose() && written;
}

int portUpdatePlanEnd(const struct PortUpdatePaths *paths)
{
    portUpdateRemove(paths->attempts);
    return portUpdateRemove(paths->journal);
}

#endif
