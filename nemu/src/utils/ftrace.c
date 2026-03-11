#include <common.h>
#include <utils.h>

// 声明 elf.c 中的查找函数 (不需要暴露给 utils.h)
const char* find_func_name(vaddr_t addr);

static int call_depth = 0;

void ftrace_call(vaddr_t pc, vaddr_t target) 
{
    if (call_depth < 0) call_depth = 0;
    
    // 打印 PC
    printf("0x%08x:", pc);
    
    // 打印缩进
    for (int i = 0; i < call_depth; i++) printf("  ");
    
    // 打印调用信息
    const char *func_name = find_func_name(target);
    printf("call [%s@0x%08x]\n", func_name, target);
    
    call_depth++;
}

void ftrace_ret(vaddr_t pc) 
{
    if (call_depth > 0) call_depth--;
    
    printf("0x%08x:", pc);
    
    for (int i = 0; i < call_depth; i++) printf("  ");
    
    // 返回时，pc 指向的是 ret 指令所在的地址
    // 简单打印当前所在的函数名
    const char *func_name = find_func_name(pc);
    printf("ret  [%s]\n", func_name);
}