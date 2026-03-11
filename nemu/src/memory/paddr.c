/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <memory/host.h>
#include <memory/paddr.h>
#include <device/mmio.h>
#include <isa.h>

#if   defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else // CONFIG_PMEM_GARRAY
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

uint8_t* guest_to_host(paddr_t paddr) { return pmem + paddr - CONFIG_MBASE; }
paddr_t host_to_guest(uint8_t *haddr) { return haddr - pmem + CONFIG_MBASE; }

static word_t pmem_read(paddr_t addr, int len) {
  word_t ret = host_read(guest_to_host(addr), len);
  return ret;
}

static void pmem_write(paddr_t addr, int len, word_t data) {
  host_write(guest_to_host(addr), len, data);
}

static void out_of_bound(paddr_t addr) {
  panic("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR ", " FMT_PADDR "] at pc = " FMT_WORD,
      addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
}

void init_mem() {
#if   defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT, PMEM_RIGHT);
}

word_t paddr_read(paddr_t addr, int len) {
  // 1. 访问物理内存 (PMEM)
  if (likely(in_pmem(addr))) {
    word_t ret = pmem_read(addr, len);
    #ifdef CONFIG_MTRACE
    push_read(addr, len, ret);
    #endif
    return ret;
  }

  // 2. 访问设备 (MMIO)
  #ifdef CONFIG_DEVICE
  word_t ret = mmio_read(addr, len);
  #ifdef CONFIG_MTRACE
  push_read(addr, len, ret);
  #endif
  return ret;
  #endif

  // 3. 地址越界
  out_of_bound(addr);
  return 0;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  // 1. 访问物理内存 (PMEM)
  if (likely(in_pmem(addr))) {
    pmem_write(addr, len, data);
    #ifdef CONFIG_MTRACE
    push_write(addr, len, data);
    #endif
    return;
  }

  // 2. 访问设备 (MMIO)
  #ifdef CONFIG_DEVICE
  
  // // === 调试代码：强制拦截串口输出 ===
  // // 0xa00003f8 是 RISC-V NEMU 约定的串口地址
  // // 如果程序真的在写串口，这里一定会打印出来
  // if (addr == 0xa00003f8) {
  //     putchar((char)data);
  //     fflush(stdout); // 强制刷新缓存，防止输出被卡住
  // }
  // // ===============================

  #ifdef CONFIG_MTRACE
  push_write(addr, len, data);
  #endif
  
  mmio_write(addr, len, data);
  return;
  #endif

  // 3. 地址越界
  out_of_bound(addr);
}

// #include <memory/host.h>
// #include <memory/paddr.h>
// #include <device/mmio.h>
// #include <isa.h>

// #if   defined(CONFIG_PMEM_MALLOC)
// static uint8_t *pmem = NULL;
// #else // CONFIG_PMEM_GARRAY
// static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
// #endif

// uint8_t* guest_to_host(paddr_t paddr) { return pmem + paddr - CONFIG_MBASE; }
// paddr_t host_to_guest(uint8_t *haddr) { return haddr - pmem + CONFIG_MBASE; }

// static word_t pmem_read(paddr_t addr, int len) {
//   word_t ret = host_read(guest_to_host(addr), len);
//   return ret;
// }

// static void pmem_write(paddr_t addr, int len, word_t data) {
//   host_write(guest_to_host(addr), len, data);
// }

// static void out_of_bound(paddr_t addr) {
//   panic("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR ", " FMT_PADDR "] at pc = " FMT_WORD,
//       addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
// }

// void init_mem() {
// #if   defined(CONFIG_PMEM_MALLOC)
//   pmem = malloc(CONFIG_MSIZE);
//   assert(pmem);
// #endif
//   IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
//   Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT, PMEM_RIGHT);
// }

// word_t paddr_read(paddr_t addr, int len) {
//   // 1. 访问物理内存（PMEM）
//   if (likely(in_pmem(addr))) 
//   {
//     word_t ret = pmem_read(addr, len);
    
//     // === 记录PMEM读取 push_read ===
//     #ifdef CONFIG_MTRACE
//     push_read(addr, len, ret);
//     #endif
//     // ======================
    
//     return ret;
//   } 

//   // 2. 访问设备内存（MMIO）
//   // IFDEF(CONFIG_DEVICE, return mmio_read(addr, len));

//   #ifdef CONFIG_DEVICE
//   // 假设 mmio_read 会处理好映射查找，如果找不到通常会在内部处理或返回默认值
//   word_t ret = mmio_read(addr, len);
  
//   // === 新增：记录 MMIO 读取 ===
//   // 这对调试设备非常有用，能看到 CPU 从设备寄存器读到了什么
//   #ifdef CONFIG_MTRACE
//   push_read(addr, len, ret);
//   #endif
//   // ==========================

//   return ret;
//   #endif

//   // 3. 地址越界
//   out_of_bound(addr);
//   return 0;
// }

// void paddr_write(paddr_t addr, int len, word_t data) {
//   // 1. 访问物理内存（PMEM）
//   if (likely(in_pmem(addr))) 
//   {
//     pmem_write(addr, len, data);
    
//     // === 记录PMEM写入 push_write ===
//     #ifdef CONFIG_MTRACE
//     push_write(addr, len, data);
//     #endif
//     // =======================
    
//     return;
//   }
  
//   // 2. 访问设备内存（MMIO）
//   // IFDEF(CONFIG_DEVICE, mmio_write(addr, len, data); return);

//   #ifdef CONFIG_DEVICE
//   // === 新增：记录 MMIO 写入 ===
//   // 记录 CPU 向设备寄存器写了什么命令/数据
//   #ifdef CONFIG_MTRACE
//   push_write(addr, len, data);
//   #endif
//   // ==========================
  
//   mmio_write(addr, len, data);
//   return;
//   #endif


//   // 3. 地址越界
//   out_of_bound(addr);
// }
