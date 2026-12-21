#pragma once
// 对应 common_cells/src/cc_stream_arbiter.sv（ARB_RR + cc_rr_arb_tree）
// 组合选择输入流；内部 RR 优先级与 LockIn 请求快照由调用方持有的 state 承载。
// 复刻非 2 次幂 NumInp 的二叉树选择、FairArb 下一优先级及反压锁定，LAT=0。
#include <array>
#include <cstddef>
#include <cstdint>

namespace cc_model {

template <typename T, int NumInp>
class cc_stream_arbiter_cpp {
    static_assert(NumInp > 0 && NumInp <= 64, "valid mask is stored in uint64_t");

public:
    static constexpr int LAT = 0;

    struct state {
        unsigned rr = 0;
        bool lock = false;
        uint64_t req_q = 0;
    };

    struct inputs {
        std::array<T, NumInp> data{};
        uint64_t valid_mask = 0;
        bool out_ready = false;
        bool clr = false;
    };

    struct outputs {
        T data{};
        uint64_t ready_mask = 0;
        unsigned idx = 0;
        bool valid = false;
    };

    // 只观察组合输出，不推进 RR/LockIn；用于级联仲裁时先取上游 valid/data。
    outputs observe(const inputs& in, const state& st) const {
        const uint64_t req = st.lock ? st.req_q : in.valid_mask;
        outputs out{};
        if constexpr (NumInp == 1) {
            out.valid = (req & 1) != 0;
            out.data = in.data[0];
            out.ready_mask = in.out_ready ? 1 : 0;
        } else {
            const node root = select(0, 0, req, in.data, st.rr);
            out.valid = root.req;
            out.idx = root.idx;
            if (root.data) out.data = *root.data;
            propagate_ready(0, 0, in.out_ready, req, in.data, st.rr, out.ready_mask);
        }
        return out;
    }

    int compute(const inputs& in, outputs& out, state& st) const {
        const uint64_t req = st.lock ? st.req_q : in.valid_mask;
        out = observe(in, st);
        if (in.clr) {
            st = state{};
        } else {
            const bool lock_d = out.valid && !in.out_ready;
            if (out.valid && in.out_ready) st.rr = next_priority(req, st.rr);
            st.lock = lock_d;
            st.req_q = req;
        }
        return LAT;
    }

private:
    struct node {
        bool req = false;
        unsigned idx = 0;
        const T* data = nullptr;
    };

    static constexpr int levels() {
        int n = 0;
        for (int v = NumInp - 1; v > 0; v >>= 1) ++n;
        return n;
    }

    static bool bit(const uint64_t value, const int idx) {
        return ((value >> idx) & 1) != 0;
    }

    static node select(const int level, const int l, const uint64_t req,
                       const std::array<T, NumInp>& data, const unsigned rr) {
        constexpr int L = levels();
        if (level == L - 1) {
            const int i = 2 * l;
            if (i > NumInp - 1) return node{};
            const bool req0 = bit(req, i);
            if (i == NumInp - 1) return node{req0, 0, &data[i]};
            const bool req1 = bit(req, i + 1);
            const bool sel = !req0 || (req1 && ((rr >> (L - 1 - level)) & 1));
            return node{req0 || req1, sel ? 1u : 0u, sel ? &data[i + 1] : &data[i]};
        }

        const node left = select(level + 1, 2 * l, req, data, rr);
        const node right = select(level + 1, 2 * l + 1, req, data, rr);
        const bool sel = !left.req || (right.req && ((rr >> (L - 1 - level)) & 1));
        const node& child = sel ? right : left;
        const int child_bits = L - level - 1;
        const unsigned idx = (static_cast<unsigned>(sel) << child_bits) |
                             (child.idx & ((1u << child_bits) - 1));
        return node{left.req || right.req, idx, child.data};
    }

    static void propagate_ready(const int level, const int l, const bool gnt,
                                const uint64_t req, const std::array<T, NumInp>& data,
                                const unsigned rr, uint64_t& ready) {
        constexpr int L = levels();
        if (level == L - 1) {
            const int i = 2 * l;
            if (i > NumInp - 1) return;
            if (i == NumInp - 1) {
                if (gnt) ready |= uint64_t{1} << i;
                return;
            }
            const bool req0 = bit(req, i);
            const bool req1 = bit(req, i + 1);
            const bool sel = !req0 || (req1 && ((rr >> (L - 1 - level)) & 1));
            if (gnt && !sel) ready |= uint64_t{1} << i;
            if (gnt && sel) ready |= uint64_t{1} << (i + 1);
            return;
        }

        const node left = select(level + 1, 2 * l, req, data, rr);
        const node right = select(level + 1, 2 * l + 1, req, data, rr);
        const bool sel = !left.req || (right.req && ((rr >> (L - 1 - level)) & 1));
        propagate_ready(level + 1, 2 * l, gnt && !sel, req, data, rr, ready);
        propagate_ready(level + 1, 2 * l + 1, gnt && sel, req, data, rr, ready);
    }

    static unsigned next_priority(const uint64_t req, const unsigned rr) {
        for (unsigned i = rr + 1; i < NumInp; ++i) {
            if (bit(req, i)) return i;
        }
        for (unsigned i = 0; i <= rr; ++i) {
            if (bit(req, i)) return i;
        }
        return rr;
    }
};

} // namespace cc_model
