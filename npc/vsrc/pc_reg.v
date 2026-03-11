module pc_reg(
  input  wire        clk,
  input  wire        rst,
  input  wire [31:0] din, // 新增：输入下个周期的 PC
  output reg  [31:0] pc
);

  always @(posedge clk) begin
    if (rst) begin
      pc <= 32'h8000_0000;
    end else begin
      pc <= din; // 只负责锁存输入的值
    end
  end
endmodule