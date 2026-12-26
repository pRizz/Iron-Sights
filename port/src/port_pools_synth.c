/* The synthesizer's parameter pool's peak (LP64-006 Task 11; port_pools.h).
 * synthesizer.c builds a free list of update records at boot (alSynNew) and
 * takes and returns them as sounds start, change and stop; a record leaves the
 * list only in __allocParam and comes back only in __freeParam (env.c frees
 * each update it applies). When the list is empty __allocParam returns NULL
 * and the update is dropped. The records in use are counted here and told to
 * portPoolUse in bytes, so the pool's peak prints with the others. Each
 * take is one table search (port_pools.c, by pointer), several times a frame
 * while sound plays. */
#include "port_pools.h"

static u32 s_ParamRecords, s_ParamBytes, s_ParamsInUse;

void portPoolSynthParams(u32 records, u32 recordBytes)
{
    s_ParamRecords = records;
    s_ParamBytes = recordBytes;
    s_ParamsInUse = 0;
}

void portPoolSynthParamTake(void)
{
    s_ParamsInUse++;
    portPoolUse("synthesizer parameters", s_ParamsInUse * s_ParamBytes, s_ParamRecords * s_ParamBytes);
}

void portPoolSynthParamRefused(void)
{
    portPoolExhausted("synthesizer parameters", s_ParamBytes);
}

void portPoolSynthParamGive(void)
{
    if (s_ParamsInUse > 0)
    {
        s_ParamsInUse--;
    }
}
