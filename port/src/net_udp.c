#include "socket_host.h"
#include <stdlib.h>
#include "net_internal.h"

enum { LAN_PORT = 29452 };
static SOCKET sock = INVALID_SOCKET;

static unsigned short lan_port(void)
{
    const char *value = getenv("ZOIDS_LAN_PORT");
    char *end;
    long port;
    if (!value || *value < '0' || *value > '9') return LAN_PORT;
    port = strtol(value, &end, 10);
    return *end || port < 1024 || port > 65535 ? LAN_PORT : (unsigned short)port;
}

void net_udp_close(void)
{
    if (sock != INVALID_SOCKET) {
        socket_close(sock);
        sock = INVALID_SOCKET;
        sockets_stop();
    }
}

int net_udp_open(const char *join_ip, NetEndpoint *server)
{
    struct sockaddr_in a = {0};
    unsigned short port = htons(lan_port());
    if (!sockets_start()) return 0;
#ifdef _WIN32
    u_long nonblocking = 1;
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#else
    sock = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, IPPROTO_UDP);
#endif
    if (sock == INVALID_SOCKET) {
        sockets_stop();
        return 0;
    }
    a.sin_family = AF_INET;
    a.sin_port = join_ip ? 0 : port;
    if (bind(sock, (struct sockaddr *)&a, sizeof a) == SOCKET_ERROR)
        goto fail;
#ifdef _WIN32
    if (ioctlsocket(sock, FIONBIO, &nonblocking) == SOCKET_ERROR) goto fail;
#endif
    if (join_ip) {
        if (inet_pton(AF_INET, join_ip, &a.sin_addr) != 1) goto fail;
        server->addr = a.sin_addr.s_addr;
        server->port = port;
    }
    return 1;
fail:
    net_udp_close();
    return 0;
}

int net_udp_receive(NetEndpoint *from, unsigned char *data, int cap)
{
    int n = net_udp_receive_status(from, data, cap);
    return n < 0 ? -1 : n;
}

int net_udp_receive_status(NetEndpoint *from, unsigned char *data, int cap)
{
    struct sockaddr_in a;
#ifdef _WIN32
    int size = sizeof a;
    int n = recvfrom(sock, (char *)data, cap, 0, (struct sockaddr *)&a, &size);
    if (n < 0) {
        switch (WSAGetLastError()) {
        case WSAEWOULDBLOCK: return NET_UDP_EMPTY;
        case WSAEMSGSIZE:
        case WSAECONNRESET: return NET_UDP_DISCARDED; /* oversize or ICMP */
        default: return NET_UDP_ERROR;
        }
    }
#else
    socklen_t size = sizeof a;
    ssize_t n;
    do {
        n = recvfrom(sock, data, cap, MSG_TRUNC, (struct sockaddr *)&a, &size);
    } while (n < 0 && errno == EINTR);
    if (n > cap) return NET_UDP_DISCARDED;
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) return NET_UDP_EMPTY;
        if (errno == EMSGSIZE || errno == ECONNRESET || errno == ECONNREFUSED)
            return NET_UDP_DISCARDED;
        return NET_UDP_ERROR;
    }
#endif
    from->addr = a.sin_addr.s_addr;
    from->port = a.sin_port;
    return n;
}

void net_udp_send(NetEndpoint to, const unsigned char *data, int len)
{
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = to.addr;
    a.sin_port = to.port;
    sendto(sock, (const char *)data, len, 0, (struct sockaddr *)&a, sizeof a);
}
