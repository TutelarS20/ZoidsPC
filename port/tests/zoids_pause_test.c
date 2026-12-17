#include "../src/net_zoids_pause.h"
#include <assert.h>

static int deliver(ZoidsPause *p, int join, unsigned generation, unsigned value)
{
    uint8_t data[9] = {0};
    zoids_put32(data, generation);
    data[4] = value;
    return zoids_pause_receive(p, join ? ZOIDS_HOST : ZOIDS_JOIN, 2, data);
}

int main(void)
{
    ZoidsPause host = {0}, client = {0};
    assert(!deliver(&host, 0, 0, PAUSE_RETRY));
    assert(deliver(&host, 0, 0, PAUSE_TOGGLE));
    assert(!deliver(&host, 0, 0, PAUSE_TOGGLE));
    assert(zoids_pause_active(&host));
    assert(deliver(&client, 1, 1, 0));
    assert(deliver(&host, 0, 1, PAUSE_RETRY));
    assert(deliver(&host, 0, 1, PAUSE_RETRY));
    assert(host.votes == 2);
    assert(deliver(&client, 1, 1, 2));
    assert(deliver(&client, 1, 1, 0) && client.votes == 2);
    zoids_pause_action(&host, 0, PAUSE_TOGGLE);
    assert(!host.votes && !zoids_pause_active(&host));
    assert(deliver(&client, 1, 2, 0) && !client.votes);
    assert(!deliver(&client, 1, 1, 2));
    assert(!deliver(&client, 1, 2, 1));
    assert(!deliver(&host, 0, 1, PAUSE_RETRY));
    zoids_pause_action(&host, 0, PAUSE_TOGGLE);
    zoids_pause_action(&host, 0, PAUSE_RETRY);
    assert(host.votes == 1);
    assert(deliver(&host, 0, 3, PAUSE_RETRY) && host.votes == 3);
    uint8_t data[9] = {3, 0, 0, 0, PAUSE_RETRY};
    assert(zoids_pause_receive(&host, 3, 4, data) && host.votes == 11);
    assert(!zoids_pause_receive(&host, 4, 4, data));
    assert(zoids_pause_receive(&host, 2, 4, data) && host.votes == zoids_party_mask(4));
    data[4] = 15;
    assert(!zoids_pause_receive(&client, ZOIDS_HOST, 2, data));
    assert(zoids_pause_receive(&client, ZOIDS_HOST, 4, data) && client.votes == 15);
    zoids_pause_action(&client, 0, PAUSE_TOGGLE);
    zoids_put32(data, 5);
    zoids_put32(data + 5, 671);
    assert(zoids_pause_receive(&client, ZOIDS_HOST, 4, data) && client.tick == 671);
    client.applied = 1;
    assert(zoids_pause_receive(&client, ZOIDS_HOST, 4, data) && client.applied);
    zoids_put32(data + 5, 672);
    assert(!zoids_pause_receive(&client, ZOIDS_HOST, 4, data));
    zoids_put32(data, 6);
    data[4] = 0;
    assert(!zoids_pause_receive(&client, ZOIDS_HOST, 4, data));
    assert(deliver(&client, 1, 6, 0) && !client.tick && !client.applied);
    return 0;
}
