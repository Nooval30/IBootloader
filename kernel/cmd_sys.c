#include "commands.h"
#include "console.h"
#include "timer.h"
#include "kstring.h"

static void cmd_uptime(char *args)
{
    (void)args;
    uint32_t t = timer_ticks();
    kdec(t / timer_hz());
    kputs(" s (");
    kdec(t);
    kputs(" ticks)\n");
}

static void put_byte(uint8_t v)
{
    static const char h[] = "0123456789ABCDEF";
    kputc(h[v >> 4]);
    kputc(h[v & 15]);
}

/* peek ADDR [N] -- hex + ascii dump. addr is hex, N is decimal. */
static void cmd_peek(char *args)
{
    if (!*args) {
        kputs("usage: peek ADDR [N]   (ADDR in hex, N <= 256)\n");
        return;
    }

    uint32_t addr = katoh(args);
    uint32_t n = 16;

    while (*args && *args != ' ')
        args++;
    while (*args == ' ')
        args++;
    if (*args)
        n = katou(args);

    if (n == 0)
        n = 16;
    if (n > 256)
        n = 256;

    for (uint32_t off = 0; off < n; off += 16) {
        khex(addr + off, 8);
        kputs(": ");
        for (uint32_t i = 0; i < 16; i++) {
            if (off + i < n) {
                put_byte(*(volatile uint8_t *)(addr + off + i));
                kputc(' ');
            } else {
                kputs("   ");
            }
        }
        for (uint32_t i = 0; i < 16 && off + i < n; i++) {
            uint8_t c = *(volatile uint8_t *)(addr + off + i);
            kputc(c >= 32 && c < 127 ? (char)c : '.');
        }
        kputc('\n');
    }
}

static void cpuid(uint32_t leaf, uint32_t out[4])
{
    __asm__ volatile("cpuid"
        : "=a"(out[0]), "=b"(out[1]), "=c"(out[2]), "=d"(out[3])
        : "a"(leaf), "c"(0));
}

static void cmd_cpuid(char *args)
{
    (void)args;
    uint32_t r[4];
    char vendor[13];

    cpuid(0, r);
    memcpy(vendor, &r[1], 4);
    memcpy(vendor + 4, &r[3], 4);
    memcpy(vendor + 8, &r[2], 4);
    vendor[12] = 0;

    kputs("vendor: ");
    kputs(vendor);
    kputc('\n');

    cpuid(0x80000000, r);
    if (r[0] >= 0x80000004) {
        char brand[49];
        for (uint32_t i = 0; i < 3; i++) {
            cpuid(0x80000002 + i, r);
            memcpy(brand + i * 16, r, 16);
        }
        brand[48] = 0;

        const char *s = brand;
        while (*s == ' ')
            s++;
        kputs("brand : ");
        kputs(s);
        kputc('\n');
    }
}

static void cmd_sleep(char *args)
{
    uint32_t s = katou(args);
    if (s > 3600)
        s = 3600;       /* don't let people hang the shell for an hour */
    timer_sleep(s * timer_hz());
    kputs("done\n");
}

static const struct shell_cmd cmds[] = {
    { "uptime", "time since boot", cmd_uptime },
    { "cpuid", "CPU vendor and brand", cmd_cpuid },
    { "sleep", "sleep N: wait N seconds", cmd_sleep },
    { "peek", "peek ADDR [N]: hex dump (hex addr)", cmd_peek },
};

const struct cmd_group group_sys = { cmds, (int)(sizeof(cmds) / sizeof(cmds[0])) };
