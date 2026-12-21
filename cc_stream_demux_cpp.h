#pragma once
// 对应 common_cells/src/cc_stream_demux.sv —— stream valid/ready 解复用（纯组合，LAT=0）
#include <cstdint>

namespace cc_model {

template <int NumOup>
class cc_stream_demux_cpp {
    static_assert(NumOup > 0 && NumOup <= 64, "valid mask is stored in uint64_t");

public:
    static constexpr int LAT = 0;

    struct inputs {
        bool inp_valid = false;
        unsigned oup_sel = 0;
        uint64_t oup_ready_mask = 0;
    };

    struct outputs {
        bool inp_ready = false;
        uint64_t oup_valid_mask = 0;
    };

    int compute(const inputs& in, outputs& out) const {
        out = outputs{};
        if (in.oup_sel >= NumOup) return LAT;
        out.oup_valid_mask = in.inp_valid ? (uint64_t{1} << in.oup_sel) : 0;
        out.inp_ready = ((in.oup_ready_mask >> in.oup_sel) & 1) != 0;
        return LAT;
    }
};

} // namespace cc_model
