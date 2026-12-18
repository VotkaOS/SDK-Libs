/* countdown N  - counts down N seconds (uses seconds, printn, pollkey; Ctrl+C stops) */
#include "vkl.h"

VKL_PLUGIN("countdown", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "countdown N: counts down N seconds");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    int n = argc > 1 ? vk_atoi(argv[1]) : 5;
    if (n < 1 || n > 3600) { vk->print("usage: countdown SECONDS (1-3600)\n"); return 1; }
    for (; n > 0; n--) {
        vk->printn(n); vk->print("... ");
        int start = vk->seconds();
        while (vk->seconds() == start) {                /* wait one second, but stay responsive to Ctrl+C */
            if (vk->pollkey() == K_CTRL + 'c') { vk->print("\nstopped\n"); return 1; }
        }
    }
    vk->print("\nGO!\n");
    return 0;
}
