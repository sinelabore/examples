/*
 * An example with two users, to be replaced: names and passwords are in clear text in the program,
 * and the same in every device. A real one lets the operator set them, and keeps only a salted hash
 * of each password, made with a function meant for it (Argon2, scrypt or PBKDF2).
 */
#include "userhandling.h"

#include <stddef.h>
#include <string.h>

typedef struct {
    const char *name;           /* NULL: whoever does not log in */
    const char *password;
    bool mayWrite;
} USER_T;

/* The number of a user is the place in this table, from 1. */
static const USER_T users[] = {
    { "MyReader", "read-only", false },
    { "MyEngineer", "all-rights", true },
    /* { NULL, NULL, false },       with this line everybody may read, without a password */
};
#define USER_COUNT (sizeof users / sizeof users[0])

static bool isSame(const char *text, const uint8_t *bytes, uint32_t n) {
    return strlen(text) == n && memcmp(text, bytes, n) == 0;
}

uint32_t findUser(const uint8_t *name, uint32_t nameLength, const uint8_t *password, uint32_t passwordLength) {
    for (uint32_t i = 0U; i < USER_COUNT; i++) {
        const USER_T *u = &users[i];
        if (name == NULL ? u->name == NULL
                : u->name != NULL && isSame(u->name, name, nameLength) && isSame(u->password, password, passwordLength)) {
            return i + 1U;
        }
    }
    return NOBODY;
}

bool mayWrite(uint32_t user) {
    return user != NOBODY && user <= USER_COUNT && users[user - 1U].mayWrite;
}
