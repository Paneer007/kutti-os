# ============================================================
# Tools
# ============================================================

QEMU     := qemu-system-riscv32
CC       := ccache /opt/homebrew/opt/llvm/bin/clang
OBJCOPY  := /opt/homebrew/opt/llvm/bin/llvm-objcopy

# ============================================================
# Flags
# ============================================================

CFLAGS := -std=c11 -O2 -g3 -Wall -Wextra \
          --target=riscv32-unknown-elf -fuse-ld=lld \
          -fno-stack-protector -ffreestanding -nostdlib

# ============================================================
# Directories
# ============================================================

BUILDDIR := build

# Ensure build dir exists
$(shell mkdir -p $(BUILDDIR))

# ============================================================
# Sources & Outputs
# ============================================================

SHELL_SRCS   := src/user/shell.c src/user/user.c src/common.c
KERNEL_SRCS  := src/kernel/kernel.c src/kernel/mem.c src/kernel/sbi.c src/kernel/virtio.c src/kernel/fs.c src/kernel/proc.c src/kernel/trap.c src/common.c

SHELL_ELF    := $(BUILDDIR)/shell.elf
SHELL_BIN    := $(BUILDDIR)/shell.bin
SHELL_BIN_O  := $(BUILDDIR)/shell.bin.o
KERNEL_ELF   := $(BUILDDIR)/kernel.elf
DISK_TAR     := $(BUILDDIR)/disk.tar

# ============================================================
# Phonies
# ============================================================

.PHONY: all run clean

all: $(KERNEL_ELF) $(DISK_TAR)

# ============================================================
# Shell Build
# ============================================================

$(SHELL_ELF): $(SHELL_SRCS) user.ld
	$(CC) $(CFLAGS) -Isrc -Wl,-Tuser.ld -Wl,-Map=$(BUILDDIR)/shell.map \
		-o $@ $(SHELL_SRCS)

$(SHELL_BIN): $(SHELL_ELF)
	$(OBJCOPY) --set-section-flags .bss=alloc,contents \
		-O binary $< $@

$(SHELL_BIN_O): $(SHELL_BIN)
	# Copy to project root so objcopy sees plain "shell.bin"
	cp $(SHELL_BIN) ./shell.bin
	$(OBJCOPY) -Ibinary -Oelf32-littleriscv shell.bin $(SHELL_BIN_O)
	rm ./shell.bin

# ============================================================
# Kernel Build
# ============================================================

$(KERNEL_ELF): $(KERNEL_SRCS) $(SHELL_BIN_O) kernel.ld
	$(CC) $(CFLAGS) -Isrc -Wl,-Tkernel.ld -Wl,-Map=$(BUILDDIR)/kernel.map \
		-o $@ $(KERNEL_SRCS) $(SHELL_BIN_O)

# ============================================================
# Disk Image
# ============================================================

$(DISK_TAR): disk/*.txt
	( cd disk && tar cf ../$(DISK_TAR) --format=ustar *.txt )

# ============================================================
# Run in QEMU
# ============================================================

run: $(KERNEL_ELF) $(DISK_TAR)
	$(QEMU) -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
		-d unimp,guest_errors,int,cpu_reset -D $(BUILDDIR)/qemu.log \
		-drive id=drive0,file=$(DISK_TAR),format=raw,if=none \
		-device virtio-blk-device,drive=drive0,bus=virtio-mmio-bus.0 \
		-kernel $(KERNEL_ELF)

# ============================================================
# Cleanup
# ============================================================

clean:
	rm -rf $(BUILDDIR)