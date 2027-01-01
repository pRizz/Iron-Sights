/**
 * The fork's 64-bit audio bank and music sequence table loads, and their
 * oracle (LP64-004). These were in port/src/audio_stubs.c, which upstream
 * 1.1.0 broke up; upstream's bank loader is port/src/audio_bnkf.c (FORK-148,
 * UPS-003).
 *
 * At 64 bits a bank's records outgrow the file's 4-byte pointer slots, so
 * music.c calls portBnkfConvert in place of alBnkfNew and portSeqTableLoad in
 * place of the in-place table copy: both build the records in new memory from
 * the music heap (romconv_bank.c, romconv_seq.c). A 32-bit oracle build
 * (-DGE_LP64_ORACLE=ON) runs alBnkfNew and compares its graph with the
 * converter's.
 */
#include <string.h>
#include <stdint.h>

#include <ultra64.h>
#include <PR/libaudio.h>
#include "port_lp64.h" /* IS_64_BIT */
#if IS_64_BIT || defined(GE_LP64_ORACLE)
#include <stdlib.h>
#include "port_romconv_audio.h" /* the audio bank and sequence table converters */
#include "romdata.h"      /* romdataSeg: the wave table's size */
#include "port_romlayout_audio.h" /* RomSeqTable: the sequence bank header */
#endif
#ifdef GE_LP64_ORACLE
#include "port_lp64_oracle.h"
#endif

#if !IS_64_BIT

#ifdef GE_LP64_ORACLE
void portBnkfOracle(ALBankFile *file, u32 size, u8 *table, const char *name, const char *tblname)
{
    u32 tablesize = 0;
    const u8 *segment = romdataSeg(tblname, &tablesize);
    u8 *pristine = (u8 *) malloc(size);
    u8 *tablecopy = (u8 *) malloc(tablesize == 0 ? 1 : tablesize);

    if (segment != table || pristine == NULL || tablecopy == NULL) {
        portLp64OracleResult(PORT_LP64_AUDIO_BANKS, name, 0, "the oracle could not copy the file and its wave table");
        alBnkfNew(file, table);
    } else {
        memcpy(pristine, file, size);
        memcpy(tablecopy, table, tablesize);
        alBnkfNew(file, table);
        portBankOracle(name, file, table, pristine, size, tablecopy, tablesize);
    }
    free(pristine);
    free(tablecopy);
}

void portSeqOracle(const RareALSeqBankFile *inplace, const u8 *segment, const char *name)
{
    u32 filesize = 0;

    if (romdataSeg(name, &filesize) != segment) {
        portLp64OracleResult(PORT_LP64_MUSIC, name, 0, "the sequence bank is not its ROM segment");
        return;
    }
    portSeqTableOracle(inplace, segment, filesize);
}
#endif

#else /* IS_64_BIT */

extern void sysFatalError(const char *format, ...);
extern void portConLogf(const char *fmt, ...);

ALBankFile *portBnkfConvert(ALHeap *heap, ALBankFile *file, u32 size, u8 *table, const char *name,
        const char *tblname)
{
    u32 tablesize = 0;
    const u8 *segment = romdataSeg(tblname, &tablesize);
    u32 needed;
    ALBankFile *converted = NULL;

    if (segment != table) {
        sysFatalError("The audio bank %s's wave table is not the ROM segment %s", name, tblname);
    }
    needed = portBankConvertedSize((const u8 *) file, size, tablesize, name);
    if (needed != 0) {
        converted = portBankConvert((u8 *) file, size, table, tablesize, (u8 *) alHeapAlloc(heap, 1, (s32) needed),
                needed, name);
    }
    if (converted == NULL) {
        sysFatalError("Cannot convert the audio bank %s", name);
    }
    portConLogf("ge: lp64: audio bank %s: %u bytes of run-time records\n", name, needed);
    return converted;
}

RareALSeqBankFile *portSeqTableLoad(ALHeap *heap, const u8 *segment, const char *name)
{
    u32 filesize = 0;
    u32 size;
    RareALSeqBankFile *table;

    if (romdataSeg(name, &filesize) != segment) {
        sysFatalError("The music sequence bank is not the ROM segment %s", name);
    }
    if (filesize < sizeof(RomSeqTable)) {
        sysFatalError("The music sequence bank %s is %u bytes, shorter than its header", name, filesize);
    }
    size = portSeqTableSize(segment);
    table = (RareALSeqBankFile *) alHeapAlloc(heap, 1, (s32) size);
    if (table == NULL || !portSeqTableConvert(segment, filesize, table, size)) {
        sysFatalError("Cannot convert the music sequence table %s", name);
    }
    portConLogf("ge: lp64: music sequence table %s: %u sequences, %u bytes\n", name, (u32) table->seqCount, size);
    return table;
}

#endif /* IS_64_BIT */
