#ifndef COMMANDS_H
#define COMMANDS_H

struct shell_cmd {
    const char *name;
    const char *help;
    void (*fn)(char *args);
};

struct cmd_group {
    const struct shell_cmd *cmds;
    int count;
};

/* each cmd_*.c exports one of these */
extern const struct cmd_group group_basic;
extern const struct cmd_group group_sys;
extern const struct cmd_group group_mem;

#endif
