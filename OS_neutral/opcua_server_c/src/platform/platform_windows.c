/* Windows 10 and later. Links ws2_32, bcrypt and advapi32. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <sddl.h>

#include <stdio.h>
#include <string.h>

#include "platform.h"

#define WAIT_MAX 16U            /* sockets in one osWait() */
/* The rights for a folder or a file of our own, instead of those of the folder above: all for its
 * owner, the system and the administrators, none for others. */
#define PRIVATE_FOLDER "D:P(A;OICI;FA;;;OW)(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)"
#define PRIVATE_FILE "D:P(A;;FA;;;OW)(A;;FA;;;SY)(A;;FA;;;BA)"

static volatile LONG stop;

/* Ctrl-C, Ctrl-Break or the window is closed. Windows calls this in a thread of its own. */
static BOOL WINAPI onConsole(DWORD event) {
    (void)event;
    InterlockedExchange(&stop, 1);
    return TRUE;
}

bool osStart(void) {
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0 && SetConsoleCtrlHandler(onConsole, TRUE);
}

bool osStopped(void) {
    return stop != 0;
}

uint32_t osTicks(void) {
    return (uint32_t)GetTickCount64();
}

uint64_t osUtcTime(void) {
    FILETIME t;                 /* counts as OPC UA does */
    GetSystemTimePreciseAsFileTime(&t);
    return ((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime;
}

bool osUtcFields(time_t t, struct tm *utc) {
    return gmtime_s(utc, &t) == 0;
}

bool osRandom(uint8_t *bytes, uint32_t n) {
    return BCRYPT_SUCCESS(BCryptGenRandom(NULL, bytes, n, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
}

bool osHostName(char *name, size_t size) {
    bool ok = gethostname(name, (int)size) == 0;
    name[size - 1U] = '\0';
    return ok && name[0] != '\0';
}

bool osSameText(const char *a, const char *b, size_t n) {
    return _strnicmp(a, b, n) == 0;
}

/* ------------------------------------------------------------ files */

static bool takeRights(SECURITY_ATTRIBUTES *rights, const char *text) {
    rights->nLength = sizeof *rights;
    rights->bInheritHandle = FALSE;
    rights->lpSecurityDescriptor = NULL;
    return ConvertStringSecurityDescriptorToSecurityDescriptorA(text, SDDL_REVISION_1, &rights->lpSecurityDescriptor, NULL);
}

bool osExists(const char *path) {
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
        return true;
    }
    DWORD error = GetLastError();
    return error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND;
}

bool osMakeFolder(const char *path) {
    SECURITY_ATTRIBUTES rights;
    if (!takeRights(&rights, PRIVATE_FOLDER)) {
        return false;
    }
    bool ok = CreateDirectoryA(path, &rights) || GetLastError() == ERROR_ALREADY_EXISTS;
    LocalFree(rights.lpSecurityDescriptor);
    return ok;
}

bool osWriteNew(const char *path, const uint8_t *bytes, size_t n, bool secret) {
    SECURITY_ATTRIBUTES rights;
    if (secret && !takeRights(&rights, PRIVATE_FILE)) {
        return false;
    }
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, secret ? &rights : NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (secret) {
        LocalFree(rights.lpSecurityDescriptor);
    }
    if (f == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(f, bytes, (DWORD)n, &written, NULL) && written == n && FlushFileBuffers(f);
    ok = CloseHandle(f) && ok;
    if (!ok) {
        DeleteFileA(path);
    }
    return ok;
}

void osDelete(const char *path) {
    DeleteFileA(path);
}

/* The command prompt takes a / for the start of an option. */
static void printPath(const char *path) {
    for (; *path != '\0'; path++) {
        putchar(*path == '/' ? '\\' : *path);
    }
}

void osPrintMove(const char *file, const char *folder) {
    printf("move \"");
    printPath(file);
    printf("\" \"");
    printPath(folder);
    printf("\\\"\n");
}

bool osListFolder(const char *path, bool (*visit)(const char *name, void *context), void *context) {
    char pattern[MAX_PATH * 4];
    WIN32_FIND_DATAA entry;
    int n = snprintf(pattern, sizeof pattern, "%s/*", path);
    if (n < 0 || (size_t)n >= sizeof pattern) {
        return false;
    }
    HANDLE d = FindFirstFileA(pattern, &entry);
    if (d == INVALID_HANDLE_VALUE) {
        return false;
    }
    while (visit(entry.cFileName, context) && FindNextFileA(d, &entry)) {
    }
    FindClose(d);
    return true;
}

/* ------------------------------------------------------------ sockets */

bool osReadAddress(const char *text, uint32_t *address) {
    struct in_addr a;
    if (inet_pton(AF_INET, text, &a) != 1) {
        return false;
    }
    *address = ntohl(a.s_addr);
    return true;
}

void osPrintAddress(uint32_t address, char text[ADDRESS_SIZE]) {
    struct in_addr a;
    a.s_addr = htonl(address);
    text[0] = '\0';
    inet_ntop(AF_INET, &a, text, ADDRESS_SIZE);
}

static bool setNonBlocking(SOCKET s) {
    u_long yes = 1;
    return ioctlsocket(s, FIONBIO, &yes) == 0;
}

SOCKET_T osListen(uint32_t address, uint16_t port) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    BOOL yes = TRUE;
    struct sockaddr_in here;
    memset(&here, 0, sizeof here);
    here.sin_family = AF_INET;
    here.sin_port = htons(port);
    here.sin_addr.s_addr = htonl(address);
    /* not SO_REUSEADDR: on Windows it would let another program take the port over */
    if (s == INVALID_SOCKET || setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&yes, sizeof yes) != 0
            || bind(s, (struct sockaddr *)&here, sizeof here) != 0 || listen(s, 4) != 0
            || !setNonBlocking(s)) {
        int error = WSAGetLastError();
        fprintf(stderr, "cannot listen: %s (Windows error %d)\n",
                error == WSAEADDRINUSE || error == WSAEACCES ? "the port is in use or not allowed"
                : error == WSAEADDRNOTAVAIL ? "this computer does not have the address" : "no socket", error);
        if (s != INVALID_SOCKET) {
            closesocket(s);
        }
        return NO_SOCKET;
    }
    return (SOCKET_T)s;
}

SOCKET_T osAccept(SOCKET_T listener) {
    SOCKET s = accept((SOCKET)listener, NULL, NULL);
    if (s != INVALID_SOCKET && !setNonBlocking(s)) {
        closesocket(s);
        s = INVALID_SOCKET;
    }
    return s != INVALID_SOCKET ? (SOCKET_T)s : NO_SOCKET;
}

bool osOwnAddress(SOCKET_T s, uint32_t *address) {
    struct sockaddr_in here;
    int size = sizeof here;
    if (getsockname((SOCKET)s, (struct sockaddr *)&here, &size) != 0) {
        return false;
    }
    *address = ntohl(here.sin_addr.s_addr);
    return true;
}

void osWait(const SOCKET_T *sockets, bool *ready, size_t n, int milliseconds) {
    WSAPOLLFD p[WAIT_MAX];
    size_t from[WAIT_MAX];
    ULONG used = 0;
    for (size_t i = 0U; i < n; i++) {
        ready[i] = false;
        if (sockets[i] != NO_SOCKET && used < WAIT_MAX) {
            p[used].fd = (SOCKET)sockets[i];
            p[used].events = POLLRDNORM;
            p[used].revents = 0;
            from[used] = i;
            used++;
        }
    }
    if (used == 0) {            /* WSAPoll() refuses an empty list */
        Sleep((DWORD)milliseconds);
        return;
    }
    if (WSAPoll(p, used, milliseconds) > 0) {
        for (ULONG i = 0; i < used; i++) {
            ready[from[i]] = p[i].revents != 0;
        }
    }
}

int osReceive(SOCKET_T s, uint8_t *bytes, size_t n) {
    int count = recv((SOCKET)s, (char *)bytes, (int)n, 0);
    if (count >= 0) {
        return count;
    }
    return WSAGetLastError() == WSAEWOULDBLOCK ? NOTHING_YET : 0;
}

int osSend(SOCKET_T s, const uint8_t *bytes, size_t n) {
    int count = send((SOCKET)s, (const char *)bytes, (int)n, 0);
    return count > 0 ? count : 0;
}

void osShutdown(SOCKET_T s, bool reading) {
    shutdown((SOCKET)s, reading ? SD_BOTH : SD_SEND);
}

void osClose(SOCKET_T s) {
    closesocket((SOCKET)s);
}
