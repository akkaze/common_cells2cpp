#pragma once
// 对应 deps/common_cells/src/cc_spill_register.sv —— spill register（事务级模型）
// 向后兼容包装：固定 clr/flush=0 的两级寄存，数据下一拍可见 ⇒ LAT=1
#include "cc_data.h"
#include "cc_spill_register_flushable_cpp.h"

namespace cc_model {

template <int W = 32, bool Bypass = false>
class cc_spill_register_cpp {
public:
    static constexpr int LAT = 1;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
