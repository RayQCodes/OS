CROSS ?= i686-elf-
ARCH_FLAGS ?= -m32
NASM ?= nasm
DEMO_SOURCE ?= blank.asm

all:
	mkdir -p build
	$(NASM) -f elf $(DEMO_SOURCE) -o ./build/blank.o
	$(CROSS)gcc $(ARCH_FLAGS) -fno-pie -no-pie -g -T ./linker.ld -o ./blank.bin -ffreestanding -O0 -nostdlib -g ./build/blank.o

clean:
	rm -rf ./build/blank.o
