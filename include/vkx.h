/* vkx.h - optional helpers on top of vkl.h (no libc needed, no kernel changes, still API 1)
 *
 *   #include "vkx.h"                       // includes vkl.h too
 *   int vkl_main(const struct vk_api *vk, int argc, char **argv) {
 *       VKX_INIT(vk);                      // do this first
 *       vkx_printf("%s has %d items\n", "list", 3);
 *   }
 *
 * Everything here is `static inline`: what you do not use is NOT compiled in, so it costs
 * no bytes of your 4096-byte .vkl file. Memory-hungry parts (arena) only use RAM if you call them.
 */
#ifndef VKX_H
#define VKX_H
#include "vkl.h"

typedef __builtin_va_list vkx_va;

/* the api pointer, so helpers like printf do not need it passed in every time */
static const struct vk_api *vkx_vk __attribute__((unused));
#define VKX_INIT(vk) (vkx_vk = (vk))

/* ---------------------------------------------------------------- characters / strings */
static inline int vkx_isdigit(int c) { return c >= '0' && c <= '9'; }
static inline int vkx_isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static inline int vkx_isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
static inline int vkx_lower(int c)   { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static inline int vkx_upper(int c)   { return (c >= 'a' && c <= 'z') ? c - 32 : c; }

/* safe copy: always NUL-terminates, never writes more than max bytes. returns d */
static inline char *vkx_copy(char *d, const char *s, int max) {
    int i = 0;
    if (max <= 0) return d;
    for (; s[i] && i < max - 1; i++) d[i] = s[i];
    d[i] = 0;
    return d;
}
static inline int vkx_cmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (u8)*a - (u8)*b; }
static inline int vkx_starts(const char *s, const char *prefix) { while (*prefix) if (*s++ != *prefix++) return 0; return 1; }
/* first place where `needle` appears in `hay`, or 0 */
static inline const char *vkx_find(const char *hay, const char *needle) {
    for (;; hay++) { if (vkx_starts(hay, needle)) return hay; if (!*hay) return 0; }
}
static inline const char *vkx_skip(const char *s) { while (vkx_isspace(*s)) s++; return s; }

/* parse an int (optional -/+ sign). returns the pointer after the number, or 0 if there is none */
static inline const char *vkx_parse(const char *s, int *out) {
    int neg = 0, n = 0;
    if (*s == '-' || *s == '+') neg = (*s++ == '-');
    if (!vkx_isdigit(*s)) return 0;
    while (vkx_isdigit(*s)) n = n * 10 + (*s++ - '0');
    *out = neg ? -n : n;
    return s;
}

/* index of flag (like "-v") in argv, or 0 */
static inline int vkx_flag(int argc, char **argv, const char *flag) {
    for (int i = 1; i < argc; i++) if (vk_streq(argv[i], flag)) return i;
    return 0;
}

/* ---------------------------------------------------------------- printf */
/* supports: %s %c %d %u %x %X %%  with  -  0  and a width, e.g. %-8s %05d %2x */
struct vkx__out { char *buf; int n, max; };
static inline void vkx__put(struct vkx__out *o, char c) {
    if (!o->buf) vkx_vk->putc(c);
    else if (o->n < o->max - 1) o->buf[o->n] = c;
    o->n++;
}
static inline void vkx__vfmt(struct vkx__out *o, const char *f, vkx_va ap) {
    for (; *f; f++) {
        if (*f != '%') { vkx__put(o, *f); continue; }
        int left = 0, zero = 0, w = 0, neg = 0, len = 0, num = 0;
        char t[12], tmp[12];
        const char *s = t;
        f++;
        for (;; f++) { if (*f == '-') left = 1; else if (*f == '0') zero = 1; else break; }
        while (vkx_isdigit(*f)) w = w * 10 + (*f++ - '0');
        if (*f == 'l') f++;
        char c = *f;
        if (c == 's') {
            s = __builtin_va_arg(ap, const char *);
            if (!s) s = "(null)";
            len = vk_strlen(s);
        } else if (c == 'c') {
            t[0] = (char)__builtin_va_arg(ap, int); len = 1;
        } else if (c == 'd' || c == 'u' || c == 'x' || c == 'X') {
            u32 v = __builtin_va_arg(ap, u32);
            u32 base = (c == 'd' || c == 'u') ? 10 : 16;
            int i = 12;
            if (c == 'd' && (int)v < 0) { neg = 1; v = 0u - v; }
            do { u32 d = v % base; tmp[--i] = d < 10 ? '0' + d : (c == 'X' ? 'A' : 'a') + d - 10; v /= base; } while (v);
            s = tmp + i; len = 12 - i; num = 1;
        } else if (c == '%') {
            t[0] = '%'; len = 1;
        } else {
            if (!c) break;                                   /* "%" at the very end */
            t[0] = '?'; len = 1;
        }
        int pad = w > len + neg ? w - len - neg : 0;
        if (!left && !(zero && num)) while (pad-- > 0) vkx__put(o, ' ');
        if (neg) vkx__put(o, '-');
        if (!left && zero && num) while (pad-- > 0) vkx__put(o, '0');
        for (int i = 0; i < len; i++) vkx__put(o, s[i]);
        if (left) while (pad-- > 0) vkx__put(o, ' ');
    }
}
/* print to the screen (works with the shell's | and > too). returns the number of characters */
static inline int vkx_printf(const char *f, ...) __attribute__((format(printf, 1, 2)));
static inline int vkx_printf(const char *f, ...) {
    struct vkx__out o = { 0, 0, 0 };
    vkx_va ap; __builtin_va_start(ap, f);
    vkx__vfmt(&o, f, ap);
    __builtin_va_end(ap);
    return o.n;
}
/* format into a buffer (always NUL-terminated). returns the length it WOULD have, like C */
static inline int vkx_snprintf(char *buf, int max, const char *f, ...) __attribute__((format(printf, 3, 4)));
static inline int vkx_snprintf(char *buf, int max, const char *f, ...) {
    struct vkx__out o = { buf, 0, max };
    vkx_va ap; __builtin_va_start(ap, f);
    vkx__vfmt(&o, f, ap);
    __builtin_va_end(ap);
    if (max > 0) buf[o.n < max - 1 ? o.n : max - 1] = 0;
    return o.n;
}

/* ---------------------------------------------------------------- memory: arena (bump allocator) */
/* No malloc in VotkaOS plugins, so: grab pieces from one static pool. Pieces are zeroed.
 * You can free everything at once (vkx_release(0)) or back to a mark. Change the size with
 * #define VKX_ARENA_SIZE 16384 before including this file. Total plugin RAM is 64 KB. */
#ifndef VKX_ARENA_SIZE
#define VKX_ARENA_SIZE 8192
#endif
struct vkx__arena { u32 used; char mem[VKX_ARENA_SIZE] __attribute__((aligned(8))); };
static inline struct vkx__arena *vkx__arena_get(void) { static struct vkx__arena a; return &a; }
static inline void *vkx_alloc(int n) {
    struct vkx__arena *a = vkx__arena_get();
    n = (n + 7) & ~7;
    if (n <= 0 || (u32)n > VKX_ARENA_SIZE - a->used) return 0;     /* out of memory */
    void *p = a->mem + a->used;
    a->used += n;
    __builtin_memset(p, 0, n);
    return p;
}
static inline u32  vkx_mark(void)       { return vkx__arena_get()->used; }
static inline void vkx_release(u32 mark) { vkx__arena_get()->used = mark; }
static inline int  vkx_free_bytes(void)  { return (int)(VKX_ARENA_SIZE - vkx__arena_get()->used); }

/* ---------------------------------------------------------------- random numbers */
static inline u32 *vkx__rs(void) { static u32 s; return &s; }
static inline void vkx_srand(u32 seed) { *vkx__rs() = seed ? seed : 0x9E3779B9u; }
/* xorshift32. If you never called vkx_srand it is seeded from the clock (changes once per second) */
static inline u32 vkx_rand(void) {
    u32 *s = vkx__rs(), x = *s;
    if (!x) x = (u32)vkx_vk->seconds() * 2654435761u + 1u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}
static inline int vkx_rand_range(int lo, int hi) { return lo + (int)(vkx_rand() % (u32)(hi - lo + 1)); }   /* lo..hi */

/* ---------------------------------------------------------------- screen */
/* these clip to the 80x25 screen, so a wrong x/y cannot scribble on other memory */
static inline void vkx_cell(int x, int y, char c, u8 attr) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) vkx_vk->cell(x, y, c, attr);
}
static inline void vkx_text(int x, int y, const char *s, u8 attr) { for (; *s; s++, x++) vkx_cell(x, y, *s, attr); }
static inline void vkx_fill(int x, int y, int w, int h, char c, u8 attr) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) vkx_cell(x + i, y + j, c, attr);
}
/* simple ASCII frame:  +----+ */
static inline void vkx_box(int x, int y, int w, int h, u8 attr) {
    for (int i = 1; i < w - 1; i++) { vkx_cell(x + i, y, '-', attr); vkx_cell(x + i, y + h - 1, '-', attr); }
    for (int j = 1; j < h - 1; j++) { vkx_cell(x, y + j, '|', attr); vkx_cell(x + w - 1, y + j, '|', attr); }
    vkx_cell(x, y, '+', attr); vkx_cell(x + w - 1, y, '+', attr);
    vkx_cell(x, y + h - 1, '+', attr); vkx_cell(x + w - 1, y + h - 1, '+', attr);
}

/* ---------------------------------------------------------------- input / time / files */
/* wait n seconds. returns 1 if the user pressed Ctrl+C, else 0 */
static inline int vkx_wait(int n) {
    while (n-- > 0) {
        int t = vkx_vk->seconds();
        while (vkx_vk->seconds() == t) if (vkx_vk->pollkey() == K_CTRL + 'c') return 1;
    }
    return 0;
}
/* asks a question, returns 1 for y/Y */
static inline int vkx_yesno(const char *prompt) {
    char b[8];
    vkx_vk->ask(prompt, b, sizeof b, 0);
    return b[0] == 'y' || b[0] == 'Y';
}
/* read a whole file (max 4095 bytes) into the arena. returns the text (NUL-terminated) or 0 */
static inline char *vkx_slurp(const char *path, int *len) {
    char *b = vkx_alloc(4096);
    if (!b) return 0;
    int n = vkx_vk->fread(path, b, 4096);
    if (n < 0) { vkx_release((u32)((b - vkx__arena_get()->mem))); return 0; }
    if (len) *len = n;
    return b;
}

#endif
