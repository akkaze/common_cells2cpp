#pragma once
// 对应 common_cells/src/cc_counter.sv（经 cc_delta_counter，delta=1）
// Width+1 位内部计数器：q_o 取低 Width 位，transient overflow 取第 Width 位。
// compute() 返回本拍寄存输出并推进调用方持有的 state；load/enable 的结果下一拍可见 ⇒ LAT=1。
#include <cstdint>
#include "cc_data.h"

namespace cc_model {

template <int Width = 4, bool StickyOverflow = false>
class cc_counter_cpp {
    static_assert(Width > 0 && Width <= 64, "cc_data supports widths up to 64");
    using counter_t = unsigned __int128;

public:
    static constexpr int LAT = 1;

    struct state {
        counter_t counter = 0;
        bool sticky_overflow = false;
    };

    struct inputs {
        bool clr = false;
        bool en = false;
        bool load = false;
        bool down = false;
        cc_data<Width> d{};
    };

    struct outputs {
        cc_data<Width> q{};
        bool overflow = false;
    };

    static outputs observe(const state& st) {
        outputs out;
        out.q = cc_data<Width>::from_u64(static_cast<uint64_t>(st.counter));
        out.overflow = StickyOverflow ? st.sticky_overflow
                                      : ((st.counter >> Width) & 1) != 0;
        return out;
    }

    int compute(const inputs& in, outputs& out, state& st) const {
        out = observe(st);
        if (in.clr) {
            st = state{};
            return LAT;
        }

        if (StickyOverflow) {
            if (in.load) {
                st.sticky_overflow = false;
            } else if (in.en && !st.sticky_overflow) {
                const uint64_t q = static_cast<uint64_t>(st.counter) & mask();
                st.sticky_overflow = in.down ? (q < 1) : (q == mask());
            }
        }

        if (in.load) {
            st.counter = static_cast<counter_t>(in.d.u64());
        } else if (in.en) {
            const counter_t modulus = static_cast<counter_t>(1) << (Width + 1);
            st.counter = in.down ? (st.counter + modulus - 1) % modulus
                                 : (st.counter + 1) % modulus;
        }
        return LAT;
    }

private:
    static constexpr uint64_t mask() {
        return Width == 64 ? ~uint64_t{0} : ((uint64_t{1} << Width) - 1);
    }
};

} // namespace cc_model
