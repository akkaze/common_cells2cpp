// 固定 NumInp=5、data_t=logic[7:0]、ARB_RR；覆盖非 2 次幂 RR 树
module cc_stream_arbiter_wrap (
  input  logic       clk,
  input  logic       rst_n,
  input  logic       clr_i,
  input  logic [7:0] inp_data_0, inp_data_1, inp_data_2, inp_data_3, inp_data_4,
  input  logic [4:0] inp_valid_i,
  output logic [4:0] inp_ready_o,
  output logic [7:0] oup_data_o,
  output logic       oup_valid_o,
  input  logic       oup_ready_i,
  output logic [2:0] idx_o
);
  typedef logic [7:0] data_t;
  data_t [4:0] inp_data;
  assign inp_data[0] = inp_data_0;
  assign inp_data[1] = inp_data_1;
  assign inp_data[2] = inp_data_2;
  assign inp_data[3] = inp_data_3;
  assign inp_data[4] = inp_data_4;

  cc_stream_arbiter #(.data_t(data_t), .NumInp(5), .ArbMode(cc_pkg::ARB_RR)) dut (
    .clk_i(clk), .rst_ni(rst_n), .clr_i,
    .inp_data_i(inp_data), .inp_valid_i, .inp_ready_o,
    .oup_data_o, .oup_valid_o, .oup_ready_i
  );

  // cc_stream_arbiter 未引出 idx；从 ready  grant 还原仅用于对拍观测。
  always_comb begin
    idx_o = 0;
    for (int i = 0; i < 5; ++i) begin
      if (inp_ready_o[i]) idx_o = i[2:0];
    end
  end
endmodule
