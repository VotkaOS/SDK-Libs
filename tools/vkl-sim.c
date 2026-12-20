/* vkl-sim.c - runs a plugin on your own computer (Linux, macOS, WSL) without booting VotkaOS.
 * Not part of a plugin. Use it through tools/vkl-sim.sh:   tools/vkl-sim.sh examples/calc.c 2 + 3
 *
 * What it fakes:  print/putc/printn -> your terminal,  getkey/ask -> stdin (EOF = Ctrl+C),
 *                 files -> a folder (VKL_HOME, default ./vkl-home; "~/x" is VKL_HOME/x), files max 4095 bytes,
 *                 cell() -> a 80x25 screen that is printed when the plugin ends,  pollkey() -> always "no key".
 * What it can NOT check: the 4096-byte / 64 KB limits and kernel-mode crashes. Build with vkl-build.sh for that.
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
#include PLUGIN

static char sim_screen[SCREEN_H][SCREEN_W];
static int  sim_screen_used;

static void sim_print(const char *s) { fputs(s, stdout); }
static void sim_putc(char c) { putchar(c); }
static void sim_printn(int n) { printf("%d", n); }
static void sim_setcolor(u8 a) { (void)a; }
static void sim_clear(void) { if (isatty(1)) fputs("\033[2J\033[H", stdout); else puts("--- clear ---"); }
static int  sim_getkey(void) { int c = getchar(); return c == EOF ? K_CTRL + 'c' : c; }
static int  sim_pollkey(void) { return 0; }
static void sim_ask(const char *prompt, char *out, int max, int hide) {
    (void)hide;
    fputs(prompt, stdout); fflush(stdout);
    if (!fgets(out, max, stdin)) { out[0] = 0; return; }
    out[strcspn(out, "\n")] = 0;
}
static void sim_path(const char *p, char *dst, size_t n) {
    const char *home = getenv("VKL_HOME");
    if (!home) home = "./vkl-home";
    mkdir(home, 0755);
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

int main(int argc, char **argv) {
    static const struct vk_api api = {
        1, VK_VER(0, 4, 1), sim_print, sim_putc, sim_printn, sim_setcolor, sim_clear, sim_getkey, sim_pollkey,
        sim_ask, sim_fread, sim_fwrite, sim_fexists, sim_seconds, sim_sleep, sim_cell };
    argv[0] = (char *)vkl_sim_name;
    int rc = vkl_main(&api, argc, argv);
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
