/* files.c - a small file manager: arrows, Enter opens a folder, D deletes, N makes a folder, Q quits   (API 2: folders) */
#define VKL_API 2
#include "vkx.h"

VKL_PLUGIN("files", VK_VER(1, 0, 0), VK_VER(0, 7, 0), "browse folders with the arrow keys");

static char path[256], sub[300];

static const char *join(const char *name) { vkx_snprintf(sub, sizeof sub, "%s%s%s", path, vk_streq(path, "/") ? "" : "/", name); return sub; }
static void up(void) {
    int n = vk_strlen(path);
    while (n > 1 && path[n - 1] != '/') n--;
    path[n > 1 ? n - 1 : 1] = 0;
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    struct vk_file f; int sel = 0, top = 0;
    VKX_INIT(vk);
    vkx_copy(path, vk->env(VK_CWD), sizeof path);
    for (;;) {
        int n = 0; while (vk->readdir(path, n, &f)) n++;
        if (sel >= n) sel = n - 1;
        if (sel < 0) sel = 0;
        if (sel < top) top = sel;
        if (sel > top + 20) top = sel - 20;
        vk->clear();
        vkx_text(0, 0, path, 0x70);
        for (int i = 0; i < 21 && vk->readdir(path, top + i, &f); i++) {
            char line[80];
            if (f.isdir) vkx_snprintf(line, sizeof line, " %-32s <folder> ", f.name);
            else vkx_snprintf(line, sizeof line, " %-32s %8d ", f.name, f.size);
            vkx_text(0, 2 + i, line, top + i == sel ? 0x1F : f.isdir ? 0x0B : 0x07);
        }
        vkx_text(0, 24, "Enter open   Backspace up   N new folder   D delete   Q quit", 0x70);
        int k = vk->getkey();
        if (k == 'q' || k == K_CTRL + 'c') break;
        if (k == K_UP) sel--;
        if (k == K_DOWN) sel++;
        if (k == '\b') { up(); sel = 0; }
        if (k == '\n' && n && vk->readdir(path, sel, &f) && f.isdir) { join(f.name); vkx_copy(path, sub, sizeof path); sel = 0; }
        if (k == 'n') { char in[32]; vk->gotoxy(0, 23); vk->ask("Folder name: ", in, sizeof in, 0); if (in[0]) vk->mkdir(join(in)); }
        if (k == 'd' && n && vk->readdir(path, sel, &f)) {
            vk->gotoxy(0, 23); vkx_printf("Delete %s? (y/n) ", f.name);
            if (vk->getkey() == 'y') vk->remove(join(f.name));
        }
    }
    vk->clear();
    return 0;
}
