#ifndef EXTRACT_PATHS_H
#define EXTRACT_PATHS_H

/* Host file paths are UTF-8. */
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>

static inline wchar_t *widen(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    wchar_t *w = n ? malloc(sizeof *w * (size_t)n) : NULL;
    if (w)
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, w, n);
    return w;
}

static inline char *narrow(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s = n ? malloc((size_t)n) : NULL;
    if (s)
        WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

static inline FILE *u8_fopen(const char *path, const char *mode)
{
    wchar_t *wp = widen(path), *wm = widen(mode);
    FILE *f = wp && wm ? _wfopen(wp, wm) : NULL;
    free(wp);
    free(wm);
    return f;
}

static inline int u8_mkdir(const char *path)
{
    wchar_t *w = widen(path);
    int result = w ? _wmkdir(w) : -1;
    free(w);
    return result;
}
#else
#include <sys/stat.h>
#define u8_fopen fopen
static inline int u8_mkdir(const char *path) { return mkdir(path, 0755); }
#endif
#endif
