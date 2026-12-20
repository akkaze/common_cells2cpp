#pragma once
// common_cells 依赖模型共用数据类型：与 RTL 的 data_t 参数化对齐
// DataWidth ≤ 64 时用 uint64_t 承载位模式，TB 端口打包无损
#include <cstdint>

namespace cc_model {

// W 位数据：位模式语义（对应 SV 的 logic [W-1:0]）
template <int W>
struct cc_data {
    static constexpr int WIDTH = W;
    uint64_t bits = 0;

    uint64_t u64() const { return bits; }
    static cc_data from_u64(uint64_t v) { return cc_data{v & mask()}; }
    bool operator==(const cc_data& o) const { return bits == o.bits; }

    static constexpr uint64_t mask() { return W >= 64 ? ~0ull : ((1ull << W) - 1ull); }
};

} // namespace cc_model
