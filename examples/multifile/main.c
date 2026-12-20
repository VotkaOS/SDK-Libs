/* build:  ./vkl-build.sh examples/multifile/main.c examples/multifile/squares.c -o squares.vkl
 * Two .c files become ONE plugin. Put shared code in its own file when your plugin grows. */
#include "vkx.h"
#include "squares.h"

VKL_PLUGIN("squares", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "squares N: prints 1..N squared");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);
    int n = argc > 1 ? vk_atoi(argv[1]) : 5;
    if (n < 1 || n > 40) { vkx_printf("usage: squares N   (1..40)\n"); return 1; }
    for (int i = 1; i <= n; i++) vkx_printf("%2d^2 = %4d\n", i, square(i));
    return 0;
}
