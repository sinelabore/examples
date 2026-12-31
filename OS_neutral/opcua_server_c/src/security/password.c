#include <string.h>

#include "connection.h"
#include "crypto.h"

bool decryptSecret(const uint8_t *bytes, uint32_t n, SECRET_T *out) {
    out->length = 0U;
    if (n != ownKey()->size || n > SECRET_MAX) {        /* a password needs only one block */
        return false;
    }
    memcpy(out->bytes, bytes, n);
    out->length = decryptBlocks(ownKey(), out->bytes, n);
    return out->length != 0U;
}
