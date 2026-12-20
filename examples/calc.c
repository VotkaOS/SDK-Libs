/* calc EXPR  - integer calculator with + - * / % and ( ):   calc 2 + 3 '*' '(' 4 - 1 ')'
 * shows: vkx.h (printf, vkx_parse, vkx_skip) and a recursive-descent parser in a tiny plugin */
#include "vkx.h"

VKL_PLUGIN("calc", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "calc EXPR: integer calculator");

static const char *p;      /* where we are in the text */
static int err;            /* 1 = something was wrong */

static int expr(void);

static int atom(void) {
    int v = 0;
    p = vkx_skip(p);
    if (*p == '(') {
        p++; v = expr(); p = vkx_skip(p);
        if (*p == ')') p++; else err = 1;
    } else if (*p == '-') {
        p++; v = -atom();
    } else {
        const char *q = vkx_parse(p, &v);
        if (q) p = q; else err = 1;
    }
    return v;
}
static int term(void) {
    int v = atom();
    for (;;) {
        p = vkx_skip(p);
        char op = *p;
        if (op != '*' && op != '/' && op != '%') return v;
        p++;
        int r = atom();
        if (op == '*') v *= r;
        else if (r == 0) { err = 2; return 0; }
        else v = (op == '/') ? v / r : v % r;
    }
}
static int expr(void) {
    int v = term();
    for (;;) {
        p = vkx_skip(p);
        char op = *p;
        if (op != '+' && op != '-') return v;
        p++;
        int r = term();
        v = (op == '+') ? v + r : v - r;
    }
}

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);
    static char line[128];
    int n = 0;
    for (int i = 1; i < argc; i++) {                        /* join the arguments with spaces */
        if (i > 1 && n < 126) line[n++] = ' ';
        for (const char *s = argv[i]; *s && n < 126; s++) line[n++] = *s;
    }
    if (!n) { vkx_printf("usage: calc 2 + 3 '*' '(' 4 - 1 ')'\n"); return 1; }
    p = line;
    int v = expr();
    if (!err && *vkx_skip(p)) err = 1;                      /* leftover text */
    if (err == 2) { vkx_printf("calc: division by zero\n"); return 1; }
    if (err)      { vkx_printf("calc: cannot read this expression\n"); return 1; }
    vkx_printf("%d\n", v);
    return 0;
}
