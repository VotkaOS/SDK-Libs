/* guess [MAX]  - number guessing game (uses ask, setcolor, vkx_rand, vkx_printf). type q to quit */
#include "vkx.h"

VKL_PLUGIN("guess", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "guess [MAX]: guess the number");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);
    int max = argc > 1 ? vk_atoi(argv[1]) : 100;
    if (max < 2 || max > 100000) { vkx_printf("usage: guess [MAX]   (2..100000)\n"); return 1; }
    int secret = vkx_rand_range(1, max), tries = 0;
    char in[16];
    vk->setcolor(0x0B);
    vkx_printf("I picked a number from 1 to %d. Type q to give up.\n", max);
    vk->setcolor(0x07);
    for (;;) {
        int g;
        vk->ask("guess> ", in, sizeof in, 0);
        const char *s = vkx_skip(in);
        if (*s == 'q' || *s == 0) { vkx_printf("it was %d\n", secret); return 0; }
        if (!vkx_parse(s, &g)) { vkx_printf("type a number\n"); continue; }
        tries++;
        if (g == secret) break;
        vkx_printf(g < secret ? "higher\n" : "lower\n");
    }
    vk->setcolor(0x0A);
    vkx_printf("Correct! %d %s.\n", tries, tries == 1 ? "try" : "tries");
    vk->setcolor(0x07);
    return 0;
}
