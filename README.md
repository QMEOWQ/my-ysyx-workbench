# "一生一芯"工程项目

这是"一生一芯"的工程项目. 通过运行
```bash
bash init.sh subproject-name
```
进行初始化, 具体请参考[实验讲义][lecture note].

[lecture note]: https://ysyx.oscc.cc/docs/

# ysyx-workbench

`一生一芯`工程工作区。**PA2 核心成果**：在 NEMU 上完成声卡、VGA、定时器、键盘等设备支持，并在模拟器上成功运行 **超级马里奥**（fceux-am）。此外包含调试与追踪实现（ITrace/MTrace/FTrace/Watchpoint）及 NPC 基础单周期流水。

## 1. 仓库结构

```text
ysyx-workbench/
├── abstract-machine/        # AM 抽象层(运行时、设备抽象、klib)
│   ├── am/
│   ├── klib/
│   └── scripts/
├── am-kernels/              # AM 上的测试与内核程序
│   ├── kernels/
│   ├── tests/
│   └── benchmarks/
├── fceux-am/                # NES 模拟器移植工程
├── nemu/                    # 参考模拟器
│   ├── src/
│   ├── include/
│   ├── scripts/
│   └── configs/
├── npc/                     # 你的 Verilator + RTL CPU 工程
│   ├── vsrc/
│   └── csrc/
├── yemu/                    # 简化教学模拟器
├── init.sh                  # 子项目初始化脚本
├── mythought.md             # 个人实现记录
└── README.md
```

## 2. 初始化与环境

> 建议在 Linux/WSL bash 环境执行（`init.sh` 依赖 bash 及 `.bashrc` 环境变量注入）。

```bash
# 初始化指定子项目
bash init.sh nemu
bash init.sh abstract-machine
bash init.sh am-kernels
bash init.sh npc
```

## 3. 常用命令速查

### 3.1 NEMU

```bash
cd nemu

# 配置
make menuconfig

# 编译
make

# 运行镜像
make run IMG=/path/to/image.bin

# 表达式/监视点回归输入
./build/riscv32-nemu-interpreter < test_expr.txt
./build/riscv32-nemu-interpreter < test_wp.txt
```

### 3.2 AM + am-kernels

```bash
# hello 程序
cd am-kernels/kernels/hello
make ARCH=riscv32-nemu run
make ARCH=riscv32-nemu run mainargs=I-love-PA

# am-tests (例如时钟测试)
cd ../../tests/am-tests
make ARCH=native run mainargs=t
make ARCH=riscv32-nemu run mainargs=t
```

`am-tests` 常见参数：

```text
H: help
a: audio
d: scan devices
h: hello
i: interrupt/yield
k: readkey
m: multiprocessor
p: x86 virtual memory
t: rtc timer
v: display
```

### 3.3 fceux-am（PA2 展示：超级马里奥）

```bash
cd fceux-am

# 运行超级马里奥（需将 mario.nes 放入 nes/rom/）
make ARCH=native run mainargs=mario
make ARCH=riscv32-nemu run mainargs=mario
```

### 3.4 NPC

```bash
cd npc

# Verilator 编译并运行仿真
make sim

# 清理
make clean
```

### 3.5 yemu

```bash
cd yemu
make
./yemu
```

## 4. 当前实现要点（基于现有代码）

- **PA2 设备与 IOE（核心成果）**
  - NEMU 侧：串口、定时器、键盘、VGA、**声卡** 等 MMIO 设备模拟。
  - AM 侧：对应 IOE 驱动（timer、input、gpu、audio、disk）。
  - 在 NEMU 上运行 **超级马里奥**（fceux-am），图形与音效完整可玩。
- **NEMU 调试增强**
  - 已实现并接入 `iringbuf`（最近指令环形缓冲）与 `mringbuf`（最近内存访问环形缓冲）。
  - 在 `cpu_exec()` 结束/异常路径输出最近指令与内存访问，便于定位崩溃前状态。
  - 在 `paddr_read()`/`paddr_write()` 中对 PMEM 与 MMIO 都做了 MTrace 记录。
- **NEMU FTrace**
  - 通过 `init_elf()` 解析 ELF 的函数符号，构建函数区间映射。
  - 在 RISC-V 指令执行中对 `jal/jalr(ret)` 插桩，输出 `call/ret` 轨迹。
- **SDB 能力扩展**
  - 支持 `p/x/w/d/info` 指令链路。
  - 表达式求值支持十进制/十六进制、寄存器、`== != &&`、解引用 `*`。
  - 监视点池采用空闲链表 + 活跃链表管理，执行阶段逐条检查触发。
- **NPC 基础 CPU**
  - 模块化拆分：`pc_reg` / `imem` / `idu` / `register_file` / `exu` / `alu` / `top`。
  - 已完成 `jal/jalr` 跳转目标计算与写回路径选择。
  - C++ 仿真入口已接入 VCD 波形导出，便于 GTKWave 调试。

## 5. 下一步工作

1. **NEMU FTrace 精度提升**
   - 处理函数大小为 0、同地址符号、尾调用优化导致的返回匹配偏差。
   - 增加符号查找缓存，降低频繁函数名查找开销。
2. **SDB 表达式完善**
   - 增加一元负号、位运算、优先级边界测试与异常输入测试集。
3. **NPC 向可执行程序推进**
   - 从硬编码 `imem` 过渡到加载外部二进制镜像。
   - 加入 `difftest` 或最小参考比对机制，构建自动回归。
4. **统一工程脚本**
   - 增加顶层脚本，一键执行：NEMU 单元回归 + AM 程序回归 + NPC 冒烟测试。
5. **PA3 实验**

## 6. 参考

- [一生一芯讲义](https://ysyx.oscc.cc/docs/)
- [NJU-ProjectN / NEMU](https://github.com/NJU-ProjectN/nemu)
- [NJU-ProjectN / abstract-machine](https://github.com/NJU-ProjectN/abstract-machine)