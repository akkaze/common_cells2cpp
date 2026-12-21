# common_cells2cpp · common_cells → 纯 C++ 事务模型

把 [pulp-platform/common_cells](https://github.com/pulp-platform/common_cells)
中被 [idma2cpp](https://github.com/akkaze/idma2cpp) 实际例化的模块，改写为
**纯 C++ 事务级模型**：功能 = 数据变换函数，返回值携带常数 latency 注解；
握手、排队、反压等时序细节不做逐拍状态机，由调用方（顶层事件仿真器）持有队列状态。

## 建模约定

- 纯函数：`compute()` 无状态、无时钟、无 wait()；仅 for 循环实现功能
- 延迟契约：`compute()` 返回值 = 该模块的常数延迟承诺（事务视角）
- 存储类模块（FIFO/register）为恒等映射：`dout = din`
- 数据宽度模板化：`cc_data<W>` 对应 RTL 的 `data_t` 参数化（W ≤ 64，位模式语义）
- 验证方式：本仓 `verif/` 以 Verilator 黄金 RTL 做 Driver/Monitor/Scoreboard 对拍

## 模块与延迟契约

| 头文件 | 对应 RTL | 功能 | LAT |
|---|---|---|---|
| `cc_fifo_cpp.h` | `cc_fifo` | 核心存储 FIFO（恒等） | 1（FallThrough=1 时 0） |
| `cc_stream_fifo_cpp.h` | `cc_stream_fifo` | 标准 stream FIFO（恒等） | 1 |
| `cc_passthrough_stream_fifo_cpp.h` | `cc_passthrough_stream_fifo` | 直通 stream FIFO（恒等） | 1 |
| `cc_spill_register_flushable_cpp.h` | `cc_spill_register_flushable` | 可 flush 两级寄存（恒等） | 1 |
| `cc_spill_register_cpp.h` | `cc_spill_register` | spill register（恒等） | 1 |
| `cc_stream_fifo_optimal_wrap_cpp.h` | `cc_stream_fifo_optimal_wrap` | 深度选型 FIFO（恒等） | 1 |
| `cc_fall_through_register_cpp.h` | `cc_fall_through_register` | 直通寄存（恒等） | 0 |
| `cc_counter_cpp.h` | `cc_counter` | 增减计数、load/clear 与溢出 | 1 |
| `cc_stream_arbiter_cpp.h` | `cc_stream_arbiter` | RR 树仲裁、FairArb 与 LockIn | 0 |
| `cc_stream_demux_cpp.h` | `cc_stream_demux` | stream valid/ready 解复用 | 0 |
| `cc_data.h` | — | `data_t` 对齐的位模式类型 | — |

## 待扩展（iDMA 后续模块依赖）

`cc_popcount`、`cc_addr_decode`、`cc_stream_mux/fork`
（desc64 / inst64 / midend 改造时按同一约定补充）。

## 版本锚点

黄金 RTL 以 submodule 形式包含在本仓 `common_cells/`，
固定为 `v2.0.0-beta.3`（commit `63b7c50`，与 iDMA v0.7.4 的 Bender.yml 声明一致）。
模型的 RTL 对应路径即 `common_cells/src/<module>.sv`。
