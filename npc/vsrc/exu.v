module exu(
  input  wire [31:0] src1,
  input  wire [31:0] src2,
  input  wire [3:0]  alu_op,
  output wire [31:0] res,    // 注意：这里改成 wire，因为是连接 alu 的输出
  output wire        zero
);

  // 实例化 ALU
  alu u_alu (
    .src1 (src1),
    .src2 (src2),
    .op   (alu_op),
    .res  (res),
    .zero (zero)
  );

endmodule

// 中间层，负责把信号传递给alu