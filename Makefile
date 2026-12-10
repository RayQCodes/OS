CROSS ?= i686-elf-
KERNEL_CC = $(CROSS)gcc
KERNEL_LD = $(CROSS)ld
ARCH_FLAGS ?= -m32
NASM ?= nasm
RESTRICTED ?= 0

ifeq ($(RESTRICTED),1)
BOOT_PROFILE_FLAGS = -DPEACHOS_RESTRICT_BOOT
endif

FILES = ./build/kernel.asm.o ./build/kernel.o ./build/idt/idt.asm.o ./build/idt/idt.o ./build/memory/memory.o ./build/io/io.asm.o ./build/memory/heap/heap.o ./build/memory/heap/kheap.o ./build/memory/paging/paging.o ./build/memory/paging/paging.asm.o ./build/disk/disk.o ./build/string/string.o ./build/fs/pparser.o ./build/disk/streamer.o ./build/fs/file.o ./build/fs/fat/fat16.o ./build/gdt/gdt.o ./build/gdt/gdt.asm.o ./build/task/tss.asm.o ./build/task/task.o ./build/task/process.o ./build/task/task.asm.o  ./build/isr80h/isr80h.o ./build/isr80h/misc.o ./build/isr80h/io.o ./build/isr80h/security.o ./build/isr80h/audit_view.o ./build/keyboard/keyboard.o ./build/keyboard/classic.o

INCLUDES = -I./src

FLAGS = -fno-pie -fno-stack-protector -g -ffreestanding -falign-jumps -falign-functions -falign-labels -falign-loops -fstrength-reduce -fomit-frame-pointer -finline-functions -Wno-unused-function -fno-builtin -Werror -Wno-unused-label -Wno-cpp -Wno-unused-parameter -nostdlib -nostartfiles -nodefaultlibs -Wall -O0

.PHONY: all user_programs user_programs_clean prepare_build force_profile_check

all: ./bin/os.bin ./bin/kernel.bin user_programs

prepare_build:
	mkdir -p bin $(sort $(dir $(FILES)))

$(FILES) ./bin/boot.bin: | prepare_build

./bin/os.bin: ./bin/boot.bin ./bin/kernel.bin user_programs scripts/make-image.py hello.txt
	python3 scripts/make-image.py $@ bin/boot.bin bin/kernel.bin hello.txt programs/blank/blank.bin

./bin/kernel.bin: $(FILES)
	$(KERNEL_LD) -m elf_i386 -g -relocatable $(FILES) -o ./build/kernelfull.o
	$(KERNEL_CC) $(ARCH_FLAGS) $(FLAGS) -no-pie -T ./src/linker.ld -o ./bin/kernel.bin -ffreestanding -O0 -nostdlib ./build/kernelfull.o

./bin/boot.bin: ./src/boot/boot.asm
	$(NASM) -f bin ./src/boot/boot.asm -o ./bin/boot.bin

./build/kernel.asm.o: ./src/kernel.asm
	$(NASM) -f elf -g ./src/kernel.asm -o ./build/kernel.asm.o

# Refresh kernel.o when switching boot profiles, even without make -B.
build/boot-profile: force_profile_check | prepare_build
	@if test "$$(cat $@ 2>/dev/null)" != "$(RESTRICTED)"; then printf '%s\n' "$(RESTRICTED)" > $@; fi

./build/kernel.o: ./src/kernel.c build/boot-profile
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) $(FLAGS) $(BOOT_PROFILE_FLAGS) -std=gnu99 -c ./src/kernel.c -o ./build/kernel.o

./build/idt/idt.asm.o: ./src/idt/idt.asm
	$(NASM) -f elf -g ./src/idt/idt.asm -o ./build/idt/idt.asm.o

./build/idt/idt.o: ./src/idt/idt.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/idt $(FLAGS) -std=gnu99 -c ./src/idt/idt.c -o ./build/idt/idt.o

./build/memory/memory.o: ./src/memory/memory.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/memory $(FLAGS) -std=gnu99 -c ./src/memory/memory.c -o ./build/memory/memory.o

./build/io/io.asm.o: ./src/io/io.asm
	$(NASM) -f elf -g ./src/io/io.asm -o ./build/io/io.asm.o

./build/memory/heap/heap.o: ./src/memory/heap/heap.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/memory/heap $(FLAGS) -std=gnu99 -c ./src/memory/heap/heap.c -o ./build/memory/heap/heap.o

./build/memory/heap/kheap.o: ./src/memory/heap/kheap.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/memory/heap $(FLAGS) -std=gnu99 -c ./src/memory/heap/kheap.c -o ./build/memory/heap/kheap.o

./build/memory/paging/paging.o: ./src/memory/paging/paging.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/memory/paging $(FLAGS) -std=gnu99 -c ./src/memory/paging/paging.c -o ./build/memory/paging/paging.o

./build/memory/paging/paging.asm.o: ./src/memory/paging/paging.asm
	$(NASM) -f elf -g ./src/memory/paging/paging.asm -o ./build/memory/paging/paging.asm.o
./build/disk/disk.o: ./src/disk/disk.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/disk $(FLAGS) -std=gnu99 -c ./src/disk/disk.c -o ./build/disk/disk.o

./build/string/string.o: ./src/string/string.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/string $(FLAGS) -std=gnu99 -c ./src/string/string.c -o ./build/string/string.o

./build/fs/pparser.o: ./src/fs/pparser.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/fs $(FLAGS) -std=gnu99 -c ./src/fs/pparser.c -o ./build/fs/pparser.o

./build/disk/streamer.o: ./src/disk/streamer.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/disk $(FLAGS) -std=gnu99 -c ./src/disk/streamer.c -o ./build/disk/streamer.o

./build/fs/file.o: ./src/fs/file.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/fs $(FLAGS) -std=gnu99 -c ./src/fs/file.c -o ./build/fs/file.o

./build/fs/fat/fat16.o: ./src/fs/fat/fat16.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/fs -I./src/fs/fat $(FLAGS) -std=gnu99 -c ./src/fs/fat/fat16.c -o ./build/fs/fat/fat16.o

./build/gdt/gdt.o: ./src/gdt/gdt.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/gdt $(FLAGS) -std=gnu99 -c ./src/gdt/gdt.c -o ./build/gdt/gdt.o

./build/gdt/gdt.asm.o: ./src/gdt/gdt.asm
	$(NASM) -f elf -g ./src/gdt/gdt.asm -o ./build/gdt/gdt.asm.o


./build/task/tss.asm.o: ./src/task/tss.asm
	$(NASM) -f elf -g ./src/task/tss.asm -o ./build/task/tss.asm.o
./build/task/task.o: ./src/task/task.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/task $(FLAGS) -std=gnu99 -c ./src/task/task.c -o ./build/task/task.o

./build/task/process.o: ./src/task/process.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/task $(FLAGS) -std=gnu99 -c ./src/task/process.c -o ./build/task/process.o

./build/task/task.asm.o: ./src/task/task.asm
	$(NASM) -f elf -g ./src/task/task.asm -o ./build/task/task.asm.o
user_programs:
	cd ./programs/blank && $(MAKE) all CROSS="$(CROSS)" ARCH_FLAGS="$(ARCH_FLAGS)" NASM="$(NASM)"

user_programs_clean:
	cd ./programs/blank && $(MAKE) clean
./build/isr80h/isr80h.o: ./src/isr80h/isr80h.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/isr80h $(FLAGS) -std=gnu99 -c ./src/isr80h/isr80h.c -o ./build/isr80h/isr80h.o

./build/isr80h/misc.o: ./src/isr80h/misc.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/isr80h $(FLAGS) -std=gnu99 -c ./src/isr80h/misc.c -o ./build/isr80h/misc.o
./build/isr80h/io.o: ./src/isr80h/io.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/isr80h $(FLAGS) -std=gnu99 -c ./src/isr80h/io.c -o ./build/isr80h/io.o
./build/keyboard/keyboard.o: ./src/keyboard/keyboard.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/keyboard $(FLAGS) -std=gnu99 -c ./src/keyboard/keyboard.c -o ./build/keyboard/keyboard.o
./build/keyboard/classic.o: ./src/keyboard/classic.c
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) -I./src/keyboard $(FLAGS) -std=gnu99 -c ./src/keyboard/classic.c -o ./build/keyboard/classic.o

./build/isr80h/security.o: src/isr80h/security.c src/isr80h/security.h src/isr80h/isr80h.h
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) $(FLAGS) -std=gnu99 -c $< -o $@

./build/isr80h/audit_view.o: src/isr80h/audit_view.c src/isr80h/security.h src/isr80h/audit_view.h
	$(KERNEL_CC) $(ARCH_FLAGS) $(INCLUDES) $(FLAGS) -std=gnu99 -c $< -o $@

./build/idt/idt.o ./build/task/process.o ./build/kernel.o: src/isr80h/security.h src/task/process.h
./build/idt/idt.o ./build/isr80h/isr80h.o ./build/isr80h/io.o ./build/isr80h/misc.o: src/idt/idt.h
./build/isr80h/io.o ./build/isr80h/misc.o ./build/isr80h/isr80h.o: src/isr80h/io.h src/isr80h/misc.h
./build/isr80h/isr80h.o: src/isr80h/isr80h.h src/isr80h/audit_view.h
