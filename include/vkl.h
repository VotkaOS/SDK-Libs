/* vkl.h - SDK-Libs header for VotkaOS plugins (API 1)
 *
 * A plugin is one C file that includes this header, declares itself with VKL_PLUGIN(...)
 * and defines  int vkl_main(const struct vk_api *vk, int argc, char **argv).
 * Build it with ./vkl-build.sh. The result is NAME.vkl (max 4096 bytes).
 */
#ifndef VKL_H
#define VKL_H

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

#define VKL_API   1u
#define VKL_MAGIC 0x314C4B56u                          /* "VKL1" */
#define VK_VER(a, b, c) (((u32)(a) << 16) | ((u32)(b) << 8) | (u32)(c))

/* key codes returned by getkey()/pollkey(); letters and digits come as plain ASCII */
enum { K_UP = 256, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_DEL, K_CTRL = 512 };   /* Ctrl+C = K_CTRL + 'c' */

/* screen is 80x25; colors are VGA attributes (0x0A = light green on black) */
#define SCREEN_W 80
#define SCREEN_H 25

struct vk_api {
    u32 api, os;                                       /* API version, VotkaOS version (VK_VER) */
    void (*print)(const char *s);
    void (*putc)(char c);
    void (*printn)(int n);
    void (*setcolor)(u8 attr);
    void (*clear)(void);
    int  (*getkey)(void);                              /* waits for a key */
    int  (*pollkey)(void);                             /* 0 if no key is waiting */
    void (*ask)(const char *prompt, char *out, int max, int hide);
    int  (*fread)(const char *path, char *buf, int max);               /* bytes read, or -1; buf is NUL-terminated */
    int  (*fwrite)(const char *path, const char *buf, int len, int append);   /* 0 = ok, -1 = failed (files are max 4095 bytes) */
    int  (*fexists)(const char *path);                 /* 0 = no, 1 = file, 2 = directory */
    int  (*seconds)(void);                             /* seconds since midnight (changes once per second) */
    void (*sleep)(int sec);
    void (*cell)(int x, int y, char c, u8 attr);       /* write straight to the screen */
};

struct vkl_header {
    u32 magic, api;
    char name[16];
    u32 version;
    u32 min_os;
    u32 entry;
    char desc[48];
    u32 reserved[3];
};

/* VKL_PLUGIN("name", VK_VER(1,0,0), VK_VER(0,4,1), "one line about it");
 * name: a-z 0-9 - _  (max 15)  = the command the user types.  min_os: oldest VotkaOS that can run it. */
int vkl_main(const struct vk_api *vk, int argc, char **argv);
#ifdef VKL_SIM   /* host simulator (tools/vkl-sim.sh): no binary header, runs on your PC */
#define VKL_PLUGIN(NAME, VERSION, MIN_OS, DESC) const char vkl_sim_name[] = NAME; const char vkl_sim_desc[] = DESC
#else
#define VKL_PLUGIN(NAME, VERSION, MIN_OS, DESC)                                              \
    const struct vkl_header vkl_hdr __attribute__((section(".vkhdr"), used)) = {            \
        VKL_MAGIC, VKL_API, NAME, VERSION, MIN_OS, (u32)(unsigned long)&vkl_main, DESC, {0, 0, 0} }
#endif

/* ---- small helpers (a plugin has no libc) ---- */
static inline int  vk_strlen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static inline int  vk_streq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static inline int  vk_atoi(const char *s) { int n = 0, neg = 0; if (*s == '-') { neg = 1; s++; } while (*s >= '0' && *s <= '9') n = n * 10 + *s++ - '0'; return neg ? -n : n; }

#ifndef VKL_SIM
/* gcc may turn loops and struct copies into calls to these, so a plugin must provide them */
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) __attribute__((weak));
void *memset(void *d, int c, __SIZE_TYPE__ n) __attribute__((weak));
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, __SIZE_TYPE__ n) { u8 *a = d; while (n--) *a++ = c; return d; }
#endif

#endif
