// 对拍 cc_stream_demux：4 路 valid/ready 组合路由，LAT=0
#include "Vcc_stream_demux_wrap.h"
#include "verilated.h"
#include <cstdint>
#include <tuple>
#include "cc_stream_demux_cpp.h"
#include "tb_env.h"

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    auto* dut = new Vcc_stream_demux_wrap;
    cc_model::cc_stream_demux_cpp<4> model;
    tb::ClockDriver<Vcc_stream_demux_wrap> clk(dut);
    tb::Scoreboard<uint64_t, uint64_t> sb("cc_stream_demux");
    clk.reset();

    auto driver = tb::MakeDriver([&](bool valid, unsigned sel, uint64_t ready) {
        dut->inp_valid_i = valid;
        dut->oup_sel_i = sel;
        dut->oup_ready_i = ready;
        dut->eval();
    });
    auto monitor = tb::MakeMonitor([&]() {
        return std::tuple<uint64_t, uint64_t>{dut->oup_valid_o, dut->inp_ready_o};
    });

    for (uint64_t t = 0; t < 128; ++t) {
        const bool valid = (t % 5) != 0;
        const unsigned sel = (t * 3) & 3;
        const uint64_t ready = (t * 11 + 5) & 0xf;
        driver.drive(valid, sel, ready);
        cc_model::cc_stream_demux_cpp<4>::inputs in;
        in.inp_valid = valid;
        in.oup_sel = sel;
        in.oup_ready_mask = ready;
        cc_model::cc_stream_demux_cpp<4>::outputs out;
        model.compute(in, out);
        sb.push_expected({out.oup_valid_mask, out.inp_ready}, model.LAT, t);
        sb.check(*monitor.sample_if(true), t);
        clk.tick();
    }

    const int rc = sb.finish();
    delete dut;
    return rc;
}
