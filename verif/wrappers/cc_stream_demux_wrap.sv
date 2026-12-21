// 固定 NumOup=4
module cc_stream_demux_wrap (
  input  logic       clk,
  input  logic       rst_n,
  input  logic       inp_valid_i,
  output logic       inp_ready_o,
  input  logic [1:0] oup_sel_i,
  output logic [3:0] oup_valid_o,
  input  logic [3:0] oup_ready_i
);
  cc_stream_demux #(.NumOup(4)) dut (
    .inp_valid_i, .inp_ready_o, .oup_sel_i, .oup_valid_o, .oup_ready_i
  );
endmodule
