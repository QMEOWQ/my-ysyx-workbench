module top(
  input clk,
  input rst,
  // --- 防止 Yosys 优化掉电路，添加 Debug 输出 ---
  output [31:0] pc_debug,
  output [31:0] inst_debug,
  output [31:0] alu_res_debug
);

  // --- 1. 信号定义 ---
  wire [31:0] pc;
  wire [31:0] inst;
  
  // 连接 Debug 端口
  assign pc_debug = pc;
  assign inst_debug = inst;
  
  // IDU 输出
  wire [4:0]  rs1_addr, rs2_addr, rd_addr;
  wire [31:0] imm;
  wire        src2_is_imm;
  wire        rf_wen;
  wire [3:0]  alu_op;
  wire        is_jal;
  wire        is_jalr;
  
  // RF 输出
  wire [31:0] rs1_data;
  wire [31:0] rs2_data;
  
  // EXU/ALU 输出
  wire [31:0] src1;
  wire [31:0] src2;
  wire [31:0] alu_res;

  assign alu_res_debug = alu_res;

  // --- 2. 核心逻辑：计算下一条 PC (Next PC Logic) ---
  
  wire [31:0] pc_plus_4 = pc + 4;
  reg  [31:0] next_pc;

  // JAL 目标地址 = PC + imm
  wire [31:0] jal_target = pc + imm;
  
  // JALR 目标地址 = rs1 + imm (且最低位设为0)
  wire [31:0] jalr_target = alu_res & ~32'd1; 

  always @(*) begin
    if (is_jal)       next_pc = jal_target;
    else if (is_jalr) next_pc = jalr_target;
    else              next_pc = pc_plus_4;
  end

  // --- 3. 核心逻辑：写回数据选择 (Write Back Mux) ---
  
  wire [31:0] wb_data = (is_jal || is_jalr) ? pc_plus_4 : alu_res;

  // --- 4. 模块实例化 ---

  pc_reg u_pc_reg (
    .clk(clk), .rst(rst), 
    .din(next_pc), 
    .pc(pc)
  );

  imem u_imem (
    .raddr(pc), .rdata(inst)
  );

  idu u_idu (
    .inst(inst),
    .rs1_addr(rs1_addr), .rs2_addr(rs2_addr), .rd_addr(rd_addr),
    .imm(imm),
    .src2_is_imm(src2_is_imm), .rf_wen(rf_wen), .alu_op(alu_op),
    .is_jal(is_jal), .is_jalr(is_jalr)
  );

  RegisterFile #(5, 32) u_rf (
    .clk(clk),
    .wdata(wb_data),
    .waddr(rd_addr),
    .wen(rf_wen),
    .raddr1(rs1_addr), .rdata1(rs1_data),
    .raddr2(rs2_addr), .rdata2(rs2_data)
  );

  assign src1 = rs1_data; 
  assign src2 = (src2_is_imm) ? imm : rs2_data;

  exu u_exu (
    .src1(src1),
    .src2(src2),
    .alu_op(alu_op),
    .res(alu_res),
    .zero()
  );

  // --- 调试打印 ---
  always @(posedge clk) begin
    if (!rst) begin
      // 打印 PC跳转信息
      if (is_jal)  $display("PC=%x: JAL -> Target=%x, Save=%x", pc, next_pc, wb_data);
      if (is_jalr) $display("PC=%x: JALR -> Target=%x, Save=%x", pc, next_pc, wb_data);
      
      // 打印常规写回
      if (rf_wen && !is_jal && !is_jalr) 
        $display("PC=%x: x%0d = %0d", pc, rd_addr, wb_data);
    end
  end

endmodule