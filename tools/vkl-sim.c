/* vkl-sim.c - runs a plugin on your own computer (Linux, macOS, WSL) without booting VotkaOS.
 * Not part of a plugin. Use it through tools/vkl-sim.sh:   tools/vkl-sim.sh examples/calc.c 2 + 3
 *
 * What it fakes:  print/putc/printn -> your terminal,  getkey/ask -> stdin (EOF = Ctrl+C),
 *                 files -> a folder (VKL_HOME, default ./vkl-home; "~/x" is VKL_HOME/x), files max 4095 bytes,
 *                 cell() -> a 80x25 screen that is printed when the plugin ends,  pollkey() -> the text in the variable VKL_KEYS.
 *                 API 2: http() uses the "curl" program, run() your own shell, graphics are saved as sim-frame.ppm,
 *                 there is no mouse, no sound and no raw TCP. API 3: memory() is 64 MB, the video picture is saved as
 *                 sim-video.ppm when the plugin ends or switches back to text.
 * What it can NOT check: the size and memory limits and kernel-mode crashes. Build with vkl-build.sh for that.
 */
#ifndef VKL_SIM
#define VKL_SIM
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define sim_md(p) _mkdir(p)
#define sleep(s) Sleep((s) * 1000)
#define popen _popen
#define pclose _pclose
#define RD "rb"
#else
#define RD "r"
#define sim_md(p) mkdir(p, 0755)
#endif
#include PLUGIN

static char sim_screen[SCREEN_H][SCREEN_W];
static int  sim_screen_used;

static void sim_print(const char *s) { fputs(s, stdout); }
static void sim_putc(char c) { putchar(c); }
static void sim_printn(int n) { printf("%d", n); }
static void sim_setcolor(u8 a) { (void)a; }
static void sim_clear(void) { if (isatty(1)) fputs("\033[2J\033[H", stdout); else puts("--- clear ---"); }
static int  sim_getkey(void) { int c = getchar(); return c == EOF ? K_CTRL + 'c' : c; }
/* keys for pollkey: the text in VKL_KEYS, ~ waits one second; Ctrl+C when it is used up */
static int  sim_pollkey(void) {
    static const char *k; static time_t until; static int polls;
    if (!k) k = getenv("VKL_KEYS");
    if (!k) return 0;
    if (until && time(0) < until) return 0;
    until = 0;
    if (++polls % 4) return 0;
    if (*k == '~') { k++; until = time(0) + 1; return 0; }
    return *k ? *k++ : K_CTRL + 'c';
}
static void sim_ask(const char *prompt, char *out, int max, int hide) {
    (void)hide;
    fputs(prompt, stdout); fflush(stdout);
    if (!fgets(out, max, stdin)) { out[0] = 0; return; }
    out[strcspn(out, "\n")] = 0;
}
static void sim_path(const char *p, char *dst, size_t n) {
    const char *home = getenv("VKL_HOME");
    if (!home) home = "./vkl-home";
    sim_md(home);
    if (p[0] == '~') p++;
    while (*p == '/') p++;
    snprintf(dst, n, "%s/%s", home, p);
}
static int sim_fread(const char *path, char *buf, int max) {
    char f[512]; sim_path(path, f, sizeof f);
    FILE *fp = fopen(f, "rb");
    if (!fp) return -1;
    int n = (int)fread(buf, 1, max > 0 ? max - 1 : 0, fp);
    fclose(fp);
    if (max > 0) buf[n] = 0;
    return n;
}
static int sim_fwrite(const char *path, const char *buf, int len, int append) {
    char f[512]; sim_path(path, f, sizeof f);
    long old = 0;
    if (append) { struct stat st; if (stat(f, &st) == 0) old = st.st_size; }
    if (old + len > 4095) return -1;                           /* VotkaOS files are at most 4095 bytes */
    FILE *fp = fopen(f, append ? "ab" : "wb");
    if (!fp) return -1;
    fwrite(buf, 1, len, fp);
    fclose(fp);
    return 0;
}
static int sim_fexists(const char *path) {
    char f[512]; struct stat st; sim_path(path, f, sizeof f);
    if (stat(f, &st) != 0) return 0;
    return S_ISDIR(st.st_mode) ? 2 : 1;
}
static int  sim_seconds(void) { time_t t = time(0); struct tm *m = localtime(&t); return m->tm_hour * 3600 + m->tm_min * 60 + m->tm_sec; }
static void sim_sleep(int s) { fflush(stdout); sleep(s); }
static void sim_cell(int x, int y, char c, u8 attr) {
    (void)attr;
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) { fprintf(stderr, "[sim] WARNING: cell(%d,%d) is outside the screen\n", x, y); return; }
    sim_screen[y][x] = c; sim_screen_used = 1;
}

#if VKL_API >= 2
static u32 sim_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (u32)(t.tv_sec * 1000u + t.tv_nsec / 1000000); }
static void sim_wait(int n) { u32 s = sim_ms(); fflush(stdout); while (n > 0 && sim_ms() - s < (u32)n) ; }
/* only plain links go to the command line of curl */
static const char *sim_http(struct vk_http *r) {
    static char cmd[4096], buf[1 << 20]; int n = 0, he = 0;
    if (strncmp(r->url, "http://", 7) && strncmp(r->url, "https://", 8)) return "only http:// and https:// links work";
    for (const char *p = r->url; *p; p++) if (strchr("\"'`$\\ <>|^\n", *p)) return "bad link";
    snprintf(cmd, sizeof cmd, "curl -s -i -m 30 %s %s %s -X %s \"%s\"", r->flags & VKH_NOFOLLOW ? "" : "-L", r->headers ? "-H @sim-head.tmp" : "", r->body ? "--data-binary @sim-body.tmp" : "", r->method ? r->method : "GET", r->url);
    if (r->headers) { FILE *t = fopen("sim-head.tmp", "wb"); if (t) { fputs(r->headers, t); fclose(t); } }
    if (r->body) { FILE *t = fopen("sim-body.tmp", "wb"); if (t) { fwrite(r->body, 1, r->body_len, t); fclose(t); } }
    FILE *f = popen(cmd, RD); if (!f) return "curl did not start";
    n = (int)fread(buf, 1, sizeof buf - 1, f); pclose(f); buf[n] = 0;
    for (;;) {                                                     /* skip the headers of redirects */
        char *e = strstr(buf + he, "\r\n\r\n");
        if (strncmp(buf + he, "HTTP/", 5) || !e) break;
        char *sp = strchr(buf + he, ' '); r->status = sp ? atoi(sp + 1) : 0;
        if (r->head) snprintf(r->head, r->head_max, "%.*s", (int)(e + 4 - buf - he), buf + he);
        he = (int)(e + 4 - buf);
    }
    if (!he) return "no answer from the server";
    r->len = n - he; r->truncated = 0;
    if (r->len > r->max) { if (!(r->flags & VKH_PARTIAL)) return "file too big"; r->len = r->max; r->truncated = 1; }
    memcpy(r->out, buf + he, r->len);
    return 0;
}
static const char *sim_tcp_open(const char *h, int p) { (void)h; (void)p; return "no raw TCP in the simulator"; }
static const char *sim_tcp_send(const void *d, int n) { (void)d; (void)n; return "not connected"; }
static int  sim_tcp_recv(void *b, int m, int w) { (void)b; (void)m; (void)w; return -1; }
static void sim_none(void) { }
static int  sim_stat(const char *path, struct vk_file *o) {
    char f[512]; struct stat st; sim_path(path, f, sizeof f);
    if (stat(f, &st)) return 0;
    const char *b = strrchr(f, '/'); struct tm *t = localtime(&st.st_mtime);
    snprintf(o->name, sizeof o->name, "%.31s", b ? b + 1 : f); o->isdir = S_ISDIR(st.st_mode) != 0; o->size = o->isdir ? 0 : (int)st.st_size; o->mode = st.st_mode & 0777;
    o->time.year = t->tm_year + 1900; o->time.mon = t->tm_mon + 1; o->time.day = t->tm_mday; o->time.h = t->tm_hour; o->time.m = t->tm_min; o->time.s = t->tm_sec;
    return 1;
}
static int sim_cmp(const void *a, const void *b) { return strcmp(a, b); }
static int sim_readdir(const char *path, int i, struct vk_file *o) {
    static char names[128][32]; char f[512]; int n = 0; sim_path(path, f, sizeof f);
    DIR *d = opendir(f); if (!d) return 0;
    for (struct dirent *e; (e = readdir(d)) && n < 128; ) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) snprintf(names[n++], 32, "%.31s", e->d_name);
    closedir(d); qsort(names, n, 32, sim_cmp);
    if (i < 0 || i >= n) return 0;
    snprintf(f, sizeof f, "%.400s/%s", path, names[i]); return sim_stat(f, o);
}
static int sim_remove(const char *p) { char f[512]; sim_path(p, f, sizeof f); return remove(f) == 0 || rmdir(f) == 0 ? 0 : -1; }
static int sim_mkdir(const char *p) { char f[512]; sim_path(p, f, sizeof f); return sim_md(f) ? -1 : 0; }
static int sim_rename(const char *a, const char *b) { char f[512], g[512]; sim_path(a, f, sizeof f); sim_path(b, g, sizeof g); return rename(f, g) ? -1 : 0; }
static int sim_run(const char *c, char *out, int max) {
    fflush(stdout); if (!out) return system(c);
    FILE *f = popen(c, RD); if (!f) return -1;
    int n = (int)fread(out, 1, max - 1, f); out[n] = 0; return pclose(f);
}
static const char *sim_env(int w) { return w == VK_USER ? "user" : w == VK_HOST ? "sim" : w == VK_CWD ? "/" : ""; }
static void sim_now(struct vk_time *o) { time_t x = time(0); struct tm *t = localtime(&x); o->year = t->tm_year + 1900; o->mon = t->tm_mon + 1; o->day = t->tm_mday; o->h = t->tm_hour; o->m = t->tm_min; o->s = t->tm_sec; }
static u32  sim_random(void) { static int s; if (!s) { s = 1; srand((unsigned)time(0)); } return (u32)rand() << 16 ^ (u32)rand(); }
static void sim_gotoxy(int x, int y) { (void)x; (void)y; }
static int  sim_getcell(int x, int y) { return x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H ? 0 : (u8)sim_screen[y][x] | 0x0A00; }
static int  sim_gfx(int on) { (void)on; return 1; }
static void sim_present(const u8 *p) {
    FILE *f = fopen("sim-frame.ppm", "wb"); if (!f) return;
    fprintf(f, "P6 320 200 255\n");
    for (int i = 0; i < 64000; i++) { putc((p[i] >> 5) * 36, f); putc((p[i] >> 2 & 7) * 36, f); putc((p[i] & 3) * 85, f); }
    fclose(f);
}
static void sim_palette(int a, int n, const u8 *c) { (void)a; (void)n; (void)c; }
static const u8 *sim_font(void) { static u8 f[8192]; return f; }
static int  sim_mouse(struct vk_mouse *m) { (void)m; return 0; }
static void sim_beep(int hz, int n) { (void)hz; sim_wait(n); }
#endif
#if VKL_API >= 3
static u32 *sim_px; static int sim_w, sim_h;
static int sim_video(struct vk_video *v) {
    if (sim_px) {
        FILE *f = fopen("sim-video.ppm", "wb");
        if (f) { fprintf(f, "P6 %d %d 255\n", sim_w, sim_h); for (int i = 0; i < sim_w * sim_h; i++) { putc(sim_px[i] >> 16, f); putc(sim_px[i] >> 8, f); putc(sim_px[i], f); } fclose(f); }
        free(sim_px); sim_px = 0;
    }
    if (!v || !v->w) return 1;
    sim_w = v->w; sim_h = v->h; sim_px = calloc(v->w * v->h, 4); v->pitch = v->w * 4; v->pixels = sim_px; return sim_px != 0;
}
static void *sim_memory(int *size) { static void *m; if (!m) m = malloc(*size = 64 << 20); *size = 64 << 20; return m; }
static int sim_pointer(struct vk_pointer *p) { (void)p; return 0; }
static int sim_sysmouse(int on, int speed) { (void)on; (void)speed; return -1; }
#endif

int main(int argc, char **argv) {
    static const struct vk_api api = {
        VKL_API, VKL_API >= 3 ? VK_VER(0, 8, 0) : VKL_API >= 2 ? VK_VER(0, 7, 0) : VK_VER(0, 4, 1), sim_print, sim_putc, sim_printn, sim_setcolor, sim_clear, sim_getkey, sim_pollkey,
        sim_ask, sim_fread, sim_fwrite, sim_fexists, sim_seconds, sim_sleep, sim_cell,
#if VKL_API >= 2
        sim_http, sim_tcp_open, sim_tcp_send, sim_tcp_recv, sim_none, sim_readdir, sim_stat, sim_remove, sim_mkdir, sim_rename, sim_none,
        sim_run, sim_env, sim_ms, sim_wait, sim_now, sim_random, sim_gotoxy, sim_getcell,
        sim_gfx, sim_present, sim_palette, sim_font, sim_mouse, sim_beep,
#endif
#if VKL_API >= 3
        sim_video, sim_memory, sim_pointer, sim_sysmouse
#endif
    };
    argv[0] = (char *)vkl_sim_name;
    int rc = vkl_main(&api, argc, argv);
#if VKL_API >= 3
    sim_video(0);
#endif
    fflush(stdout);
    if (sim_screen_used) {
        fputs("\n[sim] screen (80x25):\n", stderr);
        for (int y = 0; y < SCREEN_H; y++) {
            int last = -1;
            for (int x = 0; x < SCREEN_W; x++) if (sim_screen[y][x] > ' ') last = x;
            for (int x = 0; x <= last; x++) fputc(sim_screen[y][x] ? sim_screen[y][x] : ' ', stderr);
            fputc('\n', stderr);
        }
    }
    fprintf(stderr, "[sim] %s exited with %d\n", vkl_sim_name, rc);
    return rc;
}
