CC      = gcc
LD      = ld
NASM    = nasm
OBJCOPY = objcopy

CFLAGS  = -m32 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -fno-asynchronous-unwind-tables -fno-builtin -Wall -Wextra -O2

OBJS = kernel_entry.o graphics.o mouse.o keyboard.o desktop.o kernel.o

all: os.img

boot.bin: boot.asm
	$(NASM) -f bin boot.asm -o boot.bin

kernel_entry.o: kernel_entry.asm
	$(NASM) -f elf32 kernel_entry.asm -o kernel_entry.o

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel.elf: $(OBJS) linker.ld
	$(LD) -m elf_i386 -T linker.ld -o kernel.elf $(OBJS)

kernel.bin: kernel.elf
	$(OBJCOPY) -O binary kernel.elf kernel.bin

os.img: boot.bin kernel.bin
	dd if=/dev/zero of=os.img bs=512 count=2880 2>/dev/null
	dd if=boot.bin   of=os.img conv=notrunc 2>/dev/null
	dd if=kernel.bin of=os.img bs=512 seek=1 conv=notrunc 2>/dev/null

run: os.img
	qemu-system-i386 -fda os.img

clean:
	rm -f *.bin *.o *.elf os.img