module idu(
  input  wire [31:0] inst,
  
  // 给 Register File 的地址索引
  output wire [4:0]  rs1_addr,
  output wire [4:0]  rs2_addr,
  output wire [4:0]  rd_addr,
  
  // 立即数 (已经扩展好的)
  output wire [31:0] imm,
  
  // 控制信号
  output wire        src2_is_imm, // ALU第二个操作数是否是立即数
  output wire        rf_wen,      // 寄存器写使能
  output reg  [3:0]  alu_op,      // ALU 操作码
  output wire        is_jal,      // 是 JAL 指令
  output wire        is_jalr      // 是 JALR 指令
);

  // 1. 字段解包
  wire [6:0] opcode = inst[6:0];
  wire [2:0] funct3 = inst[14:12];
  wire [6:0] funct7 = inst[31:25];

  assign rd_addr  = inst[11:7];
  assign rs1_addr = inst[19:15];
  assign rs2_addr = inst[24:20];

  // 2. 立即数解析与扩展 (Sign Extension)
  wire [11:0] imm_i = inst[31:20];
  wire [19:0] imm_u = inst[31:12];
  // J-Type: imm[20|10:1|11|19:12]
  wire [19:0] imm_j = {inst[31], inst[19:12], inst[20], inst[30:21]};
  
  // 简单的多路选择，根据opcode决定怎么解析立即数
  assign imm = (opcode == 7'b0110111) ? {imm_u, 12'b0} :              // LUI
               (opcode == 7'b1101111) ? {{11{imm_j[19]}}, imm_j, 1'b0} : // JAL (符号扩展 + 末位补0)
               {{20{imm_i[11]}}, imm_i};                              // I-Type / JALR

  // 3. 控制信号生成
  
  // 内部辅助信号
  wire op_imm = (opcode == 7'b0010011); // addi, ori...
  wire op_reg = (opcode == 7'b0110011); // add, sub...
  wire op_lui = (opcode == 7'b0110111); // lui

  // --- fix：赋值 is_jal / is_jalr ---
  assign is_jal  = (opcode == 7'b1101111);
  assign is_jalr = (opcode == 7'b1100111);

  assign src2_is_imm = op_imm || op_lui || is_jalr; // JALR 需要立即数进行加法计算
  assign rf_wen      = op_imm || op_reg || op_lui || is_jal || is_jalr;

  // 4. 生成 ALU 操作码 (ALU_OP)
  localparam ALU_ADD  = 4'd0;
  localparam ALU_SUB  = 4'd1;
  localparam ALU_AND  = 4'd2;
  localparam ALU_OR   = 4'd3;
  localparam ALU_XOR  = 4'd4;
  localparam ALU_SLT  = 4'd5;
  localparam ALU_PASS = 4'd6;

  always @(*) begin
    if (op_lui) begin
      alu_op = ALU_PASS;
    end
    else if (op_reg || op_imm) begin
      case(funct3)
        3'b000: begin 
           // ADD or SUB
           if (op_reg && funct7[5]) alu_op = ALU_SUB;
           else                     alu_op = ALU_ADD;
        end
        3'b010: alu_op = ALU_SLT;
        3'b100: alu_op = ALU_XOR;
        3'b110: alu_op = ALU_OR;
        3'b111: alu_op = ALU_AND;
        default: alu_op = ALU_ADD;
      endcase
    end
    else if (is_jalr) begin
      // JALR 需要计算 base + offset，本质是 ADD
      alu_op = ALU_ADD;
    end
    else begin
      alu_op = ALU_ADD;
    end
  end

endmodule