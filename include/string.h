#if (defined(__cplusplus) || defined(GE_NET_HOSTED))
/* PC port, C++ TUs only (fast3d): this repo-local header shadows the
 * toolchain's <string.h> via -I include; defer to the real one, as with
 * stddef.h/stdlib.h. libstdc++'s <cstring> needs the full hosted set
 * (memchr/memcmp/...), and the prototypes below clash with mingw's
 * wchar.h/io.h declarations. C TUs keep the minimal stub: the hosted header
 * drags in strings.h, whose size_t bcopy/bzero/bcmp conflict with the int
 * prototypes in PR/os.h.
 * GE_NET_HOSTED (netplay TUs, netenet.h): those C TUs pull the Windows
 * socket headers, whose intrin.h declares the standard memset/strlen and
 * clashes with the stub the same way - they defer too. */
#include_next <string.h>
#else

#ifndef _STRING_H_
#define _STRING_H_
#include <PR/ultratypes.h>

extern void *memcpy(void *, const void *, size_t);
extern unsigned char *strchr(const unsigned char *, int);
/* PC: the C library's own signature, which MinGW's <intrin.h> (pulled in by
 * SDL 3.4's SDL_assert.h) also declares; the unsigned one conflicted with it */
extern size_t strlen(const char *);
/* PC: the rest of the C library's string functions the C TUs call. Undeclared
 * they were implicit int functions on x86-64: a pointer result lost its upper
 * half and a size_t result/argument went through a 32-bit int (-w hid it).
 * strcpy/strncpy/strcat/strcmp/strncmp are Rare's (src/str.c, src/str.h) with
 * the same signatures. */
extern void *memset(void *, int, size_t);
extern void *memmove(void *, const void *, size_t);
extern int memcmp(const void *, const void *, size_t);
extern void *memchr(const void *, int, size_t);
extern char *strcpy(char *, const char *);
extern char *strncpy(char *, const char *, size_t);
extern char *strcat(char *, const char *);
extern int strcmp(const char *, const char *);
extern int strncmp(const char *, const char *, size_t);
extern char *strstr(const char *, const char *);
extern size_t strspn(const char *, const char *);
extern size_t strcspn(const char *, const char *);
extern char *strerror(int);

#ifndef TARGET_N64
/* PC port: hosted C library functions the port's C code calls. Without a
 * prototype their pointer results would be implicit ints (LP64-002). */
extern void *memset(void *, int, size_t);
extern void *memmove(void *, const void *, size_t);
extern void *memchr(const void *, int, size_t);
extern char *strrchr(const char *, int);
#if defined(__LP64__) || defined(_WIN64)
/* at 64 bits only (port_textures.c): its prototype changes the 32-bit program (FORK-148, UPS-003) */
extern char *strpbrk(const char *, const char *);
#endif
extern char *strstr(const char *, const char *);
extern char *strtok(char *, const char *);
extern char *strerror(int);
extern int memcmp(const void *, const void *, size_t);
extern size_t strspn(const char *, const char *);
extern size_t strcspn(const char *, const char *);
/* Prototyped through other headers in the Linux trees; the MinGW x64 gate
 * tree reaches these calls without one (WIN64-001). */
extern int strcmp(const char *, const char *);
#ifdef _WIN32
extern int _stricmp(const char *, const char *); /* the C runtime's, for main.c */
#endif
#endif

#endif
#endif
