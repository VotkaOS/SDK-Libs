/* Copy this file, rename it (the file name = the plugin name), then edit. */
#include "vkl.h"

/*        name (the command)  version          oldest VotkaOS      one line, plain ASCII  */
VKL_PLUGIN("myplugin",        VK_VER(1, 0, 0), VK_VER(0, 4, 1),    "what my plugin does");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    /* argv[0] is the plugin name, argv[1..] are what the user typed after it */
    vk->print("myplugin works!\n");
    return 0;
}
