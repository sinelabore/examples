/* An example, to be replaced: every client with a valid certificate is let in. Whoever knows a password
 * can then use it from any computer. */
#include "clienthandling.h"

bool acceptClient(const CLIENT_INFO_T *client) {
    (void)client;
    return true;

    /* Only one client:
     *     return strcmp(client->fingerprint, "0123456789abcdef0123456789abcdef01234567") == 0;
     * Only those in the folder trusted:
     *     return false; */
}
