#pragma once
// 对应 deps/common_cells/src/cc_stream_fifo_optimal_wrap.sv —— 按深度选最优实现（事务级模型）
// Depth==2 → spill register；Depth>2 → stream FIFO；两者均为"下一拍可见" ⇒ LAT=1
// Depth==2 时 usage 输出为 'x（RTL 不支持），事务级不建模
#include "cc_data.h"

namespace cc_model {

template <int W = 32, int Depth = 8>
class cc_stream_fifo_optimal_wrap_cpp {
public:
    static_assert(Depth >= 2, "FIFO of depth 0/1 does not make any sense");
    static constexpr int LAT = 1;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
