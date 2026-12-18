# SDK-Libs

Tools for building **libraries (plugins)** for [VotkaOS](https://github.com/VotkaOS).
Anyone can use this SDK to build a `.vkl` file, and users can install it with `vk install`.

## Requirements

- `gcc` with 32-bit support (on Ubuntu/Debian: `sudo apt install gcc-multilib`), `ld`, `objcopy` and `python3`
- Windows: use WSL

## Build your first plugin

```sh
cp template/myplugin.c hi.c          # file name = plugin name
# Edit the file and also change the name inside VKL_PLUGIN("hi", ...)
./vkl-build.sh hi.c                  # produces: hi.vkl
```

The output looks something like this:

```
hi.vkl: OK  hi 1.0.0  needs VotkaOS >= 0.4.1  312 bytes  "what my plugin does"
```

Three ready-made examples are in `examples/`: `hello` (simple), `countdown` (keys and seconds), `notes` (reading and writing files).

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

| Function | What it does |
|----------|--------------|
| `print(s)`, `putc(c)`, `printn(n)` | Print text, a character, a number (works with the shell's `\|` and `>` too) |
| `setcolor(attr)`, `clear()`, `cell(x,y,c,attr)` | VGA color (`0x0A` is green), clear the screen, write directly to the 80×25 screen |
| `getkey()`, `pollkey()` | Read a key (waits / returns immediately, `0` means no key). Codes: `K_UP`, `K_DOWN`, `K_LEFT`, `K_RIGHT`, `K_CTRL + 'c'` ... |
| `ask(prompt, out, max, hide)` | Asks the user for a line (`hide=1` for passwords) |
| `fread(path, buf, max)` | Reads a file, returns the number of bytes or `-1`, always ends with `\0` |
| `fwrite(path, buf, len, append)` | Writes, `0` = success, `-1` = failure (a file is at most 4095 bytes) |
| `fexists(path)` | `0` = does not exist, `1` = file, `2` = directory |
| `seconds()`, `sleep(n)` | Seconds since midnight, sleep |

You also have `vk->api` and `vk->os` (the VotkaOS version, in `VK_VER` format), and the helpers `vk_strlen`, `vk_streq`, `vk_atoi` in `vkl.h`.

## Limits

- A `.vkl` file is at most **4096 bytes** (a limit of the VotkaOS filesystem)
- Memory (code + data + bss) is at most 64 KB
- No libc and no `malloc`: use `static` arrays
- `static` variables without an initial value are zeroed; nothing stays in memory between two runs (use `fwrite` to keep data)
- If you need `argv`, copy it before doing anything else, its memory belongs to the shell

## Security

A plugin runs in kernel mode with no protection at all and has access to the whole disk and memory. Because of this, VotkaOS recognizes two categories:

- **Approved**: listed in the table in the `README.md` of the [libs](https://github.com/VotkaOS/libs) repository, and its source has been reviewed. `vk install NAME`
- **Unapproved**: any other link, with `vk install NAME -l LINK`; the user must type `YES`.

## Publishing

1. `./vkl-build.sh mylib.c`
2. Fork the [VotkaOS/libs](https://github.com/VotkaOS/libs) repository; add `mylib/mylib.vkl` and `mylib/mylib.c` (the source is required for review) and add one row to the README table.
3. In your fork run `python3 tools/check_index.py` (it is part of the libs repository) and open a Pull Request.

Or host the `.vkl` file anywhere (for example GitHub Releases) and tell users: `vk install mylib -l https://.../mylib.vkl`

## Tools

- `tools/vkl-check.py FILE.vkl`: checks and prints the file header and limits
- `include/vkl.h`: the SDK header, `vkl.ld`: the linker script (loads at address `0x200000`)
