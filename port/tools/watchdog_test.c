/* Standalone watchdog enumeration/suspend/resume test, no game/data/config.
   Deliberately stalls the heartbeat; one-PC stub isolates watchdog mechanics
   from the existing production unwinder. Run in an empty scratch directory. */
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

extern void port_watchdog_start(void);
void port_log_flush(void) {}
void port_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
}
int port_walk_stack(void *context, unsigned long long *out, int max)
{
    if (!max) return 0;
    out[0] = ((CONTEXT *)context)->Rip;
    return 1;
}
static DWORD WINAPI worker(void *arg)
{
    (void)arg;
    Sleep(10000);
    return 0;
}
int main(void)
{
    HANDLE thread = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    if (!thread) return 1;
    port_watchdog_start();
    Sleep(5500);
    FILE *file = fopen("zoids_hang.txt", "r");
    if (!file) return 2;
    char line[256];
    int threads = 0, main_found = 0, workers = 0;
    while (fgets(line, sizeof line, file)) {
        if (strncmp(line, "thread ", 7)) continue;
        ++threads;
        if (strstr(line, "(game/main)")) main_found = 1;
        else ++workers;
    }
    fclose(file);
    CloseHandle(thread);
    if (!main_found || workers < 1 || threads < 2) return 3;
    puts("watchdog enumeration/resume PASS");
    return 0;
}
