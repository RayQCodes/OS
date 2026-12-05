#ifndef KERNEL_H
#define KERNEL_H

#include <stddef.h>

#define VGA_WIDTH 80
#define VGA_HEIGHT 20
#define PEACHOS_MAX_PATH 108

#define ERROR(value) (void*)(value)
#define ERROR_I(value) (int)(value)
#define ISERR(value) ((int)value < 0)

void kernel_main();
void print(const char* str);
void terminal_write(const char* buffer, size_t size);
void panic(const char * message);


void kernel_page();
void kernel_registers();

#endif
