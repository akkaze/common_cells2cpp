#pragma once
// 对应 deps/common_cells/src/cc_fall_through_register.sv —— 直通寄存（事务级模型）
// 只切 ready 路径；空队时数据同拍直通 ⇒ LAT=0；反压时的一拍寄存由外部队列承载
#include "cc_data.h"

namespace cc_model {

template <int W = 32>
class cc_fall_through_register_cpp {
public:
    static constexpr int LAT = 0;

    int compute(const cc_data<W>& din, cc_data<W>& dout) const
    {
        dout = din;
        return LAT;
    }
};

} // namespace cc_model
