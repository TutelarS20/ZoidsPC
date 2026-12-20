#pragma once
#ifdef __cplusplus
extern "C" {
#endif

char *port_garage_help(void);
const char *port_model_label(const char *text, char *out, int capacity);
int port_is_story_line(const char *src);
void port_story_nameplate(int side, const char *name);
const char *port_story_body(const char *line);
void port_locale_init_ui(void);
void port_locale_init(void);
int port_locale_count(void);
const char *port_locale_code_at(int index);
const char *port_locale_name_at(int index);
void port_locale_set(const char *code);
const char *port_locale_code(void);
const char *port_locale_name(void);
int port_locale_step(int direction);
const char *port_tr(const char *key);
void port_locale_menu(const unsigned int *offsets, int count, const unsigned char *data, int size);
void port_locale_map(const void *base, int mode, int number);
const char *port_campaign_text(const char *src);
const char *port_translation(const char *key);
const char *port_detail_translation(int kind, int id);
const char *port_tutorial_text(int page);
void port_disc_name(char *out, int capacity, const char *kind, int id, const char *source, const char *fallback);
const char *port_name_translation(const char *kind, int id, const char *source, const char *fallback);
void port_disc_text(char *out, int capacity, const char *src, int limit);
void port_menu_text(char *out, int capacity, const char *src);

#ifdef __cplusplus
}
#endif
