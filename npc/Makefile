TOPNAME = top
BUILD_DIR = ./build
OBJ_DIR = $(BUILD_DIR)/obj_dir

# 最终的可执行文件路径
BIN = $(OBJ_DIR)/$(TOPNAME)

# 获取绝对路径的源文件
# 1. 获取当前工作目录
WORK_DIR = $(shell pwd)
# 2. 查找源文件 (使用绝对路径，避免 build 目录下的相对路径问题)
VSRCS = $(shell find $(WORK_DIR)/vsrc -name "*.v")
CSRCS = $(shell find $(WORK_DIR)/csrc -name "*.cpp")

# --- fix：添加 --exe 参数 ---
VERILATOR_FLAGS += -MMD --build --cc -O3 --x-assign fast --x-initial fast --noassert --exe --trace

all: sim

sim: $(VSRCS) $(CSRCS)
	$(call git_commit, "sim RTL")
	@echo "Building Verilator simulation..."
	@mkdir -p $(BUILD_DIR)
	
	# 运行 Verilator
	# --top-module: 指定顶层模块
	# --Mdir: 输出目录
	# -o: 指定生成的可执行文件名 (在 Mdir 中)
	verilator $(VERILATOR_FLAGS) \
		--top-module $(TOPNAME) \
		--Mdir $(OBJ_DIR) \
		-o $(TOPNAME) \
		$(VSRCS) $(CSRCS)
	
	@echo "Running simulation..."
	# 运行生成的二进制文件
	$(BIN)

clean:
	rm -rf $(BUILD_DIR)

include ../Makefile