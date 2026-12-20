/* todo [list] | todo add TEXT... | todo done N | todo clear   - to-do list kept in ~/todo.txt
 * shows: keeping data between runs with fwrite, vkx_slurp (arena memory), editing a text file in place */
#include "vkx.h"

VKL_PLUGIN("todo", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "todo [add T|done N|clear]: to-do list");

static char *nth_line(char *t, int n) {                     /* start of line number n (1 = first), or 0 */
    for (; n > 1 && *t; n--) { while (*t && *t != '\n') t++; if (*t) t++; }
    return *t ? t : 0;
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);
    const char *path = "~/todo.txt", *cmd = argc > 1 ? argv[1] : "list";
    int len = 0;

    if (vk_streq(cmd, "add")) {
        static char line[200];
        int n = 4;
        if (argc < 3) { vkx_printf("usage: todo add TEXT...\n"); return 1; }
        vkx_copy(line, "[ ] ", 5);
        for (int i = 2; i < argc; i++) {
            if (i > 2 && n < 198) line[n++] = ' ';
            for (const char *s = argv[i]; *s && n < 198; s++) line[n++] = *s;
        }
        line[n++] = '\n'; line[n] = 0;
        if (vk->fwrite(path, line, n, 1) < 0) { vkx_printf("todo: list is full (4095 bytes). Use: todo clear\n"); return 1; }
        vkx_printf("added\n");
        return 0;
    }

    char *t = vkx_slurp(path, &len);
    if (!t || !*t) { vkx_printf("nothing to do :)   add one: todo add buy milk\n"); return 0; }

    if (vk_streq(cmd, "list")) {
        int n = 1;
        for (char *s = t; *s; n++) {
            vkx_printf("%2d ", n);
            while (*s && *s != '\n') vk->putc(*s++);
            vk->putc('\n');
            if (*s) s++;
        }
    } else if (vk_streq(cmd, "done")) {
        char *l = argc > 2 ? nth_line(t, vk_atoi(argv[2])) : 0;
        if (!l || !vkx_starts(l, "[ ]")) { vkx_printf("todo: no open item with that number\n"); return 1; }
        l[1] = 'x';
        vk->fwrite(path, t, len, 0);
        vkx_printf("done\n");
    } else if (vk_streq(cmd, "clear")) {                    /* remove finished items; compacts the text in place */
        char *d = t, *s = t;
        while (*s) {
            char *e = s;
            while (*e && *e != '\n') e++;
            if (*e) e++;
            if (!vkx_starts(s, "[x]")) while (s < e) *d++ = *s++;
            s = e;
        }
        *d = 0;
        vk->fwrite(path, t, (int)(d - t), 0);
        vkx_printf("cleared finished items\n");
    } else {
        vkx_printf("usage: todo [list] | add TEXT | done N | clear\n");
        return 1;
    }
    return 0;
}
