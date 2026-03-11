yemu/
├── include/
│   └── yemu.h          # 公共头文件
├── src/
│   ├── main.c          # 程序入口
│   ├── cpu.c           # CPU相关函数（取指/执行）
│   └── memory.c        # 内存操作函数
├── Makefile
└── README.md

(yemu) info r
R[0] = 0
R[1] = 0
R[2] = 0
R[3] = 0
PC = 0
(yemu) si 2
(yemu) info r
R[0] = 33
R[1] = 33
R[2] = 0
R[3] = 0
PC = 2
(yemu) run
Program halted.
Final result: M[7] = 49
