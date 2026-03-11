#!/bin/bash

# ================= 配置区域 =================
# 指令集架构 (确保和你 Makefile 里的一致)
ISA=riscv32-nemu

# cpu-tests 的路径 (相对于当前脚本所在目录 am-kernels)
TEST_DIR=tests/cpu-tests
# ===========================================

# 检查路径是否存在
if [ ! -d "$TEST_DIR" ]; then
    echo "Error: 找不到目录 $TEST_DIR"
    echo "请确保脚本文件位于 am-kernels 目录下，并且在该目录下运行。"
    exit 1
fi

echo "===== 开始运行所有 CPU 测试 ($ISA) ====="

# 获取所有测试源文件名
# 逻辑：查找 tests/cpu-tests/tests 下的 .c 文件 -> 提取文件名 -> 去后缀 -> 排序
TESTS=$(find $TEST_DIR/tests -name "*.c" | sed 's/.*\///' | sed 's/\.c//' | sort)

for t in $TESTS; do
    # 打印测试名，保持对齐
    printf "[%s] Testing %-15s ... " "$ISA" "$t"

    # 运行测试
    # printf "c\n": 自动输入 'c' 让 NEMU 继续运行
    # timeout 5s: 防止死循环卡住脚本
    # make -C $TEST_DIR: 切换到 cpu-tests 目录去执行 make
    LOG=$(printf "c\n" | timeout 5s make -C $TEST_DIR ARCH=$ISA ALL=$t run 2>&1)

    # === 结果分析 ===
    if echo "$LOG" | grep -q "HIT GOOD TRAP"; then
        # 绿色 PASS
        echo -e "\033[32mPASS\033[0m"
    elif echo "$LOG" | grep -q "invalid opcode"; then
        # 红色 FAIL，并提取具体指令信息
        echo -e "\033[31mFAIL (Missing Instruction)\033[0m"
        
        # 提取报错的 PC 和 机器码 (Machine Code)
        PC=$(echo "$LOG" | grep "invalid opcode(PC" | sed -E 's/.*PC = (0x[0-9a-f]+)\).*/\1/')
        INST=$(echo "$LOG" | grep -A 2 "invalid opcode" | tail -n 1 | awk '{print $1}')
        
        # 黄色显示调试信息，方便你直接去 inst.c 添加
        echo -e "    \033[33mPC: $PC, Machine Code: $INST\033[0m"
    elif echo "$LOG" | grep -q "ABORT"; then
        # 红色 FAIL (断言失败/崩溃)
        echo -e "\033[31mFAIL (ABORT/ASSERT)\033[0m"
    else
        # 黄色 UNKNOWN (可能是 hello-str 这种不报 TRAP 的，或者超时)
        echo -e "\033[33mUNKNOWN / TIMEOUT\033[0m"
    fi
done

echo "===== 测试结束 ====="