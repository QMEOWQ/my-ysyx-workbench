module alu(
  input  wire [31:0] src1,
  input  wire [31:0] src2,
  input  wire [3:0]  op,     // 操作码
  output reg  [31:0] res,
  output wire        zero    // 结果是否为0 (用于分支跳转)
);

  // 定义内部操作码 (需与 IDU 保持一致)
  localparam ALU_ADD  = 4'd0;
  localparam ALU_SUB  = 4'd1;
  localparam ALU_AND  = 4'd2;
  localparam ALU_OR   = 4'd3;
  localparam ALU_XOR  = 4'd4;
  localparam ALU_SLT  = 4'd5; // Set Less Than (有符号比较)
  localparam ALU_PASS = 4'd6; // 直接输出 src2 (LUI用)

  assign zero = (res == 0);

  always @(*) begin
    case(op)
      ALU_ADD:  res = src1 + src2;
      ALU_SUB:  res = src1 - src2;
      ALU_AND:  res = src1 & src2;
      ALU_OR:   res = src1 | src2;
      ALU_XOR:  res = src1 ^ src2;
      ALU_SLT:  res = ($signed(src1) < $signed(src2)) ? 32'd1 : 32'd0;
      ALU_PASS: res = src2;
      default:  res = 32'b0;
    endcase
  end

endmodule