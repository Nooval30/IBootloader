# ibootloader

A tiny x86 bootloader + 32-bit kernel I've been poking at. Stage 1 is a 512-byte
MBR, stage 2 switches to protected mode with a small GDT and clears the way for
the C part, which prints the memory map and jumps into the kernel. The kernel
brings up the basics and drops you in a small shell.

It's a hobby thing, not even close to production. No paging, no filesystem, no
userspace. It boots, prints the memory map, and lets you poke at the machine.

## Build

You need `nasm`, `gcc` with 32-bit support (`gcc-multilib` on Debian/Ubuntu),
`binutils`, and `make`. `qemu-system-i386` is needed to run it or `make test`.

```
make
```

The result is `build/disk.img`, a raw 1.44 MB disk image (qemu boots it as an
IDE disk). Everything (stage 1, stage 2, kernel) is concatenated into it.

## Run

```
make run          # qemu with a window
make run-nogui    # no display, serial on your terminal
make test         # boot headless and check the kernel reaches the shell
```

With `run-nogui` you can type commands straight into the serial console.

## Commands

```
help                    list everything
clear                   clear the screen
echo <text>             print text
reboot                  reset the machine
halt                    stop the CPU
uptime                  seconds since boot
date                    read the RTC
cpuid                   cpu vendor + brand
sleep <n>               wait n seconds
peek <addr> [n]         hex/ascii dump (addr is hex, n <= 256)
mem                     total usable RAM
memmap                  BIOS e820 map
meminfo                 physical + heap usage
memtest                 allocator self-test
alloc <n>               kmalloc n bytes
free <id>               free an allocation
```

## Layout

```
boot/stage1.asm         MBR, loads stage 2 + kernel with int 13h LBA reads
boot/stage2_entry.asm   real mode -> protected mode, e820, A20
boot/stage2.ld          stage 2 linker script (loads at 0x7E00)
src/stage2.c            C part of the bootloader, prints the memory map
kernel/kernel.ld        kernel linker script (loads at 0x10000)
kernel/*.c              kernel + shell
include/*.h             headers
```

The kernel is loaded at `0x10000` and expects a small header: the magic
`0x4C4E524B` ("KRNL") followed by the entry address. `kernel.ld` writes that
header, `stage2.c` reads it. The kernel size is fixed by `KERNEL_SECTORS` in the
Makefile (64 sectors = 32 KiB by default), so bump it if you add a lot of code.

## Broken / missing

- no paging, everything is flat physical memory
- fixed-size kernel, no ELF loading
- PS/2 keyboard only speaks scancode set 1
- serial console is IRQ4, but only COM1 and only 8N1
- 8259 PIC only, no APIC/SMP
- no filesystem, disk is just the raw image
