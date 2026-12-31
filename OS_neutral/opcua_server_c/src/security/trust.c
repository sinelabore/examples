#include "trust.h"

#include <stdio.h>
#include <string.h>

#include "certificate.h"
#include "crypto.h"
#include "platform.h"
#include "securitylog.h"

#define REJECTED_MAX 20U        /* files; more unknown clients are refused, but not kept */
#define PATH_SIZE 600U

static char trusted[PATH_SIZE], rejected[PATH_SIZE];

static bool makeFolder(char *path, const char *folder, const char *name) {
    int n = snprintf(path, PATH_SIZE, "%s/%s", folder, name);
    return n > 0 && (uint32_t)n < PATH_SIZE && osMakeFolder(path);
}

bool useTrustList(const char *folder) {
    return makeFolder(trusted, folder, "trusted") && makeFolder(rejected, folder, "rejected");
}

static bool isDer(const char *name) {
    size_t n = strlen(name);
    return n > 4U && strcmp(name + n - 4U, ".der") == 0;
}

static bool holds(const char *folder, const char *name, const uint8_t *certificate, uint32_t n) {
    char path[PATH_SIZE + 260U];
    uint8_t bytes[CERTIFICATE_MAX + 1U];
    (void)snprintf(path, sizeof path, "%s/%s", folder, name);
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    size_t count = fread(bytes, 1U, sizeof bytes, f);
    fclose(f);
    return count == n && memcmp(bytes, certificate, n) == 0;
}

static bool countDer(const char *name, void *count) {
    *(uint32_t *)count += isDer(name) ? 1U : 0U;
    return true;
}

static bool isRoom(void) {
    uint32_t count = 0U;
    return osListFolder(rejected, countDer, &count) && count < REJECTED_MAX;
}

/* true: the certificate is in the folder rejected, from now on or since an earlier attempt. */
static bool keepRejected(const char *name, const char *path, const uint8_t *certificate, uint32_t n) {
    return holds(rejected, name, certificate, n) || (isRoom() && osWriteNew(path, certificate, n, false));
}

void refuseUnknown(const char *uri, const uint8_t *certificate, uint32_t n) {
    char path[PATH_SIZE + 60U], name[FINGERPRINT_SIZE + 4U], print[FINGERPRINT_SIZE];
    if (!fingerprintOf(certificate, n, print)) {
        return;
    }
    (void)snprintf(name, sizeof name, "%s.der", print);
    (void)snprintf(path, sizeof path, "%s/%s", rejected, name);
    onUnknownClient(uri, print, keepRejected(name, path, certificate, n) ? path : NULL, trusted);
}

typedef struct {
    const uint8_t *certificate;
    uint32_t n;
    bool found;
} SEARCH_T;

static bool compare(const char *name, void *context) {
    SEARCH_T *search = context;
    search->found = isDer(name) && holds(trusted, name, search->certificate, search->n);
    return !search->found;
}

bool isTrusted(const uint8_t *certificate, uint32_t n) {
    SEARCH_T search = { certificate, n, false };
    return osListFolder(trusted, compare, &search) && search.found;
}
