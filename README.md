# SDK-Libs

Tools for building **libraries (plugins)** for [VotkaOS](https://github.com/VotkaOS). Anyone can use this SDK to build a `.vkl` file, and users can install it with `vk install`.

- Write a plugin in plain C, build it with one command, test it on your own computer **without booting VotkaOS**.
- Plugins can now be **several `.c` files**, can use a **mini C library** (`vkx.h`: `printf`, strings, memory, random numbers, screen helpers), and unused code costs **zero bytes**.
- Still **API 1**: everything built with this SDK runs on the same VotkaOS versions as before.

> [فارسی ↓](#فارسی)

## Requirements

- `gcc` with 32-bit support (on Ubuntu/Debian: `sudo apt install gcc-multilib`), `ld`, `objcopy` and `python3`
- To test on your computer (optional): any C compiler (`cc`)
- Windows: use WSL

## Build your first plugin

```
cp template/myplugin.c hi.c          # file name = plugin name
# Edit the file and also change the name inside VKL_PLUGIN("hi", ...)
./vkl-build.sh hi.c                  # produces: hi.vkl
```

The output looks something like this:

```
hi.vkl: OK  hi 1.0.0  needs VotkaOS >= 0.4.1  230 bytes  "what my plugin does"
  budget: file 230/4096 bytes, RAM 230/65536 bytes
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

The simulator **cannot** check the 4096-byte and 64 KB limits or kernel-mode crashes: always also run `./vkl-build.sh`, and test on VotkaOS before you publish.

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

## What you can build, and what you can not

This SDK is a thin layer over the functions in `struct vk_api`. A plugin can do **anything that those functions allow, inside the limits below**: command-line tools, text games, small editors and viewers, calculators, converters, note/todo/data keepers, screen demos with `cell()`, and so on.

It can **not** do things the kernel gives plugins no function for: networking, sound, mouse, listing directories, deleting files, multitasking, real graphics. And a plugin can not be linked by another plugin: a `.vkl` is a program (a command), not a shared library.

Those things need **changes in VotkaOS itself**, not in this SDK: add the function to the kernel, add it to the end of `struct vk_api` in `vkl.h`, and raise `VKL_API` (and `API` in `tools/vkl-check.py`) so old VotkaOS versions refuse plugins that need it.

## Limits

- A `.vkl` file is at most **4096 bytes** (a limit of the VotkaOS filesystem)
- Memory (code + data + bss) is at most 64 KB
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
- `tools/vkl-check.py FILE.vkl`: checks and prints the file header and limits
- `tools/vkl-sim.sh`: runs a plugin on your computer (`tools/vkl-sim.c` is the simulator)
- `tests/run.sh`: the SDK's own tests
- `include/vkl.h`: the SDK header, `include/vkx.h`: the optional mini library, `vkl.ld`: the linker script (loads at address `0x200000`)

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
- نسخه‌ی API هنوز ۱ است، پس همه‌چیز با VotkaOS و مخزن `libs` فعلی سازگار است.

**چه چیزی می‌شود ساخت؟** هر چیزی که توابع `vk->` اجازه می‌دهند و در سقف‌ها جا می‌شود: ابزارهای خط فرمان، بازی‌های متنی، ماشین‌حساب، ویرایشگر و نمایشگر کوچک، نگه‌دارنده‌ی یادداشت و داده، نمایش روی صفحه با `cell()`.

**چه چیزی نمی‌شود؟** چیزهایی که هسته به پلاگین تابعی برایشان نداده: شبکه، صدا، ماوس، لیست کردن پوشه، حذف فایل، چندوظیفه‌ای، گرافیک واقعی. همچنین یک `.vkl` برنامه است و پلاگین دیگری نمی‌تواند آن را مثل کتابخانه‌ی اشتراکی لینک کند. این قابلیت‌ها باید در خود هسته‌ی VotkaOS اضافه شوند، و بعد تابع به انتهای `struct vk_api` و عدد `VKL_API` بالا برده شود.

**سقف‌ها:** فایل `.vkl` حداکثر ۴۰۹۶ بایت، حافظه‌ی کل ۶۴ کیلوبایت، بدون libc و `malloc`، هر فایل داده حداکثر ۴۰۹۵ بایت.

</div>
