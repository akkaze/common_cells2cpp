#pragma once
// 对应 deps/common_cells/src/cc_stream_fifo.sv —— 标准 stream FIFO
//
// 两套接口：
//   compute()  : 稳态快路径。调用方保证 out_ready=1、不检查 full/empty，
//                只用于逐模块 latency 对拍；返回恒等数据 + LAT=1。
//   step()     : 带队列状态的逐拍接口。持有 Depth 深度队列，模拟
//                usage/full/empty/in_ready/out_valid 与入队/出队，
//                用于反压、满队列和 flush 之外的队列行为对拍。
//
// FallThrough=0 语义：push 后数据下一拍可见，LAT=1。
#include <cstdint>
#include <deque>

#include "cc_data.h"

namespace cc_model {

template <int W = 32, int Depth = 8>
class cc_stream_fifo_cpp {
    static_assert(Depth > 0, "cc_stream_fifo Depth must be greater than 0");

public:
    static constexpr int LAT = 1;
    using data_t = cc_data<W>;

    // 稳态快路径：保持原有 compute() 接口不变
    int compute(const data_t& din, data_t& dout) const
    {
        dout = din;
        return LAT;
    }

    // 当前拍组合输出
    bool out_valid() const { return !q_.empty(); }
    data_t out_data() const { return q_.empty() ? data_t{} : q_.front(); }
    bool in_ready() const { return q_.size() < static_cast<size_t>(Depth); }
    bool empty() const { return q_.empty(); }
    bool full() const { return q_.size() >= static_cast<size_t>(Depth); }
    uint32_t usage() const { return static_cast<uint32_t>(q_.size()); }

    void reset() { q_.clear(); }

    // 显式入队/出队；返回是否成功
    bool push(const data_t& din)
    {
        if (full()) return false;
        q_.push_back(din);
        return true;
    }

    bool pop(data_t& dout)
    {
        if (empty()) return false;
        dout = q_.front();
        q_.pop_front();
        return true;
    }

    struct step_result {
        bool     out_valid = false;
        data_t   out_data{};
        bool     in_ready = false;
        bool     push = false;
        bool     pop = false;
        uint32_t usage = 0;
    };

    // 推进一拍：先给出当前拍组合输出，再按 RTL 的 push/pop 条件更新队列。
    // 调用顺序应与 DUT 一致：drive inputs -> eval -> step() -> tick()。
    step_result step(bool in_valid, const data_t& din, bool out_ready)
    {
        step_result r;
        r.out_valid = !q_.empty();
        r.out_data  = q_.empty() ? data_t{} : q_.front();
        r.in_ready  = q_.size() < static_cast<size_t>(Depth);
        r.usage     = static_cast<uint32_t>(q_.size());

        const bool push = in_valid && r.in_ready;
        const bool pop  = out_ready && r.out_valid;
        r.push = push;
        r.pop  = pop;

        // RTL: push = valid_i & ~full; pop = ready_i & ~empty
        // 同拍 push+pop 时保持队长不变，先出队再入队。
        if (push && pop) {
            q_.pop_front();
            q_.push_back(din);
        } else if (push) {
            q_.push_back(din);
        } else if (pop) {
            q_.pop_front();
        }
        return r;
    }

private:
    std::deque<data_t> q_;
};

} // namespace cc_model
