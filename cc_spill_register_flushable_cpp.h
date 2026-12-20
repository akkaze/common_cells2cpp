#pragma once
// 对应 deps/common_cells/src/cc_spill_register_flushable.sv —— 可 flush 两级寄存（事务级模型）
// 数据在 A 槽寄存一拍后可见 ⇒ LAT=1；flush/clr 属握手细节，由顶层事件拍号计入
#include "cc_data.h"

namespace cc_model {

template <int W = 32, bool Bypass = false>
class cc_spill_register_flushable_cpp {
public:
    static constexpr int LAT = 1;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
