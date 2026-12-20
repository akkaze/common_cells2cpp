#pragma once
// 对应 deps/common_cells/src/cc_fifo.sv —— 核心存储 FIFO（事务级模型）
// 功能 = 恒等映射；语义 = 入队数据下一拍可见 ⇒ LAT=1（FallThrough=1 时同拍直通 LAT=0）
// 队列状态（占用/反压/clr/flush）显式外置：由调用方（顶层仿真器 / TB）持有
#include "cc_data.h"

namespace cc_model {

template <int W = 32, bool FallThrough = false>
class cc_fifo_cpp {
public:
    static constexpr int LAT = FallThrough ? 0 : 1;

    // 恒等映射：dout = din；延迟由 LAT 注解体现
    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
