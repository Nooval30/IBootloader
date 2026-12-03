#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include <stdint.h>

#define KERNEL_MAGIC   0x4C4E524B   /* "KRNL" */
#define KERNEL_BASE    0x10000u
#define BOOTINFO_MAGIC 0x424F4F54u  /* "BOOT" */

struct e820_entry {
    uint64_t base;
    uint64_t length;
    uint32_t type;
    uint32_t acpi;      /* acpi 3.0 attributes, unused for now */
} __attribute__((packed));

typedef struct e820_entry e820_entry_t;

/* filled by stage2 and handed to the kernel as the first arg */
typedef struct {
    uint32_t magic;
    uint32_t boot_drive;
    uint32_t mmap_count;
    uint32_t mmap_addr;
    uint32_t usable_kb;
} __attribute__((packed)) boot_info_t;

#endif
