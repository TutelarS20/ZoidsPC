#include "portrait_bc7.h"
#include "bc7enc.h"
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
std::atomic<bool> stopping{false};
SDL_Thread *worker;

bool make_path(char *out, size_t capacity, const char *dir, const char *name)
{
    const int n = SDL_snprintf(out, capacity, "%s/%s", dir, name);
    return n >= 0 && static_cast<size_t>(n) < capacity;
}

SDL_EnumerationResult SDLCALL convert_portrait(void *, const char *dir, const char *name)
{
    if (stopping.load())
        return SDL_ENUM_SUCCESS;
    if (SDL_strlen(name) != 20 || SDL_strcmp(name + 16, ".png") ||
        std::strspn(name, "0123456789abcdef") != 16)
        return SDL_ENUM_CONTINUE;

    const std::string dds = std::string(name, 16) + ".dds";
    char source[1200], target[1200], temp[1240];
    if (!make_path(source, sizeof source, dir, name) ||
        !make_path(target, sizeof target, dir, dds.c_str()) ||
        SDL_GetPathInfo(target, nullptr))
        return SDL_ENUM_CONTINUE;
    const int n = SDL_snprintf(temp, sizeof temp, "%s.%u.tmp", target,
                               static_cast<unsigned>(SDL_GetCurrentThreadID()));
    if (n < 0 || static_cast<size_t>(n) >= sizeof temp)
        return SDL_ENUM_CONTINUE;

    SDL_Surface *png = SDL_LoadPNG(source);
    SDL_Surface *rgba = png ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_ABGR8888) : nullptr;
    SDL_DestroySurface(png);
    if (!rgba || rgba->w != 512 || rgba->h != 512) {
        SDL_DestroySurface(rgba);
        return SDL_ENUM_CONTINUE;
    }

    static const auto params = [] {
        bc7enc_compress_block_init();
        bc7enc_compress_block_params p;
        bc7enc_compress_block_params_init(&p);
        return p;
    }();
    auto *blocks = static_cast<unsigned char *>(SDL_malloc(PORT_PORTRAIT_BC7_BYTES));
    if (!blocks) {
        SDL_DestroySurface(rgba);
        return SDL_ENUM_CONTINUE;
    }
    const auto *pixels = static_cast<const unsigned char *>(rgba->pixels);
    unsigned char *dst = blocks;
    for (int y = 0; y < 512; y += 4) {
        alignas(16) unsigned char block[64];
        for (int x = 0; x < 512; x += 4) {
            for (int row = 0; row < 4; ++row)
                SDL_memcpy(block + 16 * row, pixels + (y + row) * rgba->pitch + x * 4, 16);
            bc7enc_compress_block(dst, block, &params);
            dst += 16;
        }
    }
    SDL_DestroySurface(rgba);

    Uint32 header[37] = {};
    header[0] = 0x20534444; // DDS magic
    header[1] = 124;
    header[2] = 0x81007;
    header[3] = header[4] = 512;
    header[5] = PORT_PORTRAIT_BC7_BYTES;
    header[19] = 32;
    header[20] = 4;
    header[21] = 0x30315844; // DX10
    header[27] = 0x1000;
    header[32] = 98; // DXGI_FORMAT_BC7_UNORM
    header[33] = 3;  // 2D
    header[35] = header[36] = 1; // one image, straight alpha
    for (auto &word : header) word = SDL_Swap32LE(word);
    SDL_IOStream *out = SDL_IOFromFile(temp, "wb");
    if (out) {
        bool ok = SDL_WriteIO(out, header, sizeof header) == sizeof header &&
                  SDL_WriteIO(out, blocks, PORT_PORTRAIT_BC7_BYTES) == PORT_PORTRAIT_BC7_BYTES;
        ok = SDL_CloseIO(out) && ok;
        if (!ok || !SDL_RenamePath(temp, target))
            SDL_RemovePath(temp);
    }
    SDL_free(blocks);
    return SDL_ENUM_CONTINUE;
}

int SDLCALL convert_cache(void *user)
{
    auto *directory = static_cast<char *>(user);
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    while (!stopping.load()) {
        SDL_EnumerateDirectory(directory, convert_portrait, nullptr);
        for (int i = 0; i < 40 && !stopping.load(); ++i)
            SDL_Delay(100);
    }
    SDL_free(directory);
    return 0;
}

void stop_converter()
{
    stopping.store(true);
    SDL_WaitThread(worker, nullptr);
}
}

void port_portrait_bc7_start(const char *base)
{
    if (worker)
        return;
    char *dir = nullptr;
    if (SDL_asprintf(&dir, "%sportraits", base) < 0)
        return;
    worker = SDL_CreateThread(convert_cache, "portrait-bc7", dir);
    if (worker)
        std::atexit(stop_converter);
    else
        SDL_free(dir);
}

void *port_portrait_bc7_read(const char *path)
{
    size_t size = 0;
    auto *data = static_cast<Uint32 *>(SDL_LoadFile(path, &size));
    if (!data)
        return nullptr;
    if (size != PORT_PORTRAIT_DDS_HEADER + PORT_PORTRAIT_BC7_BYTES ||
        SDL_Swap32LE(data[0]) != 0x20534444 || SDL_Swap32LE(data[1]) != 124 ||
        SDL_Swap32LE(data[3]) != 512 || SDL_Swap32LE(data[4]) != 512 ||
        SDL_Swap32LE(data[19]) != 32 || SDL_Swap32LE(data[21]) != 0x30315844 ||
        SDL_Swap32LE(data[32]) != 98 || SDL_Swap32LE(data[33]) != 3 ||
        SDL_Swap32LE(data[35]) != 1) {
        SDL_free(data);
        return nullptr;
    }
    return data;
}
