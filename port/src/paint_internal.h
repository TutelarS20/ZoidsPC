#ifndef PAINT_INTERNAL_H
#define PAINT_INTERNAL_H

#include "paint.h"
#include "paint_style.h"

const PortPaintParams *paint_personal_params(const char *model, int owner);
unsigned long long port_paint_gear_hash(unsigned long long, const char *, int);
void paint_encode_style(const PortPaintParams *p, PaintStyle *style);
void paint_decode_style(const PaintStyle *style, PortPaintParams *p);

#include <SDL3/SDL.h>

#define PAINT_MAX_RULES 96

typedef struct {
    int used;
    PortPaintRuleInfo info;
    PortPaintParams params;
    unsigned gear[30]; /* 0 follows body, otherwise 0x01RRGGBB per attachment */
    int pack;
} PaintRule;

enum { FILE_ROOT, FILE_RULE, FILE_PRESETS, FILE_UNKNOWN };

typedef struct {
    char text[1024];
    char *key, *value;
    int section, header;
} PaintLine;

extern PaintRule rules[PAINT_MAX_RULES];
extern PaintRule env_rules[PAINT_MAX_RULES];
extern SDL_SpinLock rule_lock;
extern char *rules_document;
extern int rules_file_done, rules_file_writable;

void copy_model_name(char *dst, size_t cap, const char *src);
PaintRule *rule_find(PaintRule *table, int owner, const char *model);
int rule_apply_set(PaintRule *table, int owner, const char *model,
                   const char *spec, const char *resolved);

const char *paint_line(const char *line, PaintLine *p);
int resolve_rule(PaintRule *table, int owner, const char *model,
                 const char *spec, const char *document);
void rules_file_load(void);
int rules_file_save(const char *preset_name, const char *preset_spec);

#endif /* PAINT_INTERNAL_H */
