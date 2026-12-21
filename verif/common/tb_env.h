#pragma once
// common_cells2cpp 仓内对拍组件：ClockDriver / ManualDriver / Monitor / Scoreboard
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <optional>
#include <tuple>
#include <utility>

namespace tb {

template <typename DUT>
class ClockDriver {
public:
    explicit ClockDriver(DUT* dut) : dut_(dut) {}
    void reset(int cycles = 5) {
        dut_->clk = 0;
        dut_->rst_n = 0;
        for (int i = 0; i < cycles; ++i) tick();
        dut_->rst_n = 1;
        dut_->eval();
        cycle_ = 0;
    }
    void tick() {
        dut_->clk = 1; dut_->eval();
        dut_->clk = 0; dut_->eval();
        ++cycle_;
    }
    uint64_t cycle() const { return cycle_; }
private:
    DUT* dut_;
    uint64_t cycle_ = 0;
};

template <typename DriveFn>
class ManualDriver {
public:
    explicit ManualDriver(DriveFn fn) : fn_(std::move(fn)) {}
    template <typename... Args>
    void drive(Args&&... args) { fn_(std::forward<Args>(args)...); }
private:
    DriveFn fn_;
};

template <typename DriveFn>
ManualDriver<DriveFn> MakeDriver(DriveFn fn) { return ManualDriver<DriveFn>(fn); }

template <typename SampleFn>
class Monitor {
public:
    using value_type = decltype(std::declval<SampleFn>()());
    explicit Monitor(SampleFn fn) : fn_(std::move(fn)) {}
    std::optional<value_type> sample_if(bool valid) {
        if (!valid) return std::nullopt;
        return fn_();
    }
private:
    SampleFn fn_;
};

template <typename SampleFn>
Monitor<SampleFn> MakeMonitor(SampleFn fn) { return Monitor<SampleFn>(fn); }

template <typename... OUTS>
class Scoreboard {
public:
    explicit Scoreboard(const char* name) : name_(name) {}
    void push_expected(std::tuple<OUTS...> outs, int lat, uint64_t issue) {
        q_.push_back({outs, lat, issue});
    }
    void check(std::tuple<OUTS...> outs, uint64_t resp) {
        ++total_;
        if (q_.empty()) {
            std::printf("[%s/SB] FAIL: 期望队列为空却收到输出 @%llu\n",
                        name_, (unsigned long long)resp);
            ++errors_;
            return;
        }
        const auto e = q_.front();
        q_.pop_front();
        const uint64_t actual = resp - e.issue;
        if (outs != e.outputs || actual != static_cast<uint64_t>(e.latency)) {
            std::printf("[%s/SB] FAIL: resp-issue=%llu(期望%d) issue=%llu resp=%llu\n",
                        name_, (unsigned long long)actual, e.latency,
                        (unsigned long long)e.issue, (unsigned long long)resp);
            ++errors_;
        }
    }
    int finish() {
        if (!q_.empty()) {
            std::printf("[%s/SB] FAIL: 仍有 %zu 笔期望未收到输出\n", name_, q_.size());
            return 1;
        }
        if (errors_) {
            std::printf("[%s] FAIL: %d 处错误 / 共 %llu 笔\n",
                        name_, errors_, (unsigned long long)total_);
            return 1;
        }
        std::printf("[%s] PASS: %llu 笔输出全部一致（功能 + latency）\n",
                    name_, (unsigned long long)total_);
        return 0;
    }
private:
    struct Expect { std::tuple<OUTS...> outputs; int latency; uint64_t issue; };
    const char* name_;
    std::deque<Expect> q_;
    uint64_t total_ = 0;
    int errors_ = 0;
};

} // namespace tb
