/* An example, to be replaced: every event is a line on the console. */
#include "securitylog.h"
#include "platform.h"

#include <stdio.h>
#include <time.h>

#define NAME_SHOWN 64U

static const char *const names[SECURITY_EVENT_COUNT] = {
    [LOGIN_ACCEPTED] = "login accepted",
    [LOGIN_WRONG] = "login refused: wrong name or password",
    [LOGIN_UNREADABLE] = "login refused: password not encrypted for this session",
    [LOGIN_CLEAR_TEXT] = "login refused: password in clear text or another encryption",
    [LOGIN_LOCKED] = "login refused: too many wrong ones",
    [LOGIN_MISSING] = "login refused: no name and password",
    [SESSION_REFUSED] = "login refused: session of another user or connection",
    [SESSION_ENDED] = "session ended",
    [WRITE_REFUSED] = "write refused",
    [CLIENT_ACCEPTED] = "connection accepted: valid certificate, not in the folder trusted",
    [CLIENT_REFUSED] = "connection refused: certificate not trusted or not valid",
    [MESSAGE_REFUSED] = "connection closed: message not encrypted or signed correctly",
};

/* Only what can be printed: a line break in a name must not forge a line of the log. */
static void printName(const uint8_t *name, uint32_t n) {
    printf(", name \"");
    for (uint32_t i = 0U; i < n && i < NAME_SHOWN; i++) {
        if (name[i] < 0x20U || name[i] >= 0x7FU || name[i] == '"' || name[i] == '\\') {
            printf("\\x%02X", (unsigned)name[i]);
        } else {
            putchar(name[i]);
        }
    }
    printf(n > NAME_SHOWN ? "...\"" : "\"");
}

void onUnknownClient(const char *uri, const char *fingerprint, const char *file, const char *trusted) {
    printf("unknown client %s, fingerprint %s\n", uri, fingerprint);
    if (file != NULL) {
        printf("  to trust it: ");
        osPrintMove(file, trusted);
    } else {
        printf("  its certificate could not be kept: the folder rejected is full or cannot be written\n");
    }
    fflush(stdout);
}

void onSecurityEvent(const SECURITY_RECORD_T *r) {
    char when[32] = "";
    time_t now = time(NULL);
    struct tm utc;
    if (osUtcFields(now, &utc)) {
        (void)strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", &utc);
    }
    printf("security %s %s, session %u, user %u", when, names[r->event], (unsigned)r->session, (unsigned)r->user);
    if (r->name != NULL) {
        printName(r->name, r->nameLength);
    }
    if (r->event == WRITE_REFUSED) {
        printf(", node %u", (unsigned)r->node);
    }
    printf("\n");
    fflush(stdout);
}
