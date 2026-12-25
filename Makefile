# VECTORD X — single canonical line
ROOT := $(abspath .)
BUILD := $(ROOT)/build
INC := $(ROOT)/include

NASM := nasm
CC_HOST := gcc
CC_KERN := gcc
LD := ld

CFLAGS_HOST := -O2 -Wall -Wextra -std=c11 -I$(INC) -D_GNU_SOURCE
CFLAGS_KERN := -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
	-mno-red-zone -mcmodel=small -m64 -O2 -Wall -Wextra -std=c11 \
	-mno-mmx -mno-sse -mno-sse2 -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2 \
	-mgeneral-regs-only \
	-nostdlib -nostdinc -I$(INC) -DVECTORD_FREESTANDING
LDFLAGS_KERN := -nostdlib -static -z max-page-size=0x1000 -T $(ROOT)/boot/linker.ld

KERN_ASM := $(BUILD)/multiboot2.o $(BUILD)/entry.o $(BUILD)/isr.o $(BUILD)/switch.o
KERN_C := \
	$(BUILD)/serial.o \
	$(BUILD)/panic.o \
	$(BUILD)/evidence.o \
	$(BUILD)/mmap.o \
	$(BUILD)/frames.o \
	$(BUILD)/paging.o \
	$(BUILD)/heap.o \
	$(BUILD)/mm_init.o \
	$(BUILD)/vga_text.o \
	$(BUILD)/gdt.o \
	$(BUILD)/idt.o \
	$(BUILD)/pic.o \
	$(BUILD)/pit.o \
	$(BUILD)/isr_dispatch.o \
	$(BUILD)/interrupt.o \
	$(BUILD)/sched.o \
	$(BUILD)/vecoshm_guest.o \
	$(BUILD)/fusion.o \
	$(BUILD)/main.o

.PHONY: all kernel iso disk host-tests phase01 phase02 phase03 phase04 proof clean help ci ci-install

all: kernel iso host-tests

help:
	@echo "VECTORD X targets:"
	@echo "  make all|kernel|iso|disk|host-tests"
	@echo "  make phase01|phase02|phase03|proof|ci|ci-install"

# Local CI (no GitHub Actions workflow scope required)
ci:
	bash tools/vxci run

ci-install:
	bash tools/vxci install-hook

kernel: $(BUILD)/vectord-x.elf
iso: $(BUILD)/vectord-x.iso
disk: $(BUILD)/vectord-x-disk.img

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/multiboot2.o: boot/multiboot2.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@
$(BUILD)/entry.o: boot/entry.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@
$(BUILD)/isr.o: kernel/arch/x86_64/isr.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@
$(BUILD)/switch.o: kernel/scheduler/switch.asm | $(BUILD)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/serial.o: kernel/core/serial.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/panic.o: kernel/core/panic.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/evidence.o: kernel/evidence/evidence.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/mmap.o: kernel/mm/mmap.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/frames.o: kernel/mm/frames.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/paging.o: kernel/mm/paging.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/heap.o: kernel/mm/heap.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/mm_init.o: kernel/mm/mm_init.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/vga_text.o: kernel/drivers/vga_text.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/gdt.o: kernel/arch/x86_64/gdt.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/idt.o: kernel/arch/x86_64/idt.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/pic.o: kernel/arch/x86_64/pic.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/pit.o: kernel/arch/x86_64/pit.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/isr_dispatch.o: kernel/arch/x86_64/isr_dispatch.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/interrupt.o: kernel/arch/x86_64/interrupt.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/sched.o: kernel/scheduler/sched.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/vecoshm_guest.o: kernel/services/vecoshm/guest.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/fusion.o: kernel/fusion/fusion.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@
$(BUILD)/main.o: kernel/core/main.c
	$(CC_KERN) $(CFLAGS_KERN) -c $< -o $@

$(BUILD)/vectord-x.elf: $(KERN_ASM) $(KERN_C) boot/linker.ld
	$(LD) $(LDFLAGS_KERN) -o $@ $(KERN_ASM) $(KERN_C)
	@echo "kernel -> $@"
	@file $@

$(BUILD)/vectord-x.iso: $(BUILD)/vectord-x.elf boot/grub.cfg
	rm -rf $(BUILD)/iso
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/vectord-x.elf $(BUILD)/iso/boot/vectord-x.elf
	cp boot/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $@ $(BUILD)/iso 2>&1 | tail -3
	@ls -lh $@

$(BUILD)/vectord-x-disk.img: $(BUILD)/vectord-x.iso
	dd if=/dev/zero of=$@ bs=1M count=32 status=none
	dd if=$(BUILD)/vectord-x.iso of=$@ conv=notrunc status=none
	@ls -lh $@

host-tests: $(BUILD)/test_clifford $(BUILD)/test_vecoshm
	$(BUILD)/test_clifford
	$(BUILD)/test_vecoshm

$(BUILD)/clifford.o: runtime/clifford/clifford.c
	$(CC_HOST) $(CFLAGS_HOST) -c $< -o $@
$(BUILD)/test_clifford: tests/unit/test_clifford.c $(BUILD)/clifford.o
	$(CC_HOST) $(CFLAGS_HOST) -o $@ $< $(BUILD)/clifford.o -lm
$(BUILD)/test_vecoshm: tests/unit/test_vecoshm.c
	$(CC_HOST) $(CFLAGS_HOST) -o $@ $<

phase01: iso
	bash scripts/qemu_phase01_proof.sh
phase02: iso
	bash scripts/qemu_phase02_proof.sh
phase03: iso
	bash scripts/qemu_phase03_proof.sh
phase04: iso
	bash scripts/qemu_phase04_proof.sh

proof: host-tests phase04
	@echo "==== VECTORD X PROOF SUMMARY ===="
	@cat proof/phase01.result 2>/dev/null || true
	@cat proof/phase02.result 2>/dev/null || true
	@cat proof/phase03.result 2>/dev/null || true
	@cat proof/phase04.result
	@echo "HOST_CLIFFORD=PASS"
	@echo "HOST_VECOSHM=PASS"

clean:
	rm -rf $(BUILD)
	rm -f proof/qemu-phase*.log proof/gui-*.ppm proof/gui-*.png
