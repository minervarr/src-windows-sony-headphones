#include "sony/sony_windows.h"
#include <winsock2.h>
#include <ws2bth.h>
#include <stdlib.h>
#include <string.h>

typedef struct { SOCKET s; } win_ctx;

static int wait_socket(SOCKET s, int for_write, uint32_t timeout_ms)
{
    fd_set set;
    struct timeval tv;
    FD_ZERO(&set);
    FD_SET(s, &set);
    tv.tv_sec = (long)(timeout_ms / 1000u);
    tv.tv_usec = (long)((timeout_ms % 1000u) * 1000u);
    return select(0, for_write ? NULL : &set, for_write ? &set : NULL, NULL, &tv);
}

static int win_read(void *ctx, uint8_t *buf, size_t cap, uint32_t timeout_ms)
{
    win_ctx *c = ctx;
    int r = wait_socket(c->s, 0, timeout_ms);
    if (r == 0) return 0;
    if (r < 0) return -1;
    r = recv(c->s, (char *)buf, (int)cap, 0);
    return r > 0 ? r : -1;    /* 0 means the peer closed the link */
}

static int win_write(void *ctx, const uint8_t *buf, size_t len)
{
    win_ctx *c = ctx;
    while (len) {
        int w = send(c->s, (const char *)buf, (int)len, 0);
        if (w <= 0) return -1;
        buf += w;
        len -= (size_t)w;
    }
    return 0;
}

static void win_close(void *ctx)
{
    win_ctx *c = ctx;
    closesocket(c->s);
    WSACleanup();
    free(c);
}

int sony_windows_connect(const uint8_t mac[6], const uint8_t uuid[16], uint32_t timeout_ms, sony_transport *tp)
{
    WSADATA wsa;
    SOCKADDR_BTH a;
    SOCKET s;
    win_ctx *c;
    u_long nb = 1;
    int i;
    (void)timeout_ms;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return -1;
    s = socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (s == INVALID_SOCKET) { WSACleanup(); return -1; }
    memset(&a, 0, sizeof a);
    a.addressFamily = AF_BTH;
    a.btAddr = 0;
    for (i = 0; i < 6; i++) a.btAddr = (a.btAddr << 8) | mac[i];
    a.serviceClassId.Data1 = ((unsigned long)uuid[0] << 24) | ((unsigned long)uuid[1] << 16) | ((unsigned long)uuid[2] << 8) | uuid[3];
    a.serviceClassId.Data2 = (unsigned short)((uuid[4] << 8) | uuid[5]);
    a.serviceClassId.Data3 = (unsigned short)((uuid[6] << 8) | uuid[7]);
    for (i = 0; i < 8; i++) a.serviceClassId.Data4[i] = uuid[8 + i];
    a.port = 0;
    if (connect(s, (SOCKADDR *)&a, sizeof a) == SOCKET_ERROR) { closesocket(s); WSACleanup(); return -1; }
    ioctlsocket(s, FIONBIO, &nb);   /* reads are bounded by select() */
    c = malloc(sizeof *c);
    if (!c) { closesocket(s); WSACleanup(); return -1; }
    c->s = s;
    tp->ctx = c; tp->read = win_read; tp->write = win_write; tp->close = win_close;
    return 0;
}
