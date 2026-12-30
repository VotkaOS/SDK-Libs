/* vkl-stub.c - the first bytes of a packed plugin (vkl-build.py --pack). Unpacks the program behind it to 0x720000 and starts it.
 * vkl-build.py makes packed.h (name, version, sizes) and packed.bin (raw deflate). */
#include "packed.h"
#include "vkl.h"

VKL_PLUGIN(PACK_NAME, PACK_VERSION, PACK_OS, PACK_DESC);

extern const u8 packed[];
__asm__(PACK_SECTION "\n.globl packed\npacked:\n.incbin \"" PACK_FILE "\"\n.text\n");

/* ================================ inflate ================================ */
struct inf { const u8 *in; int n, pos; u32 bits; int nb; u8 *out; int max, len, bad; };
struct huff { u16 count[16], sym[288]; };
static int inf_bits(struct inf *z, int n) {
    while (z->nb < n) { if (z->pos >= z->n) { z->bad = 1; return 0; } z->bits |= (u32)z->in[z->pos++] << z->nb; z->nb += 8; }
    int v = z->bits & ((1u << n) - 1); z->bits >>= n; z->nb -= n; return v;
}
static int inf_sym(struct inf *z, const struct huff *h) {
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; l++) {
        code |= inf_bits(z, 1); if (z->bad) return -1;
        int c = h->count[l];
        if (code - c < first) return h->sym[index + code - first];
        index += c; first = (first + c) << 1; code <<= 1;
    }
    z->bad = 1; return -1;
}
static void inf_table(struct huff *h, const u8 *len, int n) {
    u16 off[16]; for (int i = 0; i < 16; i++) h->count[i] = 0;
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0; off[1] = 0; for (int i = 1; i < 15; i++) off[i + 1] = off[i] + h->count[i];
    for (int i = 0; i < n; i++) if (len[i]) h->sym[off[len[i]]++] = i;
}
static int inflate(const u8 *in, int n, u8 *out, int max) {  /* bytes written; stops at the first error or when out is full */
    static const u16 lb[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const u8 le[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 db[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const u8 de[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    static const u8 order[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    static struct huff hl, hd; static u8 len[320]; struct inf z = { in, n, 0, 0, 0, out, max, 0, 0 }; int last;
    do {
        last = inf_bits(&z, 1); int type = inf_bits(&z, 2);
        if (z.bad || type == 3) break;
        if (type == 0) {
            z.bits = 0; z.nb = 0; if (z.pos + 4 > n) break;
            int l = in[z.pos] | in[z.pos + 1] << 8; z.pos += 4;
            if (l > n - z.pos) l = n - z.pos;
            if (l > max - z.len) { l = max - z.len; last = 1; }
            for (int i = 0; i < l; i++) out[z.len++] = in[z.pos++];
            continue;
        }
        if (type == 1) {
            int i = 0; for (; i < 144; i++) len[i] = 8; for (; i < 256; i++) len[i] = 9; for (; i < 280; i++) len[i] = 7; for (; i < 288; i++) len[i] = 8;
            inf_table(&hl, len, 288); for (i = 0; i < 30; i++) len[i] = 5; inf_table(&hd, len, 30);
        } else {
            int nl = inf_bits(&z, 5) + 257, nd = inf_bits(&z, 5) + 1, nc = inf_bits(&z, 4) + 4, i = 0;
            if (nl > 286 || nd > 30) break;
            for (; i < 19; i++) len[order[i]] = i < nc ? inf_bits(&z, 3) : 0;
            inf_table(&hl, len, 19);
            for (i = 0; i < nl + nd && !z.bad; ) {
                int s = inf_sym(&z, &hl); if (s < 0) break;
                if (s < 16) { len[i++] = s; continue; }
                int v = 0, r; if (s == 16) { if (!i) { z.bad = 1; break; } v = len[i - 1]; r = 3 + inf_bits(&z, 2); } else r = s == 17 ? 3 + inf_bits(&z, 3) : 11 + inf_bits(&z, 7);
                if (i + r > nl + nd) { z.bad = 1; break; }
                while (r--) len[i++] = v;
            }
            if (z.bad) break;
            static u8 dl[32]; for (i = 0; i < nd; i++) dl[i] = len[nl + i];
            inf_table(&hl, len, nl); inf_table(&hd, dl, nd);
        }
        for (;;) {
            int s = inf_sym(&z, &hl);
            if (s < 0 || s == 256) break;
            if (s < 256) { if (z.len >= max) return z.len; out[z.len++] = s; continue; }
            if (s > 285) { z.bad = 1; break; }
            int l = lb[s - 257] + inf_bits(&z, le[s - 257]), d = inf_sym(&z, &hd);
            if (d < 0 || d > 29) { z.bad = 1; break; }
            d = db[d] + inf_bits(&z, de[d]);
            if (d > z.len || z.bad) { z.bad = 1; break; }
            if (l > max - z.len) l = max - z.len;
            for (int i = 0; i < l; i++) { out[z.len] = out[z.len - d]; z.len++; }
            if (z.len >= max) return z.len;
        }
    } while (!last && !z.bad);
    return z.len;
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    if (inflate(packed, PACK_SIZE, (u8 *)0x720000, PACK_FULL) != PACK_FULL) { vk->print("This plugin is damaged, install it again.\n"); return 1; }
    return ((int (*)(const struct vk_api *, int, char **))PACK_ENTRY)(vk, argc, argv);
}
