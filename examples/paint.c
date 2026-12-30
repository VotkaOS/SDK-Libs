/* paint.c - draw with the mouse (or the arrows and Space); C clears, 1-7 pick a color, Q quits   (API 2: graphics, mouse, sound) */
#define VKL_API 2
#include "vkl.h"

VKL_PLUGIN("paint", VK_VER(1, 0, 0), VK_VER(0, 7, 0), "draw with the mouse in 256 colors");

static u8 canvas[64000], frame[64000];
static const u8 colors[7] = { VK_RGB(255, 255, 255), VK_RGB(255, 0, 0), VK_RGB(0, 255, 0), VK_RGB(0, 0, 255), VK_RGB(255, 255, 0), VK_RGB(255, 0, 255), VK_RGB(0, 255, 255) };

static void box(u8 *p, int x, int y, int w, int h, u8 c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (i >= 0 && i < 320 && j >= 0 && j < 200) p[j * 320 + i] = c;
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    struct vk_mouse m = { 160, 100, 0 }; int color = 0, kx = 160, ky = 100, kb = 0;
    vk->gfx(1);
    for (;;) {
        int have = vk->mouse(&m), k = vk->pollkey();
        if (k == 'q' || k == 27 || k == K_CTRL + 'c') break;
        if (k == 'c') { box(canvas, 0, 0, 320, 200, 0); vk->beep(880, 40); }
        if (k >= '1' && k <= '7') color = k - '1';
        if (k == K_LEFT) kx -= 4;
        if (k == K_RIGHT) kx += 4;
        if (k == K_UP) ky -= 4;
        if (k == K_DOWN) ky += 4;
        kb = k == ' ';
        if (!have) { m.x = kx; m.y = ky; m.buttons = kb; }
        if (m.buttons & 1) box(canvas, m.x - 1, m.y - 1, 4, 4, colors[color]);
        if (m.buttons & 2) box(canvas, m.x - 5, m.y - 5, 11, 11, 0);
        for (int i = 0; i < 64000; i++) frame[i] = canvas[i];
        box(frame, 0, 0, 8, 8, colors[color]);
        box(frame, m.x - 4, m.y, 9, 1, VK_RGB(192, 192, 192)); box(frame, m.x, m.y - 4, 1, 9, VK_RGB(192, 192, 192));
        vk->present(frame);
        vk->wait(15);
    }
    vk->gfx(0);
    return 0;
}
