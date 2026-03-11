#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
  next = seed;
}

int abs(int x) {
  return (x < 0 ? -x : x);
}

int atoi(const char* nptr) {
  int x = 0;
  while (*nptr == ' ') { nptr ++; }
  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + *nptr - '0';
    nptr ++;
  }
  return x;
}

// void *malloc(size_t size) {
//   // On native, malloc() will be called during initializaion of C runtime.
//   // Therefore do not call panic() here, else it will yield a dead recursion:
//   //   panic() -> putchar() -> (glibc) -> malloc() -> panic()
// #if !(defined(__ISA_NATIVE__) && defined(__NATIVE_USE_KLIB__))
//   panic("Not implemented");
// #endif
//   return NULL;
// }

// void free(void *ptr) {
// }

// 维护一个静态变量，记录当前堆分配到了哪里
static void *addr = NULL;

void *malloc(size_t size) {
  // 第一次调用时，初始化 addr 为堆的起始地址
  if (addr == NULL) {
    addr = heap.start;
  }

  // 简单的指针对齐（不是必须，比如 8 字节对齐）
  size = (size + 7) & ~7; 

  // 记录当前分配的地址
  void *ret = addr;
  
  // 更新 addr 指针，指向下一块空闲内存
  addr += size;

  // 检查是否堆溢出（超过了物理内存边界）
  if (addr >= heap.end) {
    printf("Heap out of memory!\n");
    return NULL;
  }

  return ret;
}

void free(void *ptr) {
  // 在这种简单的指针递增分配器中，内存无法回收。
  // 为了让程序不崩溃，留空即可（不要 panic）。
  // 对于跑分和红白机模拟器来说，只申请不释放通常没问题。
}

#endif
