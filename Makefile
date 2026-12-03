# build requirements: nasm, gcc with 32-bit support, ld, objcopy
# qemu-system-i386 is only needed for `make run`

STAGE2_SECTORS = 16
KERNEL_SECTORS = 64

CC = gcc
LD = ld
NASM = nasm

CFLAGS = -m32 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-builtin \
         -nostdlib -O2 -Wall -Wextra -Iinclude -mno-sse -mno-mmx -mgeneral-regs-only \
         -Wno-array-bounds

LDFLAGS = -m elf_i386 -nostdlib -z noexecstack --no-warn-rwx-segments

BUILD = build
IMG = $(BUILD)/disk.img

all: $(IMG)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/stage1.bin: boot/stage1.asm | $(BUILD)
	$(NASM) -f bin -DSTAGE2_SECTORS=$(STAGE2_SECTORS) -DKERNEL_SECTORS=$(KERNEL_SECTORS) $< -o $@

$(BUILD)/stage2_entry.o: boot/stage2_entry.asm | $(BUILD)
	$(NASM) -f elf32 $< -o $@

$(BUILD)/stage2.o: src/stage2.c include/boot_info.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/stage2.bin: $(BUILD)/stage2_entry.o $(BUILD)/stage2.o boot/stage2.ld
	$(LD) $(LDFLAGS) -T boot/stage2.ld $(BUILD)/stage2_entry.o $(BUILD)/stage2.o -o $(BUILD)/stage2.elf
	objcopy -O binary $(BUILD)/stage2.elf $@
	@sz=$$(wc -c < $@); lim=$$(( $(STAGE2_SECTORS) * 512 )); \
	  echo "stage2: $$sz / $$lim bytes"; \
	  test $$sz -le $$lim || { echo "stage2 is too big, bump STAGE2_SECTORS"; exit 1; }
	truncate -s $$(( $(STAGE2_SECTORS) * 512 )) $@

# kernel sources are picked up automatically, just drop a new .c in kernel/
KSRC = $(wildcard kernel/*.c)
KOBJ = $(patsubst kernel/%.c,$(BUILD)/k_%.o,$(KSRC))
HDRS = $(wildcard include/*.h)

$(BUILD)/k_%.o: kernel/%.c $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.bin: $(KOBJ) kernel/kernel.ld
	$(LD) $(LDFLAGS) -T kernel/kernel.ld $(KOBJ) -o $(BUILD)/kernel.elf
	objcopy -O binary $(BUILD)/kernel.elf $@
	@sz=$$(wc -c < $@); lim=$$(( $(KERNEL_SECTORS) * 512 )); \
	  echo "kernel: $$sz / $$lim bytes"; \
	  test $$sz -le $$lim || { echo "kernel is too big, bump KERNEL_SECTORS"; exit 1; }
	truncate -s $$(( $(KERNEL_SECTORS) * 512 )) $@

$(IMG): $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin
	cat $^ > $@
	truncate -s 1440K $@
	@echo "Built $@"

run: $(IMG)
	qemu-system-i386 -drive format=raw,file=$(IMG)

run-nogui: $(IMG)
	qemu-system-i386 -drive format=raw,file=$(IMG) -display none -serial stdio

test: $(IMG)
	@rm -f $(BUILD)/serial.log
	@echo "booting headless (8s)..."
	@timeout 8 qemu-system-i386 -drive format=raw,file=$(IMG) -display none \
		-serial file:$(BUILD)/serial.log -no-reboot >/dev/null 2>&1 || true
	@grep -q "kernel> " $(BUILD)/serial.log && echo "test: PASS" \
		|| { echo "test: FAIL"; cat $(BUILD)/serial.log 2>/dev/null; exit 1; }

clean:
	rm -rf $(BUILD)

.PHONY: all run run-nogui test clean
