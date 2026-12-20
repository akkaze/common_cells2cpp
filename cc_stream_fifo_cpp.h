#pragma once
// 对应 deps/common_cells/src/cc_stream_fifo.sv —— 标准 stream FIFO（事务级模型）
// iDMA 使用形态 FallThrough=0：入队数据下一拍可见 ⇒ LAT=1
// Depth 只影响可容纳的排队量，排队/反压行为由调用方的外部队列承载
#include "cc_data.h"

namespace cc_model {

template <int W = 32, int Depth = 8>
class cc_stream_fifo_cpp {
public:
    static constexpr int LAT = 1;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
