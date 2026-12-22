#pragma once
/* Text-only configuration migration. No Vita dependencies; host-tested. */
#define GF_DEFAULT_RANK {7, 4, 2, 1, 0, 6, 5, 3, 8, 9, 10, 11}
#define GF_MAX_FOLDERS 48
#define GF_DEFAULT_ORDER "4327165089:;"
typedef int (*GfPlatform)(const char *id, void *context);
/* Return output length, or -1 for invalid input / insufficient room. */
int gf_settings(const char *src, char *out, int cap);
int gf_categories(const char *src, char *out, int cap, GfPlatform platform, void *ctx);
int gf_state(const char *src, char *out, int cap, GfPlatform platform, void *ctx);
