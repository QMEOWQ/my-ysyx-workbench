#!/bin/bash
# 自动编译并运行 dummy 测试 (针对 riscv32-nemu)

# --- 修改这里：必须是 riscv32，不能是 riscv64 ---
ISA=riscv32-nemu  

# 测试名
TEST=dummy

# 进入 cpu-tests 目录
cd tests/cpu-tests || { echo "cpu-tests directory not found"; exit 1; }

# --- 清理旧的构建 (非常重要，否则 make 可能不会重编) ---
echo "===== Cleaning ====="
rm -rf build/
make ARCH=$ISA ALL=$TEST clean 2>/dev/null

# 编译
echo "===== Compiling $TEST for $ISA ====="
make ARCH=$ISA ALL=$TEST

# 检查编译是否成功
if [ $? -ne 0 ]; then
    echo "Compilation failed!"
    exit 1
fi

# 运行
echo "===== Running $TEST ====="
make ARCH=$ISA ALL=$TEST run

# #!/bin/bash
# # 自动编译并运行 dummy 测试 (针对 riscv32-nemu)

# # --- 修改这里：将 riscv64 改为 riscv32 ---
# ISA=riscv64-nemu

# # 测试名
# TEST=dummy

# # 进入 cpu-tests 目录
# cd tests/cpu-tests || { echo "cpu-tests directory not found"; exit 1; }

# # --- 关键步骤：必须清理旧的 64 位构建文件 ---
# echo "===== Cleaning ====="
# make ARCH=$ISA ALL=$TEST clean 2>/dev/null
# rm -rf build/ # 强制删除 build 文件夹，防止残留

# # 编译
# echo "===== Compiling $TEST for $ISA ====="
# make ARCH=$ISA ALL=$TEST

# # 检查编译是否成功
# if [ $? -ne 0 ]; then
#     echo "Compilation failed!"
#     exit 1
# fi

# # 运行
# echo "===== Running $TEST ====="
# make ARCH=$ISA ALL=$TEST run

# # 检查运行结果
# if [ $? -ne 0 ]; then
#     echo "Test $TEST failed!"
#     exit 1
# else
#     echo "Test $TEST passed!"
# fi