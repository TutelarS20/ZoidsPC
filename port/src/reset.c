/* The launcher owns a single child. --reset-code is only for legacy fixtures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port.h"
#include "localization.h"
#include "port_ui_game.h"
#include <SDL3/SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static void SDLCALL open_bug_report(void *unused)
{
    (void)unused;
    port_log_flush();
    if (!port_launch_report(0))
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Zoids PC",
            port_tr("Could not open the launcher. Check that zoids_launcher.exe is installed."), NULL);
}

void port_pause_report(void)
{
    SDL_RunOnMainThread(open_bug_report, NULL, false);
}

#define FIX_FILE "reset_fix.bin"

extern void *fixSt, *fixEd;

static unsigned long reset_code;

unsigned long port_reset_code(void) { return reset_code; }

static void fix_path(char *out, size_t n) { snprintf(out, n, "%s/%s", g_port.save_root, FIX_FILE); }

static size_t fix_size(void) { return (size_t)((char *)fixEd - (char *)fixSt) + 4; }

/* --reset-code: restore the region the game saved before resetting */
void port_reset_restore(unsigned long code)
{
    char path[1024];
    reset_code = code;
    fix_path(path, sizeof path);
    FILE *f = fopen(path, "rb");
    if (!f) {
        port_log("reset: %s missing; starting without the saved region\n", path);
        return;
    }
    size_t got = fread(fixSt, 1, fix_size(), f);
    fclose(f); /* kept: lldb can start a game after a reset with --direct --reset-code 0x8800 */
    port_log("reset: code 0x%lx, restored %zu bytes of the fix region\n", code, got);
}


#ifdef _WIN32
/* append one argument to a CreateProcess command line, quoted the way the C runtime splits it */
static void append_arg(char *cmd, size_t n, const char *arg)
{
    size_t len = strlen(cmd);
    if (len && len + 1 < n)
        cmd[len++] = ' ';
    if (len + 1 < n)
        cmd[len++] = '"';
    for (const char *p = arg; *p && len + 3 < n; p++) {
        int slashes = 0;
        while (p[0] == '\\') {
            slashes++;
            p++;
        }
        if (*p == '"' || *p == 0)
            slashes *= 2; /* backslashes before a quote (or the closing quote) are doubled */
        while (slashes-- > 0 && len + 2 < n)
            cmd[len++] = '\\';
        if (!*p)
            break;
        if (*p == '"')
            cmd[len++] = '\\';
        cmd[len++] = *p;
    }
    if (len + 1 < n)
        cmd[len++] = '"';
    cmd[len] = 0;
}

/* A draft must survive the supervised game and must not inherit its log handle. */
int port_launch_report(unsigned long error)
{
    const char *base = SDL_GetBasePath();
    if (!base) return 0;
    char exe[4096], code[16], cmd[32768] = {0};
    if (SDL_snprintf(exe, sizeof exe, "%szoids_launcher.exe", base) >= (int)sizeof exe) return 0;
    SDL_snprintf(code, sizeof code, "%lu", error);
    const char *args[] = {exe, "--report", "--ini", port_config_ini_path(),
                          "--language", port_locale_code(), error ? "--crash" : NULL, code, NULL};
    for (int i = 0; args[i]; ++i)
        append_arg(cmd, sizeof cmd, args[i]);
    WCHAR command[32768];
    STARTUPINFOW si = {sizeof si};
    PROCESS_INFORMATION pi;
    DWORD flags = CREATE_BREAKAWAY_FROM_JOB;
    for (;;) {
        if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, cmd, -1, command, SDL_arraysize(command)))
            return 0;
        if (CreateProcessW(NULL, command, NULL, NULL, FALSE, flags, NULL, NULL, &si, &pi))
            break;
        if (!flags || GetLastError() != ERROR_ACCESS_DENIED) return 0;
        flags = 0; /* A third-party job may forbid leaving it. */
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}

/* returns the exit code to end the launcher with */
int port_launcher(int argc, char **argv)
{
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, sizeof exe);
    HANDLE job = CreateJobObjectA(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim = {0};
    lim.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_BREAKAWAY_OK;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &lim, sizeof lim);
    static char cmd[32768];
    cmd[0] = 0;
    append_arg(cmd, sizeof cmd, exe);
    for (int i = 1; i < argc; i++)
        append_arg(cmd, sizeof cmd, argv[i]);
    append_arg(cmd, sizeof cmd, "--child");
    STARTUPINFOA si = {sizeof si};
    PROCESS_INFORMATION pi;
    /* Forward the launcher log to the game under CREATE_NO_WINDOW. */
    if (SDL_getenv("ZOIDS_LOG_CAPTURED")) {
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
        si.dwFlags |= STARTF_USESTDHANDLES;
    }
    // Keep an interactive terminal when launched from one, otherwise stay console-free.
    const DWORD flags = CREATE_SUSPENDED | (GetConsoleWindow() ? 0 : CREATE_NO_WINDOW);
    if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, flags, NULL, NULL, &si, &pi))
        port_fatal("launcher: cannot start the game (error %lu)\n", GetLastError());
    AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(job);
    // The normal launcher owns the prompt. A direct double-click has only this supervisor.
    if (exit_code && !SDL_getenv("ZOIDS_LOG_CAPTURED") && !g_port.headless)
        port_launch_report(exit_code);
    return (int)exit_code;
}

int port_use_launcher(void) { return !IsDebuggerPresent(); }
#else
int port_launch_report(unsigned long error) { (void)error; return 0; }
int port_launcher(int argc, char **argv)
{
    (void)argc, (void)argv;
    return -1;
}
int port_use_launcher(void) { return 0; }
#endif
