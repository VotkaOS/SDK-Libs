# SDK-Libs

Tools for building **libraries (plugins)** for [VotkaOS](https://github.com/VotkaOS). Anyone can use this SDK to build a `.vkl` file, and users can install it with `vk install`.

- Write a plugin in plain C, build it with one command, test it on your own computer **without booting VotkaOS**.
- Plugins can now be **several `.c` files**, can use a **mini C library** (`vkx.h`: `printf`, strings, memory, random numbers, screen helpers), and unused code costs **zero bytes**.
- **New: API 2** (VotkaOS 0.7.0): internet, folders, shell commands, 256-color graphics, mouse and sound, plugins up to **64 KB** with **768 KB** of memory. The [text browser in libs](https://github.com/VotkaOS/libs#firefox) is built with it.
- **New: API 3** (VotkaOS 0.8.0): true color video in 1024x768 and other sizes, all the free memory of the machine, mouse wheel, plugins up to **128 KB**, and `--pack` to make big ones smaller.
- **API 1** stays the default: small plugins still run on VotkaOS 0.4.1 and newer, and old plugins keep working.

> [فارسی ↓](#فارسی)

## Requirements

- `gcc` with 32-bit support (on Ubuntu/Debian: `sudo apt install gcc-multilib`), `ld`, `objcopy` and `python3`
- To test on your computer (optional): any C compiler (`cc`)
- Windows, without WSL: Python and [MinGW-w64](https://winlibs.com), for example `winget install BrechtSanders.WinLibs.POSIX.UCRT`. Then use `python vkl-build.py` wherever this page says `./vkl-build.sh`.

## Build your first plugin

```
cp template/myplugin.c hi.c          # file name = plugin name
# Edit the file and also change the name inside VKL_PLUGIN("hi", ...)
./vkl-build.sh hi.c                  # produces: hi.vkl
```

The output looks something like this:

```
hi.vkl: OK  hi 1.0.0  needs VotkaOS >= 0.4.1  230 bytes  "what my plugin does"
  API 1 budget: file 230/4096 bytes, RAM 230/65536 bytes
```

The `budget` line tells you how much of the two limits you have used.

Several source files become one plugin (the first file gives the default name):

```
./vkl-build.sh main.c util.c -o myplugin.vkl
```

## Test it on your computer first

```
tools/vkl-sim.sh hi.c arg1 arg2            # runs the plugin right here, no VotkaOS needed
tools/vkl-sim.sh main.c util.c arg1        # several files: leading *.c are sources, the rest are arguments
```

The simulator connects `print`/`putc`/`printn` to your terminal, `getkey`/`ask` to stdin (end of input = Ctrl+C), `fread`/`fwrite`/`fexists` to a folder (`VKL_HOME`, default `./vkl-home`; `~/x` is `VKL_HOME/x`; files are limited to 4095 bytes like on VotkaOS), and `cell()` to an 80x25 screen that is printed when the plugin ends. `pollkey()` always answers "no key".

For API 2 the simulator uses the `curl` program for `http()`, your own shell for `run()`, and saves graphics as `sim-frame.ppm`. It has no mouse, sound or raw TCP. With API 3 the last video picture is saved as `sim-video.ppm`. The variable `VKL_KEYS` holds keys for `pollkey()`; `~` waits a second.

The simulator **cannot** check the size and memory limits or kernel-mode crashes: always also run `./vkl-build.sh`, and test on VotkaOS before you publish.

Run the SDK's own tests with `tests/run.sh` (builds every example and checks them).

## Structure of a plugin

```c
#include "vkl.h"

VKL_PLUGIN("hello", VK_VER(1, 0, 0), VK_VER(0, 4, 1), "says hello");

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    vk->print("Hello!\n");
    return 0;
}
```

- `VKL_PLUGIN(name, version, minimum_VotkaOS_version, description)`: the name may only contain `a-z 0-9 - _`, at most 15 characters, and it is the command the user types. The description must be plain ASCII (the VotkaOS screen cannot display Persian letters).
- `vkl_main` is the entry point. `argv[0]` is the plugin name.
- Everything (printing, keyboard, files) goes through `vk->...`, because a plugin has no libc.

## The `vk->` function list

| Function                                        | What it does                                                                                                                 |
| ----------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| `print(s)`, `putc(c)`, `printn(n)`              | Print text, a character, a number (works with the shell's `\|` and `>` too)                                                  |
| `setcolor(attr)`, `clear()`, `cell(x,y,c,attr)` | VGA color (`0x0A` is green), clear the screen, write directly to the 80×25 screen                                            |
| `getkey()`, `pollkey()`                         | Read a key (waits / returns immediately, `0` means no key). Codes: `K_UP`, `K_DOWN`, `K_LEFT`, `K_RIGHT`, `K_CTRL + 'c'` ... |
| `ask(prompt, out, max, hide)`                   | Asks the user for a line (`hide=1` for passwords)                                                                            |
| `fread(path, buf, max)`                         | Reads a file, returns the number of bytes or `-1`, always ends with `\0`                                                     |
| `fwrite(path, buf, len, append)`                | Writes, `0` = success, `-1` = failure (a file is at most 4095 bytes)                                                         |
| `fexists(path)`                                 | `0` = does not exist, `1` = file, `2` = directory                                                                            |
| `seconds()`, `sleep(n)`                         | Seconds since midnight, sleep                                                                                                |

You also have `vk->api` and `vk->os` (the VotkaOS version, in `VK_VER` format), and the helpers `vk_strlen`, `vk_streq`, `vk_atoi` in `vkl.h`.

## API 2: network, files, graphics and more

Put `#define VKL_API 2` before the include and ask for VotkaOS 0.7.0:

```c
#define VKL_API 2
#include "vkl.h"

VKL_PLUGIN("fetch", VK_VER(1, 0, 0), VK_VER(0, 7, 0), "download and show a web address");

static char page[200000];

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    static struct vk_http r;                       /* static: starts with zeros */
    r.url = "https://example.com/";
    r.out = page; r.max = sizeof page - 1;
    r.flags = VKH_PARTIAL;                         /* cut a longer page instead of failing */
    const char *e = vk->http(&r);                  /* 0 = worked, otherwise the error text */
    if (e) { vk->print(e); return 1; }
    page[r.len] = 0;
    vk->print(page);
    return 0;
}
```

| Function | What it does |
| --- | --- |
| `http(&r)` | HTTP and HTTPS request: any method, own headers, a body, the answer's headers, progress and cancel. See `struct vk_http` in `vkl.h` |
| `tcp_open(host, port)`, `tcp_send(p, n)`, `tcp_recv(p, max, ms)`, `tcp_close()` | One raw TCP connection (chat, IRC, your own protocol) |
| `readdir(path, i, &f)`, `stat(path, &f)` | Entry number `i` of a folder; name, size, time and mode of a file |
| `remove(p)`, `mkdir(p)`, `rename(a, b)`, `sync()` | Change files; `sync` saves to the disk at once |
| `run(cmd, out, max)` | Runs a shell line and gives you its output (`out` 0: on the screen) |
| `env(VK_USER / VK_HOST / VK_CWD)` | User name, computer name, current folder |
| `ms()`, `wait(ms)`, `now(&t)`, `random()` | Time and random numbers (not for secret keys) |
| `gotoxy(x, y)`, `getcell(x, y)` | Text cursor; read a character back from the screen |
| `gfx(1)`, `present(pixels)`, `palette(...)`, `font()`, `gfx(0)` | 320x200 pixels, 256 colors (`VK_RGB(r, g, b)`), the system font |
| `mouse(&m)` | Position and buttons; text cell = `x / 4`, `y / 8` |
| `beep(hz, ms)` | PC speaker |

If a plugin ends without cleaning up, VotkaOS switches graphics, mouse, sound and the connection off itself.

HTTPS is TLS 1.2 and **the certificate is not checked** yet: do not send secrets.

## API 3: high resolution, lots of memory

`#define VKL_API 3` and `VK_VER(0, 8, 0)`. Everything of API 2, and:

| Function | What it does |
| --- | --- |
| `video(&v)` | Set `v.w` and `v.h`, get `v.pixels` (32 bits each, `0x00RRGGBB`) and `v.pitch` (bytes per row). 0 = this video card is not supported; `v.w = 0` goes back to text. Works with QEMU (`-vga std`), VirtualBox and VMware |
| `memory(&size)` | The free memory of the machine, for this run of the plugin (about 56 MB of 64) |
| `pointer(&p)` | Mouse movement since the last call, wheel and buttons |
| `sysmouse(on, speed)` | The mouse of the shell, see [mouse](https://github.com/VotkaOS/libs#mouse) |

```c
struct vk_video v = { 1024, 768, 0, 0 };
if (!vk->video(&v)) { vk->print("no such video mode\n"); return 1; }
v.pixels[100 * (v.pitch / 4) + 50] = 0xFF0000;      // a red dot at x 50, y 100
```

**Big plugins:** `./vkl-build.sh --pack plugin.c` compresses the file; it unpacks itself when it starts. The [browser](https://github.com/VotkaOS/libs#firefox) goes from 171 to 95 KB this way.

## `vkx.h`: the optional mini library

```c
#include "vkx.h"                       // includes vkl.h too

int vkl_main(const struct vk_api *vk, int argc, char **argv) {
    VKX_INIT(vk);                      // do this first
    vkx_printf("%-8s|%05d|%x\n", "name", 42, 255u);
    return 0;
}
```

Everything in `vkx.h` is `static inline`: **what you do not call is not in your `.vkl` file**.

| Area      | Functions                                                                                                  |
| --------- | ---------------------------------------------------------------------------------------------------------- |
| Output    | `vkx_printf(fmt, ...)`, `vkx_snprintf(buf, max, fmt, ...)`: `%s %c %d %u %x %X %%`, with `-`, `0` and a width (`%-8s`, `%05d`) |
| Strings   | `vkx_copy` (safe copy), `vkx_cmp`, `vkx_starts`, `vkx_find`, `vkx_skip`, `vkx_isdigit/isalpha/isspace`, `vkx_lower/upper` |
| Numbers   | `vkx_parse(s, &n)` (int with sign, tells you where it stopped), `vkx_flag(argc, argv, "-v")`               |
| Memory    | `vkx_alloc(n)` (zeroed pieces from a static pool), `vkx_mark()` / `vkx_release(mark)`, `vkx_free_bytes()`. Pool size: `#define VKX_ARENA_SIZE 16384` before the include (default 8192) |
| Random    | `vkx_srand(seed)`, `vkx_rand()`, `vkx_rand_range(lo, hi)` (seeded from the clock if you do not seed it)    |
| Screen    | `vkx_cell`, `vkx_text`, `vkx_fill`, `vkx_box`: they clip to 80×25, so a wrong x/y cannot write outside the screen |
| Misc      | `vkx_wait(n)` (sleep that stops on Ctrl+C), `vkx_yesno(prompt)`, `vkx_slurp(path, &len)` (read a whole file into the pool) |

`tests/vkx_selftest.c` compares `vkx_snprintf` with the real `snprintf` on many cases.

## Examples

| File                     | What it shows                                                                  |
| ------------------------ | ------------------------------------------------------------------------------ |
| `examples/hello.c`       | The smallest plugin                                                            |
| `examples/countdown.c`   | Keys and seconds                                                               |
| `examples/notes.c`       | Reading and writing files                                                      |
| `examples/calc.c`        | `vkx.h`, a real parser (`calc 2 + 3 '*' '(' 4 - 1 ')'`)                        |
| `examples/guess.c`       | Input, colors, random numbers                                                  |
| `examples/todo.c`        | Keeping data between runs, editing a file in place (`todo add/done/clear`)     |
| `examples/multifile/`    | One plugin from two `.c` files                                                 |
| `examples/fetch.c`       | API 2: download a web address                                                  |
| `examples/files.c`       | API 2: a file manager with folders                                             |
| `examples/paint.c`       | API 2: graphics, mouse and sound                                               |

## What you can build, and what you can not

This SDK is a thin layer over the functions in `struct vk_api`. A plugin can do **anything that those functions allow, inside the limits below**: command-line tools, text games, small editors and viewers, calculators, converters, note/todo/data keepers, screen demos with `cell()`, and so on.

With **API 2** also: web clients, chat programs, downloaders, file managers, 256-color games, drawing programs, music.

It can **not** do things the kernel gives plugins no function for: multitasking (a plugin runs until it ends), Wi-Fi, sound other than the PC speaker, several connections at once. And a plugin can not be linked by another plugin: a `.vkl` is a program (a command), not a shared library.

Those things need **changes in VotkaOS itself**, not in this SDK: add the function to the end of `struct vk_api` in the kernel (`src/shell/vk.c`, `src/shell/api.c`) and in `vkl.h`, and raise the API number so old VotkaOS versions refuse plugins that need it.

## Limits

| | API 1 | API 2 | API 3 |
|---|---|---|---|
| VotkaOS | 0.4.1 | 0.7.0, 8 MB of memory | 0.8.0, 8 MB of memory |
| `.vkl` file | 4096 bytes | 64 KB (stored in 4 KB parts in `/lib`) | 128 KB |
| Memory (code + data + bss) | 64 KB | 768 KB | 768 KB, and `memory()` |

- No libc and no `malloc`: use `static` arrays or the `vkx_alloc` pool
- `static` variables without an initial value are zeroed; nothing stays in memory between two runs (use `fwrite` to keep data)
- A file written with `fwrite` is at most 4095 bytes
- If you need `argv`, copy it before doing anything else, its memory belongs to the shell
- Tips for staying small: `static` arrays cost RAM but **no file bytes** (bss), `const` tables cost file bytes, and `-Os` plus `--gc-sections` is already on

## Security

A plugin runs in kernel mode with no protection at all and has access to the whole disk and memory. Because of this, VotkaOS recognizes two categories:

- **Approved**: listed in the table in the `README.md` of the [libs](https://github.com/VotkaOS/libs) repository, and its source has been reviewed. `vk install NAME`
- **Unapproved**: any other link, with `vk install NAME -l LINK`; the user must type `YES`.

## Publishing

1. `./vkl-build.sh mylib.c`
2. Fork the [VotkaOS/libs](https://github.com/VotkaOS/libs) repository; add `mylib/mylib.vkl` and `mylib/mylib.c` (the source is required for review) and add one row to the README table. For a plugin made of several files, put all the source files in the folder.
3. Run `python3 tools/check_index.py` and open a Pull Request.

Or host the `.vkl` file anywhere (for example GitHub Releases) and tell users: `vk install mylib -l https://.../mylib.vkl`

## Tools

- `vkl-build.sh`: builds one or more `.c` files into a `.vkl` and checks it
- `vkl-build.py`: the same for Windows (and everywhere else)
- `tools/vkl-check.py FILE.vkl`: checks and prints the file header and limits
- `tools/vkl-sim.sh`: runs a plugin on your computer (`tools/vkl-sim.c` is the simulator)
- `tests/run.sh`: the SDK's own tests
- `include/vkl.h`: the SDK header, `include/vkx.h`: the optional mini library, `vkl.ld`: the linker script (API 1 is loaded at `0x200000`, API 2 and 3 at `0x700000`)

---

<div dir="rtl">

## فارسی

این SDK برای ساخت **پلاگین (کتابخانه) `.vkl`** برای VotkaOS است. پلاگین یک برنامه‌ی C کوچک است که کاربر با `vk install` نصب می‌کند و با اسمش اجرا می‌کند.

**چه چیزی جدید است**

- پلاگین می‌تواند از **چند فایل `.c`** ساخته شود: `./vkl-build.sh main.c util.c -o myplugin.vkl`
- فایل `vkx.h`: یک کتابخانه‌ی کوچک اختیاری (`vkx_printf`، کار با رشته، حافظه‌ی `vkx_alloc`، عدد تصادفی، رسم روی صفحه). هر تابعی که صدا نزنید، **هیچ بایتی** به فایل شما اضافه نمی‌کند.
- کدهای بلااستفاده از فایل نهایی حذف می‌شوند (`--gc-sections`)؛ مثال‌های قدیمی حدود ۶۰ بایت کوچک‌تر شدند.
- **شبیه‌ساز**: `tools/vkl-sim.sh hi.c` پلاگین را روی همین کامپیوتر اجرا می‌کند، بدون بوت کردن VotkaOS.
- بعد از هر ساخت، یک خط `budget` می‌بینید که نشان می‌دهد چقدر از سقف ۴۰۹۶ بایت و ۶۴ کیلوبایت RAM را مصرف کرده‌اید.
- مثال‌های جدید: `calc`، `guess`، `todo` و `multifile`، و تست‌های خودکار (`tests/run.sh`).
- **API 2 (از VotkaOS 0.7.0):** اینترنت (HTTP و HTTPS و TCP)، پوشه‌ها، اجرای دستور شل، گرافیک ۲۵۶ رنگ، ماوس و صدا. پلاگین تا **۶۴ کیلوبایت** با **۷۶۸ کیلوبایت** حافظه. کافی است قبل از include بنویسید `#define VKL_API 2`.
- **API 3 (از VotkaOS 0.8.0):** تصویر ۱۰۲۴×۷۶۸ با رنگ واقعی، همه‌ی حافظه‌ی آزاد سیستم، چرخ ماوس، پلاگین تا **۱۲۸ کیلوبایت** و گزینه‌ی `--pack` برای فشرده کردن.
- **ویندوز بدون WSL:** `python vkl-build.py hi.c`
- API 1 هنوز پیش‌فرض است و پلاگین‌های قدیمی بدون تغییر کار می‌کنند.

**چه چیزی می‌شود ساخت؟** هر چیزی که توابع `vk->` اجازه می‌دهند و در سقف‌ها جا می‌شود: ابزارهای خط فرمان، بازی‌های متنی، ماشین‌حساب، ویرایشگر و نمایشگر کوچک، نگه‌دارنده‌ی یادداشت و داده، نمایش روی صفحه با `cell()`.

با API 2 این‌ها هم ممکن است: مرورگر، چت، دانلودر، مدیر فایل، بازی گرافیکی، نقاشی و موسیقی. نمونه‌ها: `fetch`، `files`، `paint` و مرورگر داخل مخزن [libs](https://github.com/VotkaOS/libs).

**چه چیزی نمی‌شود؟** چندوظیفه‌ای، وای‌فای، صدایی غیر از بلندگوی داخلی و چند اتصال هم‌زمان. گواهی HTTPS هم هنوز بررسی نمی‌شود، پس اطلاعات محرمانه نفرستید.

**سقف‌ها:** API 1: فایل ۴۰۹۶ بایت و ۶۴ کیلوبایت حافظه. API 2: فایل ۶۴ کیلوبایت و ۷۶۸ کیلوبایت حافظه (سیستم با ۸ مگابایت رم). در هر دو: بدون libc و `malloc`، هر فایل داده حداکثر ۴۰۹۵ بایت.

</div>
