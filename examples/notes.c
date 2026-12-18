/* notes [TEXT...]  - appends a line to ~/notes.txt, or prints the notes when called without text (uses fread/fwrite) */
#include "vkl.h"

VKL_PLUGIN("notes", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "notes [TEXT]: tiny note keeper");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    static char buf[4096], line[256];
    const char *path = "~/notes.txt";
    if (argc < 2) {
        if (vk->fread(path, buf, sizeof buf) < 0) { vk->print("no notes yet. Add one: notes buy milk\n"); return 0; }
        vk->print(buf);
        return 0;
    }
    int n = 0;
    for (int i = 1; i < argc; i++) {
        if (i > 1 && n < 254) line[n++] = ' ';
        for (const char *s = argv[i]; *s && n < 254; s++) line[n++] = *s;
    }
    line[n++] = '\n'; line[n] = 0;
    if (vk->fwrite(path, line, n, 1) < 0) { vk->print("notes: cannot write (file full?)\n"); return 1; }
    vk->print("saved\n");
    return 0;
}
