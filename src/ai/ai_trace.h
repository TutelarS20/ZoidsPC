#ifndef ZOIDS_AI_TRACE_H
#define ZOIDS_AI_TRACE_H
#ifdef ZOIDS_PORT64
/* getenv in the freestanding game runtime is a stub. Use the host API. */
extern "C" __declspec(dllimport) unsigned long __stdcall GetEnvironmentVariableA(
    const char *, char *, unsigned long);
extern "C" void port_log(const char *, ...);
extern "C" int port_ai_log_enabled(void);
extern "C" void port_ai_log(const char *, ...);
extern "C" unsigned long long ai_log_frame;
static int aiTraceEnabled(void)
{
    static int enabled = -1;
    if (enabled < 0) {
        char value[16] = {0};
        enabled = GetEnvironmentVariableA("ZOIDS_AI_TRACE", value, sizeof(value)) > 0 &&
                  value[0] != '0';
    }
    return enabled;
}
#define AI_TRACE(...) do { if (aiTraceEnabled()) port_log(__VA_ARGS__); } while (0)
#else
#define AI_TRACE(...) ((void)0)
#endif
#endif
