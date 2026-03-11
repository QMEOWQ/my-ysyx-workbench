# --- 关键修改 1: 尽量使用 unknown-elf 编译器 ---
# 如果你安装了 unknown-elf，请务必使用它
CROSS_COMPILE := riscv64-unknown-elf-
# 如果你没有安装 unknown-elf，并且只有 linux-gnu，那么最终结果可能还是不理想
# 此时你需要尝试用 linux-gnu 编译器，但请记住它不是裸机编译的理想选择
# CROSS_COMPILE := riscv64-linux-gnu-

# COMMON_CFLAGS := -fno-pic -march=rv64g -mcmodel=medany -mstrict-align
# --- 关键修改 2: 去掉 _zicsr，加上 -ffreestanding ---
COMMON_FLAGS  := -fno-pic -march=rv32im -mabi=ilp32 -mcmodel=medany -mstrict-align -ffreestanding

CFLAGS        += $(COMMON_FLAGS) -static
ASFLAGS       += $(COMMON_FLAGS) -O0

# --- 关键修改 3: 使用 32 位 ELF 链接参数 ---
LDFLAGS       += -melf32lriscv

# overwrite ARCH_H defined in $(AM_HOME)/Makefile
ARCH_H := arch/riscv.h

# CROSS_COMPILE := riscv64-linux-gnu-
# # COMMON_CFLAGS := -fno-pic -march=rv64g -mcmodel=medany -mstrict-align
# # 添加 -ffreestanding 以解决找不到 stdint.h 的问题
# COMMON_FLAGS  := -fno-pic -march=rv32im -mabi=ilp32 -mcmodel=medany -mstrict-align -ffreestanding
# CFLAGS        += $(COMMON_CFLAGS) -static
# ASFLAGS       += $(COMMON_CFLAGS) -O0
# # LDFLAGS       += -melf64lriscv
# LDFLAGS       += -melf32lriscv

# # overwrite ARCH_H defined in $(AM_HOME)/Makefile
# ARCH_H := arch/riscv.h
