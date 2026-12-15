/* Host threads and their synchronization, for the OS thread layer (port/game/sdk_thread.c). */
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif
#include <SDL3/SDL.h>
#include "port.h"

void *port_mutex_new(void) { return SDL_CreateMutex(); }
void port_mutex_lock(void *mutex) { SDL_LockMutex((SDL_Mutex *)mutex); }
void port_mutex_unlock(void *mutex) { SDL_UnlockMutex((SDL_Mutex *)mutex); }

void *port_cond_new(void) { return SDL_CreateCondition(); }
void port_cond_free(void *cond) { SDL_DestroyCondition((SDL_Condition *)cond); }
void port_cond_wait(void *cond, void *mutex) { SDL_WaitCondition((SDL_Condition *)cond, (SDL_Mutex *)mutex); }
void port_cond_signal(void *cond) { SDL_SignalCondition((SDL_Condition *)cond); }

/* leave the calling thread (one started by port_thread_start) from anywhere in it; SDL's own
   bookkeeping of a detached thread (a few bytes) is not freed */
void port_thread_exit(void)
{
#ifdef _WIN32
    ExitThread(0);
#else
    pthread_exit(0);
#endif
}

int port_thread_start(int (*function)(void *), void *argument, const char *name)
{
    SDL_Thread *thread = SDL_CreateThread(function, name, argument);
    if (!thread) {
        port_log("thread: %s failed to start: %s\n", name, SDL_GetError());
        return 0;
    }
    SDL_DetachThread(thread);
    return 1;
}

int port_is_main_thread(void) { return SDL_IsMainThread(); }
