/* fetch.c - shows the text of a web address:   fetch https://example.com/          (API 2: network) */
#define VKL_API 2
#include "vkl.h"

VKL_PLUGIN("fetch", VK_VER(1, 0, 0), VK_VER(0, 7, 0), "download and show a web address");

static char page[200000], head[2048];

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    static struct vk_http r;                       /* static: starts with zeros */
    if (argc < 2) { vk->print("usage: fetch http(s)://LINK\n"); return 1; }
    r.url = argv[1];
    r.out = page; r.max = sizeof page - 1;
    r.head = head; r.head_max = sizeof head;
    r.flags = VKH_PARTIAL;                         /* a longer page is cut instead of failing */
    const char *e = vk->http(&r);
    if (e) { vk->print("fetch: "); vk->print(e); vk->print("\n"); return 1; }
    page[r.len] = 0;
    vk->print("status "); vk->printn(r.status); vk->print(", "); vk->printn(r.len); vk->print(" bytes\n");
    vk->print(page);
    return 0;
}
