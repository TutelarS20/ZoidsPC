#include <SDL3/SDL.h>
#include "port_online_result.h"

static SDL_SpinLock lock;
static PortOnlineResult snapshot;

void port_online_result_publish(const PortOnlineResult *view)
{
    SDL_LockSpinlock(&lock);
    snapshot = *view;
    SDL_UnlockSpinlock(&lock);
}

PortOnlineResult port_online_result_view(void)
{
    SDL_LockSpinlock(&lock);
    const PortOnlineResult view = snapshot;
    SDL_UnlockSpinlock(&lock);
    return view;
}
