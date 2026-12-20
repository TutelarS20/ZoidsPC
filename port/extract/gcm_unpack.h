#ifndef GCM_UNPACK_H
#define GCM_UNPACK_H
#ifdef __ANDROID__
void import_progress(int phase, unsigned done, unsigned total);
char *import_disc_name(const char *sjis);
#endif

/* Creates dest; refuses to overwrite an existing directory. */
int gcm_unpack(const char *image, const char *dest);
/* Creates dest containing only the .adp files in numbered folders on the Japanese VS. II disc. */
int gcm_unpack_jp_voices(const char *image, const char *dest);

#endif
