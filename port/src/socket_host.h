#pragma once

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
static inline int sockets_start(void)
{
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
}
#define sockets_stop WSACleanup
#define socket_close closesocket
#else
#include <arpa/inet.h>
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
static inline int sockets_start(void) { return 1; }
static inline void sockets_stop(void) {}
#define socket_close close
#endif
