// #include <stdio.h>
// #include <stdlib.h>
// #include <assert.h>
// #include "Vtop.h"  // Verilator 自动生成的头文件
// #include "verilated.h"

// int main(int argc, char** argv) {
//   Verilated::commandArgs(argc, argv);
  
//   // 实例化顶层模块
//   Vtop* top = new Vtop;

//   // 仿真初始化
//   top->clk = 0;
//   top->rst = 1; // 初始为复位状态

//   // 仿真循环：执行 20 个周期
//   for (int i = 0; i < 20; i++) {
//     // 1. 翻转时钟
//     top->clk = !top->clk;
    
//     // 2. 在前几个周期保持复位，之后释放复位
//     if (i > 2) top->rst = 0;

//     // 3. 评估模型 (执行一步仿真)
//     top->eval();

//     // 打印当前周期状态 (可选)
//     // printf("Cycle %d: rst=%d pc=%x\n", i, top->rst, top->rootp->top__DOT__pc); 
//   }

//   // 结束仿真
//   top->final();
//   delete top;
//   return 0;
// }

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "verilated.h"
#include "verilated_vcd_c.h" // 引入波形头文件
#include "Vtop.h"

int main(int argc, char** argv) {
    // --- 1. 创建仿真上下文 (Context) ---
    // Context 负责管理仿真时间、参数和结束条件
    VerilatedContext* contextp = new VerilatedContext;
    contextp->commandArgs(argc, argv);
    contextp->traceEverOn(true); // 打开波形追踪功能

    // --- 2. 实例化顶层模块 ---
    Vtop* top = new Vtop{contextp}; // 将 context 传给顶层

    // --- 3. 配置波形文件 ---
    VerilatedVcdC* tfp = new VerilatedVcdC;
    top->trace(tfp, 99);        // 追踪深度 99 级
    tfp->open("waveform.vcd");  // 打开波形文件

    // --- 4. 初始化信号 ---
    top->clk = 0;
    top->rst = 1;

    // --- 5. 仿真循环 ---
    // 运行 20 个周期 (如果需要更多，增加循环次数)
    for (int i = 0; i < 20; i++) {
        
        // 增加仿真时间 (必须，否则波形时间轴是静止的)
        contextp->timeInc(1); 

        // 翻转时钟
        top->clk = !top->clk;
        
        // 前几个周期复位，之后释放
        if (i > 2) top->rst = 0;

        // 评估电路状态
        top->eval();

        // 打印调试信息 (可选，帮你确认还在运行)
        // if (top->clk) printf("Cycle %d: PC=%x\n", i/2, top->rootp->top__DOT__pc);

        // 将当前状态写入波形
        tfp->dump(contextp->time());
    }

    // --- 6. 清理资源 ---
    tfp->close();
    delete tfp;
    delete top;
    delete contextp;
    return 0;
}