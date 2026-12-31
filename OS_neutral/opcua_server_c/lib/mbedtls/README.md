# Mbed TLS 4.1.2

Part of https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-4.1.2 (`mbedtls-4.1.2.tar.bz2`,
SHA-256 392215e5e4846df04e2f4c4516079303bd73edde837d8f3e68fb4d4d7ddf0126), unmodified, under
Apache-2.0 or GPL-2.0-or-later, see `LICENSE`. Of the release only what writes and reads
certificates was copied: no TLS, no tests, no programs.

Ours are `server_crypto_config.h` and `server_x509_config.h`, which switch on what the server needs, and
this file. The branch 4.1 is maintained until March 2029. To update, copy the same folders of
the new release and look for security fixes in its `ChangeLog`.
