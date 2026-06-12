CC = gcc
ASM = nasm
LD = ld
CFLAGS = -m32 -ffreestanding -fno-stack-protector -nostdlib -nostdinc -fno-builtin -Wall -Wextra
LDFLAGS = -m elf_i386 -T link.ld

all: kernel

kernel_asm.o: kernel.asm
	$(ASM) -f elf32 kernel.asm -o kernel_asm.o

kernel.o: kernel.c
	$(CC) $(CFLAGS) -c kernel.c -o kernel.o

shell.o: shell.c shell.h commands.h fs.h
	$(CC) $(CFLAGS) -c shell.c -o shell.o

fs.o: fs.c fs.h
	$(CC) $(CFLAGS) -c fs.c -o fs.o

# ИСПРАВЛЕНО: commands.c -> commands.o, а не commands.c
commands.o: commands.c commands.h fs.h shell.h
	$(CC) $(CFLAGS) -c commands.c -o commands.o

kernel: kernel_asm.o kernel.o shell.o fs.o commands.o
	$(LD) $(LDFLAGS) -o kernel kernel_asm.o kernel.o shell.o fs.o commands.o

clean:
	rm -f *.o kernel

run: kernel
	qemu-system-i386 -kernel kernel

run-debug: kernel
	qemu-system-i386 -kernel kernel -s -S

.PHONY: clean run run-debug
