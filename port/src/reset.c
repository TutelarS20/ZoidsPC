/* The launcher owns a single child. --reset-code is only for legacy fixtures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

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

/* returns the exit code to end the launcher with */
int port_launcher(int argc, char **argv)
{
    char exe[MAX_PATH];
    GetModuleFileNameA(NULL, exe, sizeof exe);
    HANDLE job = CreateJobObjectA(NULL, NULL);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION lim = {0};
    lim.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &lim, sizeof lim);
    static char cmd[32768];
    cmd[0] = 0;
    append_arg(cmd, sizeof cmd, exe);
    for (int i = 1; i < argc; i++)
        append_arg(cmd, sizeof cmd, argv[i]);
    append_arg(cmd, sizeof cmd, "--child");
    STARTUPINFOA si = {sizeof si};
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi))
        port_fatal("launcher: cannot start the game (error %lu)\n", GetLastError());
    AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(job);
    return (int)exit_code;
}

int port_use_launcher(void) { return !IsDebuggerPresent(); }
#else
int port_launcher(int argc, char **argv)
{
    (void)argc, (void)argv;
    return -1;
}
int port_use_launcher(void) { return 0; }
#endif
