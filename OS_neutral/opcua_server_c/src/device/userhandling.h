/*
 * The users: who may log in, and who may write. To adapt the server, replace userhandling.c by the
 * user administration of your device, for example the one behind its display; nothing else.
 */
#ifndef USERHANDLING_H
#define USERHANDLING_H

#include <stdbool.h>
#include <stdint.h>

#define NOBODY 0U

/* Called when a client logs in. Returns the number of the user, which stays the same for this user,
 * or NOBODY if the name is unknown or the password wrong; clients get the same answer for both.
 * Name and password are UTF-8, as long as the lengths say, without a 0 at the end. name is NULL for a
 * client that does not log in: NOBODY refuses it, the number of a user lets it in as this one.
 *
 * It must not wait. The server limits the number of wrong attempts. */
uint32_t findUser(const uint8_t *name, uint32_t nameLength, const uint8_t *password, uint32_t passwordLength);

/* Called before a value is written, so a right taken away counts at once. Everybody who is logged in
 * may read. */
bool mayWrite(uint32_t user);

#endif
