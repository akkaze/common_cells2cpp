// 固定 Width=4、StickyOverflow=0，覆盖 rt_midend 使用的 transient overflow 形态
module cc_counter_wrap (
  input  logic       clk,
  input  logic       rst_n,
  input  logic       clr_i,
  input  logic       en_i,
  input  logic       load_i,
  input  logic       down_i,
  input  logic [3:0] d_i,
  output logic [3:0] q_o,
  output logic       overflow_o
);
  cc_counter #(.Width(4), .StickyOverflow(1'b0)) dut (
    .clk_i(clk), .rst_ni(rst_n), .clr_i, .en_i, .load_i, .down_i,
    .d_i, .q_o, .overflow_o
  );
endmodule
