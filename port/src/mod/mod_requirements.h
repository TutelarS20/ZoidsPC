#ifndef PORT_MOD_REQUIREMENTS_H
#define PORT_MOD_REQUIREMENTS_H
/* Numeric mod engine version, independent of the launcher release channel. */
#define PORT_MOD_ENGINE "1.0.0"
static inline int mod_version_number(const char *s)
{
    int version = 0;
    for (int field = 0; field < 3; ++field) {
        if (*s < '0' || *s > '9') return -1;
        int v = 0;
        while (*s >= '0' && *s <= '9') {
            v = v*10 + *s++ - '0';
            if (v > 999) return -1;
        }
        version = version * 1000 + v;
        if (!*s) return field == 0 ? version * 1000000 : field == 1 ? version * 1000 : version;
        if (*s++ != '.') return -1;
    }
    return -1;
}

static inline int mod_id_valid(int id)
{
    return id >= 0 && id < 300 && id != 143 && id != 197 && id != 198;
}

static inline int mod_dependency_name(const char *name)
{
    int n = 0;
    for (; name[n]; ++n) {
        char c = name[n];
        if (n >= 63 || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                         (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return n > 0;
}
#endif
