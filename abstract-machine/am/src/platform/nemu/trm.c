#include <am.h>
#include <nemu.h>

extern char _heap_start;
int main(const char *args);

// define serial port
#ifndef MAINARGS_MAX_LEN
#define MAINARGS_MAX_LEN 128
#endif
// .................

Area heap = RANGE(&_heap_start, PMEM_END);
static const char mainargs[MAINARGS_MAX_LEN] = TOSTRING(MAINARGS_PLACEHOLDER); // defined in CFLAGS

void putch(char ch) {
  // outb(SERIAL_PORT, ch);
  *(volatile char *)SERIAL_PORT = ch;
}

void halt(int code) {
  nemu_trap(code);

  // should not reach here
  while (1);
}

void _trm_init() {
  // putch('A'); // <--- test serial port output
  // putch('\n');

  int ret = main(mainargs);
  halt(ret);
}
