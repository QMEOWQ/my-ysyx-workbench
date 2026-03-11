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

#include "sdb.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  char expr[128];
  word_t last_val;
} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL;   // 已使用链表
static WP *free_ = NULL;  // 空闲链表

void wp_dump();

void init_wp_pool() 
{
  for (int i = 0; i < NR_WP; i++) 
  {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
    wp_pool[i].expr[0] = '\0';
    wp_pool[i].last_val = 0;
  }
  head = NULL;
  free_ = wp_pool;
}

// 从空闲池分配 watchpoint
WP* new_wp() 
{
  if (!free_) assert(0 && "No free watchpoint available");

  WP *wp = free_;
  free_ = free_->next;

  wp->next = head;
  head = wp;

  wp->expr[0] = '\0';
  wp->last_val = 0;

  return wp;
}

// 释放 watchpoint 回到空闲池
void free_wp(WP *wp) 
{
  assert(wp);

  WP *prev = NULL, *cur = head;
  bool found = false;

  while (cur) 
  {
    if (cur == wp) 
    {
      if (!prev) head = cur->next;
      else prev->next = cur->next;
      found = true;
      break;
    }
    prev = cur;
    cur = cur->next;
  }

  assert(found && "free_wp: wp not found in head list");

  wp->next = free_;
  free_ = wp;
}


void set_watchpoint(char *e) {
  WP *wp = new_wp();

  strncpy(wp->expr, e, sizeof(wp->expr) - 1);
  wp->expr[sizeof(wp->expr) - 1] = '\0';

  bool success = true;
  wp->last_val = expr(wp->expr, &success);

  if (!success) {
    printf("Bad expression: %s\n", wp->expr);
    free_wp(wp);
    return;
  }

  printf("Watchpoint %d set on %s, initial value = %u\n",
         wp->NO, wp->expr, wp->last_val);

  wp_dump();
}

void delete_watchpoint(int no) {
  WP *cur = head;
  while (cur) 
  {
    if (cur->NO == no) 
    {
      free_wp(cur);
      printf("Watchpoint %d deleted.\n", no);
      return;
    }
    cur = cur->next;
  }

  printf("No watchpoint number %d.\n", no);

  wp_dump();
}

bool check_watchpoint() 
{
  WP *wp = head;
  bool triggered = false;

  while (wp) 
  {
    bool success = true;
    word_t new_val = expr(wp->expr, &success);

    if (!success) 
    {
      printf("Bad expression in watchpoint %d\n", wp->NO);
      wp = wp->next;
      continue;
    }

    if (new_val != wp->last_val) 
    {
      printf("Watchpoint %d triggered!\n", wp->NO);
      printf("  expr = %s\n", wp->expr);
      printf("  old value = %u\n", wp->last_val);
      printf("  new value = %u\n", new_val);

      wp->last_val = new_val;
      triggered = true;

      wp_dump();
    }

    wp = wp->next;
  }

  return triggered;
}

void wp_dump() 
{
  WP *p;

  printf("=== Active watchpoints ===\n");
  for (p = head; p; p = p->next) 
  {
    printf("  WP %d: %s = %u\n", p->NO, p->expr, p->last_val);
  }

  printf("=== Free watchpoints ===\n");
  int cnt = 0;
  for (p = free_; p; p = p->next) cnt++;
  printf("  free count = %d\n", cnt);
}


// #include "sdb.h"
// // #include "watchpoint.h"
// #include <string.h>

// #define NR_WP 32

// typedef struct watchpoint {
//   int NO;
//   struct watchpoint *next;

//   /* TODO: Add more members if necessary */
//   char expr[128];     // 监视的表达式
//   word_t last_val;    // 上一次的值
// } WP;

// static WP wp_pool[NR_WP] = {};
// static WP *head = NULL, *free_ = NULL;

// void init_wp_pool() {
//   int i;
//   for (i = 0; i < NR_WP; i ++) {
//     wp_pool[i].NO = i;
//     wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
//   }

//   head = NULL;
//   free_ = wp_pool;
// }

// /* TODO: Implement the functionality of watchpoint */
// void set_watchpoint(char *e) {
//   if (free_ == NULL) {
//     printf("No free watchpoint.\n");
//     return;
//   }

//   WP *wp = free_;
//   free_ = free_->next;

//   wp->next = head;
//   head = wp;

//   strncpy(wp->expr, e, sizeof(wp->expr) - 1);
//   wp->expr[sizeof(wp->expr) - 1] = '\0';

//   bool success = true;
//   wp->last_val = expr(wp->expr, &success);

//   if (!success) {
//     printf("Bad expression: %s\n", wp->expr);
//     return;
//   }

//   printf("Watchpoint %d set on %s, initial value = %u\n",
//          wp->NO, wp->expr, wp->last_val);
// }

// void delete_watchpoint(int no) {
//   WP *prev = NULL;
//   WP *cur = head;

//   while (cur != NULL) {
//     if (cur->NO == no) {
//       if (prev == NULL) {
//         head = cur->next;
//       } else {
//         prev->next = cur->next;
//       }

//       cur->next = free_;
//       free_ = cur;

//       printf("Watchpoint %d deleted.\n", no);
//       return;
//     }
//     prev = cur;
//     cur = cur->next;
//   }

//   printf("No watchpoint number %d.\n", no);
// }

// bool check_watchpoint() {
//   WP *wp = head;
//   bool triggered = false;

//   while (wp != NULL) {
//     bool success = true;
//     word_t new_val = expr(wp->expr, &success);

//     if (!success) {
//       printf("Bad expression in watchpoint %d\n", wp->NO);
//       wp = wp->next;
//       continue;
//     }

//     if (new_val != wp->last_val) {
//       printf("Watchpoint %d triggered!\n", wp->NO);
//       printf("  expr = %s\n", wp->expr);
//       printf("  old value = %u\n", wp->last_val);
//       printf("  new value = %u\n", new_val);

//       wp->last_val = new_val;
//       triggered = true;
//     }

//     wp = wp->next;
//   }

//   return triggered;
// }
