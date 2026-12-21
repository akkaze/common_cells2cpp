// 对拍 cc_counter：load/clear、增减计数、上下溢与 transient overflow，LAT=1
#include "Vcc_counter_wrap.h"
#include "verilated.h"
#include <cstdint>
#include <tuple>
#include "cc_counter_cpp.h"
#include "tb_env.h"

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    auto* dut = new Vcc_counter_wrap;
    cc_model::cc_counter_cpp<4, false> model;
    cc_model::cc_counter_cpp<4, false>::state st;
    tb::ClockDriver<Vcc_counter_wrap> clk(dut);
    tb::Scoreboard<uint64_t, uint64_t> sb("cc_counter");
    clk.reset();

    auto driver = tb::MakeDriver([&](const cc_model::cc_counter_cpp<4>::inputs& in) {
        dut->clr_i = in.clr;
        dut->en_i = in.en;
        dut->load_i = in.load;
        dut->down_i = in.down;
        dut->d_i = in.d.u64();
        dut->eval();
    });
    auto monitor = tb::MakeMonitor([&]() {
        return std::tuple<uint64_t, uint64_t>{dut->q_o, dut->overflow_o};
    });

    for (uint64_t t = 0; t < 160; ++t) {
        cc_model::cc_counter_cpp<4>::inputs in;
        if (t == 0) { in.en = true; in.down = true; }
        else if (t == 1) {
            in.load = true; in.down = true;
            in.d = cc_model::cc_data<4>::from_u64(3);
        }
        else if (t >= 2 && t <= 5) { in.en = true; in.down = true; }
        else if (t == 6) { in.down = true; }
        else if (t == 7) {
            in.load = true;
            in.d = cc_model::cc_data<4>::from_u64(14);
        }
        else if (t == 8 || t == 9) { in.en = true; }
        else if (t == 10) { in.clr = true; }
        else {
            in.en = (t % 4) != 0;
            in.load = (t % 13) == 0;
            in.down = (t % 3) == 0;
            in.d = cc_model::cc_data<4>::from_u64((t * 7) & 0xf);
        }

        driver.drive(in);
        cc_model::cc_counter_cpp<4>::outputs current;
        model.compute(in, current, st);
        const auto next = model.observe(st);
        sb.push_expected({next.q.u64(), next.overflow}, model.LAT, t);
        clk.tick();
        sb.check(*monitor.sample_if(true), t + 1);
    }

    const int rc = sb.finish();
    delete dut;
    return rc;
}
