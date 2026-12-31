/*
 * All that the server needs from the operating system: clocks, random numbers, files, sockets.
 * platform_posix.c is for macOS and Linux, platform_windows.c for Windows. For another system,
 * write a file of your own with these functions.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/* ------------------------------------------------------------ the process and the computer */

bool osStart(void);             /* before all others; from then on Ctrl-C only makes osStopped() true */
bool osStopped(void);
uint32_t osTicks(void);         /* milliseconds, never set back; begins again at 0 after 49 days */
uint64_t osUtcTime(void);       /* steps of 100 ns since 1601-01-01 */
bool osUtcFields(time_t t, struct tm *utc);
bool osRandom(uint8_t *bytes, uint32_t n);              /* that nobody can guess; at most 256 */
bool osHostName(char *name, size_t size);
bool osSameText(const char *a, const char *b, size_t n);        /* n characters; A is the same as a */

/* ------------------------------------------------------------ files */

/* There is a file or folder of this name, or nobody can tell. */
bool osExists(const char *path);

/* true: the folder is there now. A new one is only for the user who runs the server. */
bool osMakeFolder(const char *path);

/* A new file with all of the bytes on the disk, or none; an existing one is never replaced. A
 * secret one can only be read by the user who runs the server. */
bool osWriteNew(const char *path, const uint8_t *bytes, size_t n, bool secret);
void osDelete(const char *path);
void osPrintMove(const char *file, const char *folder);         /* the command that moves the file there */

/* Calls visit() for each name in the folder until it returns false. false: the folder cannot be read. */
bool osListFolder(const char *path, bool (*visit)(const char *name, void *context), void *context);

/* ------------------------------------------------------------ sockets: TCP over IPv4, none of them waits */

typedef intptr_t SOCKET_T;
#define NO_SOCKET ((SOCKET_T)-1)
#define NOTHING_YET (-1)        /* from osReceive() */
#define ADDRESS_SIZE 16U        /* 255.255.255.255 */

/* An address is a number: 127.0.0.1 is 0x7F000001. */
bool osReadAddress(const char *text, uint32_t *address);
void osPrintAddress(uint32_t address, char text[ADDRESS_SIZE]);

SOCKET_T osListen(uint32_t address, uint16_t port);     /* NO_SOCKET: it has printed why not */
SOCKET_T osAccept(SOCKET_T listener);                   /* NO_SOCKET: nobody there any more */
bool osOwnAddress(SOCKET_T s, uint32_t *address);       /* the one the client has reached */

/* Waits until one of them has something to read or is closed, at most this long. NO_SOCKET is skipped. */
void osWait(const SOCKET_T *sockets, bool *ready, size_t n, int milliseconds);

int osReceive(SOCKET_T s, uint8_t *bytes, size_t n);    /* how many; 0: closed or broken; or NOTHING_YET */
int osSend(SOCKET_T s, const uint8_t *bytes, size_t n); /* how many; 0: none, the client is gone or does not read */
void osShutdown(SOCKET_T s, bool reading);              /* no more sending; reading: and no more reading */
void osClose(SOCKET_T s);

#endif
