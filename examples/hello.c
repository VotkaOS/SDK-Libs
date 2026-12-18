#include "vkl.h"

VKL_PLUGIN("hello", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "says hello");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    vk->setcolor(0x0B);
    vk->print("Hello from a VotkaOS plugin!\n");
    vk->setcolor(0x0A);
    if (argc > 1) { vk->print("Nice to meet you, "); vk->print(argv[1]); vk->print("\n"); }
    return 0;
}
