/* Windows transport: RFCOMM through Winsock (AF_BTH). Needs no driver and no signing certificate.
 * NOT COMPILED OR RUN: this build machine has no Windows toolchain. */
#ifndef SONY_WINDOWS_H
#define SONY_WINDOWS_H

#include <stddef.h>
#include <stdint.h>
#include "sony/sony_link.h"

/* Connect to the device (mac: 6 bytes, most significant first) by service UUID (16 bytes, big endian).
 * Windows performs the SDP lookup itself when the port is 0. Returns 0 or -1 (WSAGetLastError). */
int sony_windows_connect(const uint8_t mac[6], const uint8_t uuid[16], uint32_t timeout_ms, sony_transport *tp);

#endif
