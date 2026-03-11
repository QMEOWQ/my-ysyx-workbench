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

#include <common.h>
#include <utils.h>

extern uint64_t g_nr_guest_inst;

// 声明反汇编函数
void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);

// ================== ITRACE (指令踪迹) ==================

#define CONFIG_ITRACE_BSIZE 16

typedef struct ItraceNode {
  word_t pc;
  uint32_t inst;
  struct ItraceNode *next;
} ItraceNode;

static ItraceNode iringbuf[CONFIG_ITRACE_BSIZE];
static ItraceNode *iringbufNow = NULL;

void init_iringbuf(void) 
{
  iringbufNow = &iringbuf[CONFIG_ITRACE_BSIZE - 1];
  for (int i = 0; i < CONFIG_ITRACE_BSIZE; i++) 
  {
    iringbuf[i].next = &iringbuf[(i + 1) % CONFIG_ITRACE_BSIZE];
    iringbuf[i].pc = 0;
    iringbuf[i].inst = 0;
  }
}

void push_inst(word_t pc, uint32_t inst) 
{
  if (iringbufNow == NULL) return; // 防止未初始化
  iringbufNow = iringbufNow->next;
  iringbufNow->pc = pc;
  iringbufNow->inst = inst;
}

void display_iringbuf(void) 
{
  if (iringbufNow == NULL) return;
  
  printf("Most recently executed instructions:\n");
  char buf[128];
  ItraceNode *p = iringbufNow->next; // 从当前位置的下一个开始（最早的记录）
  
  for (int i = 0; i < CONFIG_ITRACE_BSIZE; i++) 
  {
    if (p->pc != 0) // 跳过空记录
    { 
      // char disasm_buf[128]; 

      // === 加宏保护 ===
      #ifdef CONFIG_ITRACE
      // 1. 生成反汇编
      disassemble(buf, sizeof(buf), p->pc, (uint8_t *)&p->inst, 4);
      #else
      // 如果关闭了 Trace，就显示占位符
      snprintf(buf, sizeof(buf), "Disassembly N/A");
      #endif
      // ========================

      // 2. 打印格式：标记 PC: 机器码 反汇编
      // 生成机器码字符串
      uint8_t *b = (uint8_t *)&p->inst;
      printf("%sPC: " FMT_WORD ": %02x %02x %02x %02x %s\n", 
             (p == iringbufNow) ? " ---> " : "      ",
             p->pc, b[0], b[1], b[2], b[3], buf);
    }
    p = p->next;
  }
}

// ================== MTRACE (内存踪迹) ==================

#define CONFIG_MTRACE_BSIZE 16

enum { T_READ, T_WRITE };

typedef struct MtraceNode {
  int type;
  int len;
  word_t data;
  paddr_t addr;
  struct MtraceNode *next;
} MtraceNode;

static MtraceNode mringbuf[CONFIG_MTRACE_BSIZE];
static MtraceNode *mringbufNow = NULL;

void init_mringbuf(void) 
{
  mringbufNow = &mringbuf[CONFIG_MTRACE_BSIZE - 1];
  for (int i = 0; i < CONFIG_MTRACE_BSIZE; i++) 
  {
    mringbuf[i].next = &mringbuf[(i + 1) % CONFIG_MTRACE_BSIZE];
    mringbuf[i].type = T_READ;
    mringbuf[i].len = 0;
    mringbuf[i].data = 0;
    mringbuf[i].addr = 0;
  }
}

void push_read(paddr_t addr, int len, word_t data) 
{
  if (mringbufNow == NULL) return;
  mringbufNow = mringbufNow->next;
  mringbufNow->type = T_READ;
  mringbufNow->addr = addr;
  mringbufNow->len = len;
  mringbufNow->data = data;
}

void push_write(paddr_t addr, int len, word_t data) 
{
  if (mringbufNow == NULL) return;
  mringbufNow = mringbufNow->next;
  mringbufNow->type = T_WRITE;
  mringbufNow->addr = addr;
  mringbufNow->len = len;
  mringbufNow->data = data;
}

void display_mringbuf(void) 
{
  if (mringbufNow == NULL) return;

  printf("Most recent memory accesses:\n");
  MtraceNode *p = mringbufNow->next;

  for (int i = 0; i < CONFIG_MTRACE_BSIZE; i++) {
    if (p->len != 0) { // len为0视为空记录
      printf("%s%s at " FMT_PADDR ", len: %d, data: " FMT_WORD "\n",
             (p == mringbufNow) ? " ---> " : "      ",
             (p->type == T_WRITE) ? "Write" : "Read ",
             p->addr, p->len, p->data);
    }
    p = p->next;
  }
}

#ifndef CONFIG_TARGET_AM
FILE *log_fp = NULL;

void init_log(const char *log_file) {
  log_fp = stdout;
  if (log_file != NULL) {
    FILE *fp = fopen(log_file, "w");
    Assert(fp, "Can not open '%s'", log_file);
    log_fp = fp;
  }
  Log("Log is written to %s", log_file ? log_file : "stdout");
}

bool log_enable() {
  return MUXDEF(CONFIG_TRACE, (g_nr_guest_inst >= CONFIG_TRACE_START) &&
         (g_nr_guest_inst <= CONFIG_TRACE_END), false);
}
#endif
