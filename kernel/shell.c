/* shell. line editing + history here, the actual commands live in cmd_*.c.
 *
 * adding a command: write cmd_foo() in one of the cmd_*.c files and add a row
 * to its table. if you need a whole new group, add it to commands.h and put it
 * in groups[] below.
 *
 * FIXME: no tab completion and no line wrapping. the 80 byte buffer is all you
 * get, which is fine for the kind of command lines we have. */
#include "shell.h"
#include "commands.h"
#include "console.h"
#include "keyboard.h"
#include "kstring.h"

static const struct cmd_group *const groups[] = {
    &group_basic,
    &group_sys,
    &group_mem,
};

#define NGROUPS ((int)(sizeof(groups) / sizeof(groups[0])))

/* help has to see all the groups, so it lives here instead of cmd_basic.c */
static void print_cmd(const char *name, const char *help)
{
    kputs("  ");
    kputs(name);

    int pad = 9;
    for (const char *s = name; *s; s++)
        pad--;
    while (pad-- > 0)
        kputc(' ');

    kputs(help);
    kputc('\n');
}

static void cmd_help(void)
{
    kputs("commands:\n");
    print_cmd("help", "list commands");

    for (int g = 0; g < NGROUPS; g++)
        for (int i = 0; i < groups[g]->count; i++)
            print_cmd(groups[g]->cmds[i].name, groups[g]->cmds[i].help);
}

static char line[80];
static int len;

static void prompt(void)
{
    kset_color(COLOR_CYAN);
    kputs("kernel> ");
    kset_color(COLOR_GRAY);
}

static void run(char *c)
{
    while (*c == ' ')
        c++;
    if (!*c)
        return;

    char *args = c;
    while (*args && *args != ' ')
        args++;
    if (*args) {
        *args++ = 0;
        while (*args == ' ')
            args++;
    }

    if (kstreq(c, "help")) {
        cmd_help();
        return;
    }

    for (int g = 0; g < NGROUPS; g++) {
        for (int i = 0; i < groups[g]->count; i++) {
            if (kstreq(c, groups[g]->cmds[i].name)) {
                groups[g]->cmds[i].fn(args);
                return;
            }
        }
    }

    kset_color(COLOR_RED);
    kputs("unknown command: ");
    kputs(c);
    kputc('\n');
    kset_color(COLOR_GRAY);
}

/* last 8 lines, browsable with the arrow keys */
#define HIST_N 8

static char hist[HIST_N][80];
static int hist_head;       /* next slot to write */
static int hist_len;        /* how many lines are actually stored */
static int hist_sel = -1;   /* -1 = new line, otherwise how far back we are */
static char saved[80];      /* line being edited before we started browsing */

static const char *hist_get(int back)
{
    return hist[(hist_head - 1 - back + 2 * HIST_N) % HIST_N];
}

static void hist_add(const char *l)
{
    if (!*l)
        return;

    /* don't store the same command twice in a row */
    if (hist_len && kstreq(hist_get(0), l))
        return;

    memcpy(hist[hist_head], l, kstrlen(l) + 1);
    hist_head = (hist_head + 1) % HIST_N;
    if (hist_len < HIST_N)
        hist_len++;
}

static void set_line(const char *s)
{
    while (len > 0) {
        len--;
        kputc('\b');
    }
    while (*s && len < (int)sizeof(line) - 1) {
        line[len++] = *s;
        kputc(*s++);
    }
}

static void handle_key(int c)
{
    if (c == 0x7F)          /* terminals send DEL for backspace */
        c = '\b';

    if (c == KEY_UP) {
        if (hist_sel + 1 < hist_len) {
            if (hist_sel == -1) {
                line[len] = 0;
                memcpy(saved, line, (uint32_t)len + 1);
            }
            hist_sel++;
            set_line(hist_get(hist_sel));
        }
    } else if (c == KEY_DOWN) {
        if (hist_sel >= 0) {
            hist_sel--;
            set_line(hist_sel < 0 ? saved : hist_get(hist_sel));
        }
    } else if (c == '\n') {
        kputc('\n');
        line[len] = 0;
        hist_add(line);
        hist_sel = -1;
        run(line);
        len = 0;
        prompt();
    } else if (c == '\b') {
        if (len > 0) {
            len--;
            kputc('\b');
        }
    } else if (c < 0x100 && len < (int)sizeof(line) - 1) {
        line[len++] = (char)c;
        kputc((char)c);
    }
}

/* terminals love to send \r\n, don't turn that into two enters */
static int swallow_lf;

void shell_run(void)
{
    prompt();

    for (;;) {
        int c = -1;

        __asm__ volatile("cli");
        if (!keyboard_empty())
            c = keyboard_pop();
        else
            c = serial_getc();
        __asm__ volatile("sti");

        if (c < 0) {
            /* both irqs wake us up, so idling here is fine */
            __asm__ volatile("sti; hlt");
            continue;
        }

        if (c == '\r') {
            c = '\n';
            swallow_lf = 1;
        } else if (c == '\n' && swallow_lf) {
            swallow_lf = 0;
            continue;
        } else {
            swallow_lf = 0;
        }

        handle_key(c);
    }
}
