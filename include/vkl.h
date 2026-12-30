/* vkl.h - SDK-Libs header for VotkaOS plugins (API 1, 2 and 3)
 *
 * A plugin is one C file that includes this header, declares itself with VKL_PLUGIN(...)
 * and defines  int vkl_main(const struct vk_api *vk, int argc, char **argv).
 * Build it with ./vkl-build.sh (Windows: python vkl-build.py). The result is NAME.vkl.
 *
 *   API 1 (default)      VotkaOS 0.4.1 and newer: max 4096 bytes, 64 KB of memory
 *   #define VKL_API 2    before the include: VotkaOS 0.7.0 and newer: max 64 KB, 768 KB of memory,
 *                        network, folders, shell commands, graphics, mouse, sound
 *   #define VKL_API 3    VotkaOS 0.8.0 and newer: max 128 KB, true color video (1024x768 and others),
 *                        all the free memory, mouse wheel
 */
#ifndef VKL_H
#define VKL_H

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;

#ifndef VKL_API
#define VKL_API   1
#endif
#define VKL_MAGIC 0x314C4B56u                          /* "VKL1" */
#define VK_VER(a, b, c) (((u32)(a) << 16) | ((u32)(b) << 8) | (u32)(c))

/* key codes returned by getkey()/pollkey(); letters and digits come as plain ASCII */
enum { K_UP = 256, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_DEL, K_PGUP, K_PGDN, K_CTRL = 512 };   /* Ctrl+C = K_CTRL + 'c' */

/* screen is 80x25; colors are VGA attributes (0x0A = light green on black) */
#define SCREEN_W 80
#define SCREEN_H 25

#if VKL_API >= 2
#define VKH_PARTIAL  1                                 /* keep the start of a too big answer instead of failing */
#define VKH_NOFOLLOW 2                                 /* do not follow redirects, report the 3xx status */
struct vk_http {                                       /* fill with zeros first, then set what you need */
    const char *url, *method;                          /* http:// or https:// ; method 0 = "GET" */
    const char *headers;                               /* extra lines, each ending with \r\n, or 0 */
    const char *body; int body_len;                    /* for POST and PUT */
    char *out; int max;                                /* the answer goes here (not NUL-terminated) */
    char *head; int head_max;                          /* the header lines of the answer, or 0 */
    int flags;
    int (*progress)(int bytes);                        /* called while loading, return 1 to cancel; or 0 */
    int len, status, truncated;                        /* results: bytes in out, 200 / 404 ..., 1 = cut */
};
struct vk_time { int year, mon, day, h, m, s; };
struct vk_file { char name[32]; int size, isdir, mode; struct vk_time time; };
struct vk_mouse { int x, y, buttons; };                /* 320x200; text cell = x / 4, y / 8; buttons: 1 left, 2 right, 4 middle */
enum { VK_USER, VK_HOST, VK_CWD };                     /* for env() */
#if VKL_API >= 3
struct vk_video { int w, h, pitch; u32 *pixels; };     /* pitch: bytes per row; a pixel is 0x00RRGGBB */
struct vk_pointer { int dx, dy, wheel, buttons; };     /* movement since the last call; wheel < 0 = up */
#endif
#define VK_RGB(r, g, b) ((u8)(((r) & 0xE0) | (((g) & 0xE0) >> 3) | ((b) >> 6)))    /* 0-255 each, default palette */
#endif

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
#if VKL_API >= 2
    /* network: functions returning const char * give 0 when it worked, otherwise the error text */
    const char *(*http)(struct vk_http *r);
    const char *(*tcp_open)(const char *host, int port);                  /* one connection at a time, http() uses it too */
    const char *(*tcp_send)(const void *data, int len);
    int  (*tcp_recv)(void *buf, int max, int wait_ms);                    /* bytes, 0 = nothing yet, -1 = closed */
    void (*tcp_close)(void);
    /* files */
    int  (*readdir)(const char *path, int index, struct vk_file *out);    /* 1 = ok, 0 = no more; sorted by name */
    int  (*stat)(const char *path, struct vk_file *out);                  /* 1 = ok, 0 = does not exist */
    int  (*remove)(const char *path);                                     /* file or empty folder; 0 = ok, -1 = failed */
    int  (*mkdir)(const char *path);                                      /* 0 = ok, -1 = failed */
    int  (*rename)(const char *from, const char *to);                     /* also moves; 0 = ok, -1 = failed */
    void (*sync)(void);                                                   /* save to disk now, not only when the plugin ends */
    /* system */
    int  (*run)(const char *command, char *out, int max);                 /* shell line; out 0 = to the screen; status, 0 = fine */
    const char *(*env)(int what);                                         /* VK_USER VK_HOST VK_CWD */
    u32  (*ms)(void);                                                     /* milliseconds; call it at least every 50 ms */
    void (*wait)(int ms);
    void (*now)(struct vk_time *out);
    u32  (*random)(void);
    void (*gotoxy)(int x, int y);                                         /* text cursor */
    int  (*getcell)(int x, int y);                                        /* character | color << 8 */
    /* graphics (320x200, 256 colors), mouse, sound */
    int  (*gfx)(int on);                                                  /* 1 = graphics, 0 = back to text */
    void (*present)(const u8 *pixels);                                    /* show 64000 bytes, one per pixel */
    void (*palette)(int first, int count, const u8 *rgb);                 /* 3 bytes per color, 0-255 */
    const u8 *(*font)(void);                                              /* 256 letters, 32 bytes each, first 16 used, 8 pixels wide */
    int  (*mouse)(struct vk_mouse *out);                                  /* 0 = no mouse; the first call switches it on */
    void (*beep)(int hz, int ms);                                         /* hz 0 = silence */
#endif
#if VKL_API >= 3
    int  (*video)(struct vk_video *v);                                    /* set w and h first; 0 = card not supported; w = 0: back to text */
    void *(*memory)(int *size);                                           /* free memory of the machine, for this run of the plugin */
    int  (*pointer)(struct vk_pointer *p);                                /* raw mouse; 0 = no mouse */
    int  (*sysmouse)(int on, int speed);                                  /* mouse in the shell: 1 on, 0 off, -1 ask; on | speed << 1, -1 = no mouse */
#endif
};

struct vkl_header {
    u32 magic, api;
    char name[16];
    u32 version;
    u32 min_os;
    u32 entry;
    char desc[48];
    u32 end;                                           /* API 2: address after the last byte of the file */
    u32 reserved[2];
};

/* VKL_PLUGIN("name", VK_VER(1,0,0), VK_VER(0,4,1), "one line about it");
 * name: a-z 0-9 - _  (max 15)  = the command the user types.  min_os: oldest VotkaOS that can run it. */
int vkl_main(const struct vk_api *vk, int argc, char **argv);
#if VKL_API >= 2 && !defined(VKL_SIM)
extern const char vkl_file_end[];                      /* from vkl.ld */
#define VKL_END  (u32)(unsigned long)vkl_file_end
#define VKL_MARK const char vkl_api2_mark __attribute__((section(".vkmark"), used)) = 2;    /* vkl.ld: load at 0x700000 */
#else
#define VKL_END  0
#define VKL_MARK
#endif
#ifdef VKL_SIM   /* host simulator (tools/vkl-sim.sh): no binary header, runs on your PC */
#define VKL_PLUGIN(NAME, VERSION, MIN_OS, DESC) const char vkl_sim_name[] = NAME; const char vkl_sim_desc[] = DESC
#else
#define VKL_PLUGIN(NAME, VERSION, MIN_OS, DESC)                                              \
    VKL_MARK const struct vkl_header vkl_hdr __attribute__((section(".vkhdr"), used)) = {            \
        VKL_MAGIC, VKL_API, NAME, VERSION, MIN_OS, (u32)(unsigned long)&vkl_main, DESC, VKL_END, {0, 0} }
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
