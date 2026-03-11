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

#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <memory/paddr.h>
#include <math.h>

enum {
  TK_NOTYPE = 256, 
  // TK_EQ,

  /* TODO: Add more token types */
  TK_NUM, // number

  TK_DEC,
  TK_HEX,
  TK_REG,

  TK_EQ,      // ==
  TK_NEQ,     // !=
  TK_AND,     // &&

  TK_DEREF,   // *
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attentiruleon to the precedence level of different rules.
   */
  {" +", TK_NOTYPE},              // 空格
  {"\\+", '+'},                   // +
  {"-", '-'},
  {"\\*", '*'},
  {"/", '/'},
  {"==", TK_EQ},
  {"!=", TK_NEQ},
  {"&&", TK_AND},
  {"\\(", '('},
  {"\\)", ')'},
  {"\\$[a-zA-Z0-9]+", TK_REG},
  {"0[xX][0-9a-fA-F]+", TK_NUM},  // 十六进制(必须放在十进制前)
  {"[0-9]+", TK_NUM},             // 十进制
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static word_t eval(int l, int r, bool *success);

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;

          case TK_NUM:
            tokens[nr_token].type = TK_NUM;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            break;

          default:
            tokens[nr_token].type = rules[i].token_type;
            nr_token++;
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

// word_t expr(char *e, bool *success) {
//   if (!make_token(e)) {
//     *success = false;
//     return 0;
//   }

//   /* TODO: Insert codes to evaluate the expression. */
//   if(nr_token == 1 && tokens[0].type == TK_NUM)
//   {
//     *success = true;
//     return strtoul(tokens[0].str, NULL, 0);
//   }

//   if (nr_token == 3 &&
//       tokens[0].type == TK_NUM &&
//       tokens[2].type == TK_NUM) 
//   {
//     word_t a = strtoul(tokens[0].str, NULL, 0);
//     word_t b = strtoul(tokens[2].str, NULL, 0);

//     *success = true;

//     if (tokens[1].type == '+') return a + b;
//     if (tokens[1].type == TK_EQ) return a == b;
//   }

//   *success = false;
//   return 0;
// }

word_t expr(char *e, bool *success) 
{
  if (!make_token(e)) 
  {
    *success = false;
    return 0;
  }

  *success = true;

  /* DEREF 处理 */
  for (int i = 0; i < nr_token; i++) 
  {
    if (tokens[i].type == '*') 
    {
      if (i == 0 ||
          tokens[i-1].type == '(' ||
          tokens[i-1].type == '+' ||
          tokens[i-1].type == '-' ||
          tokens[i-1].type == '*' ||
          tokens[i-1].type == '/' ||
          tokens[i-1].type == TK_EQ ||
          tokens[i-1].type == TK_NEQ ||
          tokens[i-1].type == TK_AND) 
      {
        tokens[i].type = TK_DEREF;
      }
    }
  }

  return eval(0, nr_token - 1, success);
}

// 检查括号
static bool check_parentheses(int l, int r) 
{
  if (tokens[l].type != '(' || tokens[r].type != ')') return false;
  int cnt = 0;

  for (int i = l; i <= r; i++) 
  {
    if (tokens[i].type == '(') cnt++;
    if (tokens[i].type == ')') cnt--;
    if (cnt == 0 && i < r) return false;
  }

  return cnt == 0;
}

// 优先级
static int priority(int type) 
{
  switch (type) {
    case TK_AND: return 1;
    case TK_EQ:
    case TK_NEQ: return 2;
    case '+':
    case '-': return 3;
    case '*':
    case '/': return 4;
    // case TK_DEREF: return 5; 在eval()中单独处理
    default: return 0;
  }
}

// 主运算符
static int find_main_op(int l, int r) 
{
  int min_pri = 100, pos = -1, cnt = 0;

  for (int i = l; i <= r; i++) 
  {
    if (tokens[i].type == '(') cnt++;
    else if (tokens[i].type == ')') cnt--;
    else if (cnt == 0) 
    {
      int type = tokens[i].type;

      // 跳过一元运算符
      if (type == TK_DEREF) continue;

      int pri = priority(type);
      if (pri > 0 && pri < min_pri) 
      {
        min_pri = pri;
        pos = i;
      }
    }
  }

  return pos;
}


static word_t eval(int l, int r, bool *success) 
{
  if (l > r) 
  {
    *success = false;
    return 0;
  }

  if (l == r) 
  {
    if (tokens[l].type == TK_NUM)
      return strtoul(tokens[l].str, NULL, 0);
    if (tokens[l].type == TK_REG)
      return isa_reg_str2val(tokens[l].str + 1, success);
    *success = false;
    return 0;
  }

  if (check_parentheses(l, r))
    return eval(l + 1, r - 1, success);

  int op = find_main_op(l, r);
  if (op < 0) {
    // 处理一元 *
    if (tokens[l].type == TK_DEREF) 
    {
      word_t addr = eval(l + 1, r, success);
      return paddr_read(addr, 4);
    }

    *success = false;
    return 0;
  }

  // if (tokens[op].type == TK_DEREF) 
  // {
  //   word_t addr = eval(op + 1, r, success);
  //   return paddr_read(addr, 4);
  // }

  word_t val1 = eval(l, op - 1, success);
  word_t val2 = eval(op + 1, r, success);

  switch (tokens[op].type) 
  {
    case '+': return val1 + val2;
    case '-': return val1 - val2;
    case '*': return val1 * val2;
    case '/':
      if (val2 == 0) 
      {
          printf("Error: division by zero\n");
          return (word_t)-1;
      }
      return val1 / val2;
    case TK_EQ: return val1 == val2;
    case TK_NEQ: return val1 != val2;
    case TK_AND: return val1 && val2;
  }

  *success = false;
  return 0;
}
