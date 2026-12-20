/* Host-only self test of vkx.h: compares vkx_snprintf with the real snprintf and checks the arena and random helpers.
 * run:  tools/vkl-sim.sh tests/vkx_selftest.c       (exit code 0 = all good) */
#ifndef VKL_SIM
#error "this test only runs in the simulator: tools/vkl-sim.sh tests/vkx_selftest.c"
#endif
#include "vkx.h"

VKL_PLUGIN("selftest", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "vkx.h self test");

static int fails, checks;
#define FMT(f, ...) do { char a[64], b[64]; checks++; \
    int ra = vkx_snprintf(a, sizeof a, f, __VA_ARGS__); int rb = snprintf(b, sizeof b, f, __VA_ARGS__); \
    if (strcmp(a, b) || ra != rb) { fails++; printf("FAIL %-10s vkx='%s'(%d)  libc='%s'(%d)\n", f, a, ra, b, rb); } } while (0)
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);
    FMT("%d", 0); FMT("%d", 42); FMT("%d", -42); FMT("%d", 2147483647); FMT("%d", (int)-2147483647 - 1);
    FMT("%u", 4000000000u); FMT("%x", 255u); FMT("%X", 48879u); FMT("%x", 0u); FMT("%x", 0xFFFFFFFFu);
    FMT("%5d", 42); FMT("%-5d|", 42); FMT("%05d", 42); FMT("%05d", -42); FMT("%2d", 12345); FMT("%02x", 5u);
    FMT("%s", "hi"); FMT("%5s", "hi"); FMT("%-5s|", "hi"); FMT("%s", ""); FMT("%c%c", 'o', 'k');
    FMT("100%%%s", ""); FMT("a%db%sc", 7, "X"); FMT("%08x", 0xBEEFu);

    char s[8];
    CHECK(vkx_snprintf(s, sizeof s, "%s", "abcdefghij") == 10); CHECK(vkx_cmp(s, "abcdefg") == 0);   /* truncated + NUL */
    CHECK(vkx_snprintf(s, 1, "%s", "abc") == 3 && s[0] == 0);
    vkx_copy(s, "0123456789", sizeof s); CHECK(vkx_cmp(s, "0123456") == 0);

    int v = 0;
    CHECK(vkx_parse("123x", &v) && v == 123); CHECK(vkx_parse("-7", &v) && v == -7); CHECK(vkx_parse("+9", &v) && v == 9);
    CHECK(vkx_parse("x1", &v) == 0); CHECK(vkx_parse("-", &v) == 0);
    CHECK(vkx_find("hello world", "o w") != 0); CHECK(vkx_find("hello", "xyz") == 0); CHECK(vkx_starts("todo add", "todo"));
    CHECK(vkx_cmp("a", "b") < 0 && vkx_cmp("b", "a") > 0 && vkx_cmp("a", "a") == 0);
    CHECK(vkx_lower('Q') == 'q' && vkx_upper('q') == 'Q' && vkx_upper('1') == '1');

    u32 m0 = vkx_mark();
    char *a = vkx_alloc(100); char *b = vkx_alloc(10);
    CHECK(a && b && b >= a + 100); a[0] = 'x'; vkx_release(m0);
    char *c = vkx_alloc(100); CHECK(c == a && c[0] == 0);                    /* reused and zeroed again */
    CHECK(vkx_alloc(VKX_ARENA_SIZE) == 0);                                   /* too big -> 0, not a crash */
    vkx_release(0); CHECK(vkx_free_bytes() == VKX_ARENA_SIZE);

    vkx_srand(12345); int lo = 1000, hi = -1000;
    for (int i = 0; i < 20000; i++) { int r = vkx_rand_range(-3, 3); if (r < lo) lo = r; if (r > hi) hi = r; }
    CHECK(lo == -3 && hi == 3);

    vkx_cell(-1, 0, 'x', 7); vkx_cell(80, 0, 'x', 7); vkx_cell(0, 25, 'x', 7);   /* clipped: no warning from the simulator */

    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
