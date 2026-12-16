/* Standalone smoke test: link paint.c and SDL3, pass pack root, source TPL,
   and an output RGBA file. No game or source-data writes. */
#include "../src/paint.h"
#include "../src/paint_style.h"
#include "../src/lens.h"
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <SDL3/SDL.h>

void port_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
}
void port_fatal(const char *fmt, ...)
{
    (void)fmt;
    abort();
}

static uint64_t checksum(const uint8_t *p)
{
    uint64_t h = 0;
    for (size_t i = 0; i < 512*512*4; i++)
        h = h*131+p[i];
    return h;
}

static void write_text(const char *path, const char *text)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "wb");
    assert(io && SDL_WriteIO(io, text, strlen(text)) == strlen(text));
    assert(SDL_CloseIO(io));
}

static void expect_rules(const char *path, const char *present, const char *absent)
{
    char *text = SDL_LoadFile(path, NULL);
    assert(text && strstr(text, present));
    if (absent) assert(!strstr(text, absent));
    SDL_free(text);
}

static void expect_metal(int slot, int owner, float metal)
{
    PortPaintParams params;
    int pack;
    port_paint_set_instance_ex(slot, "B02", owner, 1);
    port_paint_snapshot(&params, &pack);
    assert(pack >= 0 && params.color[0][3] == metal);
}

static void test_rules(const char *output)
{
    char *dir = NULL, *path = NULL;
    assert(SDL_asprintf(&dir, "%s.rules.%llu", output,
                        (unsigned long long)SDL_GetPerformanceCounter()) > 0);
    assert(SDL_CreateDirectory(dir));
    assert(SDL_asprintf(&path, "%s/paint.ini", dir) > 0);
    assert(!_putenv_s("ZOIDS_PAINT_SAVE_DIR", dir));
    assert(!_putenv_s("ZOIDS_PAINT_RULES", "2 b02:B;metal=.8"));
    write_text(path, "version = 1\ncustom_root = keep\n"
                     "[rule]\nowner = player1 ; human\nmodel = b02\nspec = @sand\nfuture_key = keep this\n"
                     "[rule]\nowner = cpu\nmodel = b02\nspec = B;metal=.2\n"
                     "[rule]\nowner = player2\nmodel = b02\nspec = B;wear=nan\n"
                     "[presets]\nsand = desert;metal=.3\n[extension]\ndata = keep this too\n");
    port_paint_set_gpu(1);
    assert(port_paint_set("b02:B;metal=.1", 1));
    expect_metal(0, 0, .3f);
    expect_metal(1, 2, .8f);
    expect_metal(1, 1, .1f);
    assert(port_paint_rules_count() == 2);
    const unsigned long long original_key = port_paint_personal_hash(123, "B02");
    assert(original_key != 123 && port_paint_personal_hash(123, "a03") == 123);
    PaintStyle peer;
    port_paint_export("B02", &peer);
    assert(peer.enabled && peer.color[0][3] == 77);
    peer.color[0][3] = 255;
    port_paint_remote("b02", &peer);
    expect_metal(0, PAINT_OWNER_REMOTE, 1.f);
    expect_metal(1, 0, .3f);
    expect_metal(2, 2, .8f);
    assert(port_paint_personal_hash(123, "b02") == original_key);
    port_paint_remote(NULL, NULL);
    expect_metal(0, PAINT_OWNER_REMOTE, .1f);
    PortPaintRuleInfo info;
    assert(port_paint_rules_get(0, &info) && info.owner == 0 && !strcmp(info.spec, "@sand"));
    assert(!port_paint_rules_get(2, &info));
    assert(port_paint_set("p2=b02:B;metal=.9", 1));
    expect_metal(1, 2, .9f);
    assert(port_paint_set("b02:B;metal=.1", 1));
    assert(port_paint_rule_set(0, "b02", "B;wear=nan"));
    assert(!port_paint_rule_set(0, "b02/invalid", "B"));
    port_paint_update();
    expect_metal(0, 0, .3f);
    assert(port_paint_rule_set_persist(0, "b02", "B;metal=.4"));
    port_paint_update();
    expect_metal(0, 0, .4f);
    assert(port_paint_personal_hash(123, "b02") != original_key);
    expect_rules(path, "spec = B;metal=.4", "metal=.8");
    expect_rules(path, "spec = B;metal=.2", "wear=nan");
    expect_rules(path, "spec = B;metal=.4\nfuture_key = keep this", NULL);
    expect_rules(path, "[presets]\nsand = desert;metal=.3\n[extension]", NULL);
    assert(port_paint_rule_clear(0, "b02"));
    port_paint_update();
    assert(port_paint_personal_hash(123, "b02") == 123);
    expect_metal(0, 0, .1f);
    expect_metal(1, 2, .8f);
    assert(port_paint_load());
    port_paint_update();
    expect_metal(0, 0, .4f);
    /* A reused preset name must not repaint another owner, even for the same archive. */
    assert(port_paint_rule_set(1, "b02", "@sand"));
    port_paint_update();
    float rgb[8][3];
    assert(port_paint_preview_select("b02", 1, NULL, rgb));
    const unsigned long long before_save = port_paint_personal_hash(123, "b02");
    rgb[0][0] = 1.f;
    rgb[0][1] = 0.f;
    rgb[0][2] = 1.f;
    port_paint_preview_colors(rgb);
    assert(port_paint_personal_hash(123, "b02") == before_save);
    assert(port_paint_preview_save("sand"));
    const unsigned long long after_save = port_paint_personal_hash(123, "b02");
    assert(after_save != before_save);
    assert(port_paint_load());
    port_paint_update();
    assert(port_paint_personal_hash(123, "b02") == after_save);
    expect_metal(0, 0, .4f);
    expect_metal(1, 1, .3f);
    expect_rules(path, "spec = desert;metal=.3", "spec = @sand");
    assert(port_paint_preview_owned("b02", 1, NULL, rgb, PAINT_OWNER_COPY));
    rgb[0][0] = 0.f;
    rgb[0][1] = 1.f;
    port_paint_preview_colors(rgb);
    assert(port_paint_preview_save("sand"));
    assert(port_paint_load());
    port_paint_update();
    assert(port_paint_personal_hash(123, "b02") == after_save);
    assert(port_paint_owner_hash(123, "b02", PAINT_OWNER_COPY) != after_save);
    assert(port_paint_preview_owned("b02", 1, NULL, rgb, PAINT_OWNER_COPY));
    assert(rgb[0][0] == 0.f && rgb[0][1] == 1.f);
    expect_rules(path, "owner = copy2", NULL);
    unsigned gear[30] = {0}, loaded[30] = {0};
    gear[0] = 0x1000000;
    gear[9] = 0x100ff44;
    gear[29] = 0x1ff0000;
    port_paint_preview_gear(gear, 1);
    assert(port_paint_preview_save(""));
    assert(port_paint_load());
    port_paint_update();
    assert(port_paint_preview_owned("b02", 1, NULL, rgb, PAINT_OWNER_COPY));
    port_paint_preview_gear(loaded, 0);
    assert(!memcmp(gear, loaded, sizeof gear));
    port_paint_clear_instance();
    port_paint_equipment_begin(0, "b02", PAINT_OWNER_COPY, 9);
    PortPaintParams painted;
    int painted_pack;
    port_paint_snapshot(&painted, &painted_pack);
    assert(painted_pack == PAINT_PACK_EQUIPMENT && painted.color[0][0] == 0.f &&
           painted.color[0][1] == 1.f && painted.color[0][2] == 68.f/255.f);
    port_paint_equipment_end();
    assert(port_paint_preview_owned("b02", 1, NULL, rgb, 0));
    port_paint_preview_gear(loaded, 0);
    assert(!loaded[0] && !loaded[9] && !loaded[29]);
    assert(port_paint_personal_hash(123, "b02") == after_save);
    port_paint_preview_gear(gear, 1);
    assert(port_paint_preview_save(""));
    port_paint_export("b02", &peer);
    assert(paint_style_valid(&peer) && peer.enabled);
    assert(peer.mounted[0] == 1 && peer.mounted[1] == 2 && peer.mounted[3] == 32);
    assert(!peer.rgb[0][0] && !peer.rgb[0][1] && !peer.rgb[0][2] && peer.rgb[29][0] == 255);
    port_paint_seat(3, "b02", &peer);
    port_paint_clear_instance();
    port_paint_equipment_begin(0, "b02", PAINT_OWNER_REMOTE + 3, 9);
    port_paint_snapshot(&painted, &painted_pack);
    assert(painted_pack == PAINT_PACK_EQUIPMENT && painted.color[0][0] == 0.f &&
           painted.color[0][1] == 1.f && painted.color[0][2] == 68.f/255.f);
    port_paint_equipment_end();
    peer.palette = 13;
    assert(!paint_style_valid(&peer));
    peer.mode = 1;
    assert(paint_style_valid(&peer));
    peer.mounted[3] |= 128;
    assert(!paint_style_valid(&peer));
    port_paint_seat(3, NULL, NULL);
    write_text(path, "broken file\n");
    assert(port_paint_load() && port_paint_save());
    port_paint_update();
    expect_metal(0, 0, .4f);
    expect_rules(path, "broken file", "version");
    write_text(path, "version = 2\n[future]\ndata = untouched\n");
    assert(port_paint_load() && port_paint_save());
    port_paint_update();
    expect_rules(path, "version = 2", "version = 1");
    port_paint_rule_clear_all();
    port_paint_update();
    expect_metal(0, 0, .1f);
    expect_metal(1, 2, .8f);
    port_paint_shutdown();
    assert(!_putenv_s("ZOIDS_PAINT_RULES", ""));
    assert(!_putenv_s("ZOIDS_PAINT_SAVE_DIR", ""));
    assert(SDL_RemovePath(path) && SDL_RemovePath(dir));
    SDL_free(path);
    SDL_free(dir);
}

int main(int argc, char **argv)
{
    assert(argc == 4 || argc == 5);
    /* Set the host C runtime environment (the SDL DLL can use a separate CRT). */
    assert(!_putenv_s("ZOIDS_PAINT_DIR", argv[1]));
    /* The standalone test always isolates persistence from the real profile. */
    test_rules(argv[3]);
    assert(!_putenv_s("ZOIDS_PAINT_SAVE_DIR", argv[3])); /* nonexistent directory */
    port_paint_set_gpu(0);
    FILE *f = fopen(argv[2], "rb");
    assert(f);
    assert(!fseek(f, 0x40, SEEK_SET));
    uint8_t *data = malloc(512*512/2);
    assert(data && fread(data, 1, 512*512/2, f) == 512*512/2);
    fclose(f);
    assert(port_paint_set("b02:B", 1));
    unsigned gen = port_paint_generation();
    const uint8_t *rgba = port_paint_texture(data, 14, 512, 512);
    assert(rgba);
    uint64_t original = checksum(rgba);
    const uint8_t *prev = rgba, *next = rgba+512*512*4;
    for (unsigned w = 256; w; w /= 2) {
        for (unsigned y = 0; y < w; y++)
            for (unsigned x = 0; x < w; x++)
                for (unsigned q = 0; q < 4; q++) {
                    unsigned avg = (prev[((2*y)*(2*w)+2*x)*4+q] +
                        prev[((2*y)*(2*w)+2*x+1)*4+q] +
                        prev[((2*y+1)*(2*w)+2*x)*4+q] +
                        prev[((2*y+1)*(2*w)+2*x+1)*4+q]+2)/4;
                    assert(next[(y*w+x)*4+q] == avg);
                }
        prev = next;
        next += w*w*4;
    }
    f = fopen(argv[3], "wb");
    assert(f && fwrite(rgba, 1, 512*512*4, f) == 512*512*4);
    fclose(f);
    assert(!port_paint_texture(data, 14, 256, 512));
    assert(!port_paint_texture(data, 6, 512, 512));
    assert(!port_paint_texture(NULL, 14, 512, 512));
    data[0] ^= 1;
    assert(!port_paint_texture(data, 14, 512, 512));
    data[0] ^= 1;
    assert(port_paint_set("b02:desert", 1));
    assert(port_paint_generation() != gen);
    rgba = port_paint_texture(data, 14, 512, 512);
    assert(rgba && checksum(rgba) != original);
    uint64_t desert = checksum(rgba);
    assert(port_paint_set("b02:desert", 0));
    rgba = port_paint_texture(data, 14, 512, 512);
    assert(rgba);
    fprintf(stderr, "logo toggle changes pixels: %d\n", checksum(rgba) != desert);
    if (argc == 5)
        assert(checksum(rgba) != desert); /* nonempty synthetic logo fixture */
    assert(port_paint_set("b02:#c8a46e,#5a5a52", 1));
    assert(port_paint_texture(data, 14, 512, 512));
    gen = port_paint_generation();
    assert(port_paint_request("b02:gunmetal", 1));
    assert(port_paint_generation() == gen);
    port_paint_update();
    assert(port_paint_generation() != gen);
    assert(port_paint_texture(data, 14, 512, 512));
    assert(port_paint_request(NULL, 0));
    port_paint_update();
    assert(!port_paint_texture(data, 14, 512, 512));
    assert(!port_paint_set("b02:#f", 1));
    assert(!port_paint_texture(data, 14, 512, 512));
    assert(!port_paint_set("b02:not-a-preset", 1));
    assert(!port_paint_set("../bad:B", 1));
    assert(!port_paint_set("missing:B", 1));
    assert(port_paint_set(NULL, 0));
    assert(!port_paint_texture(data, 14, 512, 512));
    port_paint_shutdown();
    port_paint_set_gpu(1);
    assert(port_paint_set("p1=b02:desert;metal=.1;rough=.8;wear=.2,p2=b02:gunmetal;metal=.9;rough=.15", 1));
    PortPaintParams p1, p2;
    int pack1, pack2;
    port_paint_set_instance(0, .5f);
    port_paint_snapshot(&p1, &pack1);
    port_paint_set_instance(1, 1.f);
    port_paint_snapshot(&p2, &pack2);
    assert(pack1 >= 0 && pack1 == pack2);
    assert(p1.control[0] > .699f && p1.control[0] < .701f);
    assert(p2.control[0] == 0 && p1.color[0][0] != p2.color[0][0]);
    assert(p1.color[0][3] == .1f && p2.color[0][3] == .9f);
    assert(p2.rough[1][3] == .15f);
    assert(port_paint_match(data, 14, 512, 512, NULL) == pack1);
    assert(port_paint_layer(pack1, 4));
    gen = port_paint_generation();
    assert(port_paint_set("p2=b02:B;metal=0,1,.2,.3,.4,.5,.6,.7;rough=.3;logo=0", 1));
    assert(port_paint_generation() == gen); /* GPU palette edits never reupload */
    port_paint_snapshot(&p2, &pack2);
    assert(p2.color[1][3] == 1 && p2.color[7][3] == .7f && p2.control[1] == 0);
    assert(!port_paint_set("p2=b02:B;wear=nan", 1));
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == -1); /* bad slot fails closed, not the other player */
    port_paint_set_instance(0, -1);
    port_paint_snapshot(&p1, &pack1);
    assert(pack1 >= 0 && p1.control[0] == 1);
    port_paint_clear_instance();
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == -1);
    assert(port_paint_set("off", 0)); /* GPU default for an empty spec is auto. */
    port_paint_set_instance(0, 1);
    port_paint_snapshot(&p1, &pack1);
    assert(pack1 == -1);
    assert(port_paint_set("b02:B", 1));
    assert(port_paint_set("p2=off", 1));
    port_paint_set_instance(1, 1);
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == -1); /* explicit off must not inherit global */
    port_paint_set_instance(0, 1);
    port_paint_snapshot(&p1, &pack1);
    assert(pack1 >= 0);
    const uint8_t *layer = port_paint_layer(pack1, 0);
    gen = port_paint_generation();
    assert(port_paint_set("B02:desert;metal=.5;rough=.7", 1));
    port_paint_snapshot(&p1, &pack1);
    assert(pack1 >= 0 && port_paint_layer(pack1, 0) == layer);
    assert(port_paint_generation() == gen);

    /* Visor mask vs trapezoid fallback and workshop preview */
    assert(port_paint_set("b02:B;visor=#00ff40", 1));
    port_paint_set_instance(0, 1);
    port_paint_snapshot(&p1, &pack1);
    assert(pack1 >= 0 && p1.visor[3] == 1.f);
    assert(p1.visor[0] == 0.f && p1.visor[1] == 1.f);
    char visor_path[2048];
    snprintf(visor_path, sizeof visor_path, "%s/b02/visor.png", argv[1]);
    SDL_Surface *vs = SDL_LoadPNG(visor_path);
    if (vs) {
        assert(p1.visor_mask_valid == 1.f);
        assert(p1.visor_uv[0][0] == 0.f && p1.visor_uv[1][0] == 0.f);
        SDL_Surface *vrgba = SDL_ConvertSurface(vs, SDL_PIXELFORMAT_RGBA32);
        assert(vrgba && vrgba->w == 512 && vrgba->h == 512);
        const uint8_t *vp = (const uint8_t *)vrgba->pixels;
        for (unsigned y = 0; y < 512; y++)
            for (unsigned x = 0; x < 512; x++)
                assert(layer[(y * 512 + x) * 4 + 3] == vp[y * vrgba->pitch + x * 4]);
        SDL_DestroySurface(vrgba);
        SDL_DestroySurface(vs);
    } else {
        assert(p1.visor_mask_valid == 0.f);
        assert(p1.visor_uv[0][0] > 90.f && p1.visor_uv[1][2] > 370.f);
    }
    float preview_rgb[8][3], visor_rgba[4];
    assert(port_paint_preview_select("b02", 1, NULL, preview_rgb));
    assert(port_paint_preview_get_visor(visor_rgba));
    float new_visor[4] = {0.f, 1.f, 0.25f, 1.f};
    port_paint_preview_set_visor(new_visor);
    assert(port_paint_preview_get_visor(visor_rgba) && visor_rgba[3] == 1.f && visor_rgba[1] == 1.f);
    port_paint_preview_scope(1);
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == pack1 && p2.visor[3] == 1.f && p2.visor_mask_valid == p1.visor_mask_valid);
    port_paint_equipment_begin(15, "b02", 2, 0);
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == PAINT_PACK_EQUIPMENT);
    assert(!memcmp(p2.color[0], preview_rgb[0], sizeof preview_rgb[0]));
    assert(!memcmp(p2.color[1], preview_rgb[1], sizeof preview_rgb[1]));
    port_paint_equipment_end();
    port_paint_snapshot(&p2, &pack2);
    assert(pack2 == pack1);
    port_paint_preview_scope(0);

    /* ZOIDS_PAINT_LENS parsing and global ZOIDS_PAINT preview inheritance */
    assert(port_lens_parse_env("a08:1,2,3,4,5,6,7,8") == 1);
    float luv[2][4] = {{0}};
    assert(port_lens_get("a08", luv) && luv[0][0] == 1.f && luv[1][3] == 8.f);
    assert(port_lens_parse_env(NULL) == 0);
    assert(port_paint_set("b02:B;visor=#00ff40", 1));
    assert(port_paint_preview_select("b02", 1, NULL, preview_rgb));
    assert(port_paint_preview_get_visor(visor_rgba) && visor_rgba[3] == 1.f && visor_rgba[1] == 1.f);

    port_paint_shutdown();
    free(data);
    fprintf(stderr, "paint smoke tests passed\n");
    return 0;
}
