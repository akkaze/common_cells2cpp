// 对拍 cc_stream_arbiter：5 路 RR 树、FairArb 优先级、反压 LockIn，组合 LAT=0
#include "Vcc_stream_arbiter_wrap.h"
#include "verilated.h"
#include <array>
#include <cstdint>
#include <tuple>
#include "cc_stream_arbiter_cpp.h"
#include "tb_env.h"

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    auto* dut = new Vcc_stream_arbiter_wrap;
    cc_model::cc_stream_arbiter_cpp<uint8_t, 5> model;
    cc_model::cc_stream_arbiter_cpp<uint8_t, 5>::state st;
    tb::ClockDriver<Vcc_stream_arbiter_wrap> clk(dut);
    tb::Scoreboard<uint64_t, uint64_t> sb("cc_stream_arbiter");
    clk.reset();

    auto driver = tb::MakeDriver([&](uint64_t mask, bool ready) {
        dut->inp_data_0 = 0x10;
        dut->inp_data_1 = 0x21;
        dut->inp_data_2 = 0x32;
        dut->inp_data_3 = 0x43;
        dut->inp_data_4 = 0x54;
        dut->inp_valid_i = mask;
        dut->oup_ready_i = ready;
        dut->clr_i = 0;
        dut->eval();
    });
    auto monitor = tb::MakeMonitor([&]() {
        return std::tuple<uint64_t, uint64_t>{dut->oup_data_o, dut->idx_o};
    });

    constexpr std::array<uint64_t, 10> masks =
        {0x1f, 0x15, 0x0a, 0x04, 0x03, 0x10, 0x00, 0x1e, 0x07, 0x18};
    uint64_t mask = masks[0];
    bool hold = false;
    unsigned pattern = 0;
    for (uint64_t t = 0; t < 240; ++t) {
        if (!hold) mask = masks[pattern++ % masks.size()];
        const bool ready = (t % 4) != 1;
        driver.drive(mask, ready);

        cc_model::cc_stream_arbiter_cpp<uint8_t, 5>::inputs in;
        for (int i = 0; i < 5; ++i) in.data[i] = static_cast<uint8_t>(0x10 * (i + 1) + i);
        in.valid_mask = mask;
        in.out_ready = ready;
        cc_model::cc_stream_arbiter_cpp<uint8_t, 5>::outputs out;
        model.compute(in, out, st);
        if (out.valid && ready) {
            sb.push_expected({out.data, out.idx}, model.LAT, t);
        }
        if (dut->oup_valid_o && ready) {
            sb.check(*monitor.sample_if(true), t);
        }
        hold = out.valid && !ready;
        clk.tick();
    }

    const int rc = sb.finish();
    delete dut;
    return rc;
}
