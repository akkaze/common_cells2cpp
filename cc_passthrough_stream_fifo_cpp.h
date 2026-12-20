#pragma once
// 对应 deps/common_cells/src/cc_passthrough_stream_fifo.sv —— 直通 stream FIFO（事务级模型）
// iDMA dataflow_element 以 Depth=3、SameCycleRW=1 实例化；每 lane 一个
// 入队数据下一拍可见 ⇒ LAT=1；满时同拍读写（SameCycleRW）属握手细节，由外部队列承载
#include "cc_data.h"

namespace cc_model {

template <int W = 8, int Depth = 3, bool SameCycleRW = true>
class cc_passthrough_stream_fifo_cpp {
public:
    static constexpr int LAT = 1;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
