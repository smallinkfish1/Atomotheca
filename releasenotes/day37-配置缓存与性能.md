---
version: pending
day: 37
title: 第 37 天 · 配置缓存与性能
---

## 新增

- `ElectronConfigEngine` 内置中性电子排布缓存：固定 119 格
  `std::array<std::optional<ElectronConfigResult>, 119>`（下标 = Z，0 空置），只缓存 `charge == 0`；
  首遍每个元素 miss 一次，之后全部命中。
- 新接口 `getCachedByZ(z)` 返回 `const ElectronConfigResult*`（固定数组不扩容，指针稳定；
  越界或未知 Z 返回 `nullptr` 且不计统计），`cacheStats()` / `ElectronConfigCacheStats` 返回
  `hits / misses`。
- 新命令行自检 `--dump-cache-stats`：新引擎连续 100 遍 × 118 元素（11800 次查询），打印命中 / miss、
  指针是否稳定、结果是否全部有效与耗时；预期 `hits 11682`、`misses 118`、`pointers stable`、
  `all valid`，退出码 0（不满足时非零）。

## 改进

- `compute` / `computeByZ` 保持原有返回值签名（兼容测试与 CLI）：`charge == 0` 时委托缓存、只做一次
  结果拷贝，不再重复执行填充 / 例外补丁 / 轨道展开 / 拼字符串；离子（`charge != 0`）仍现算不缓存，
  避免电荷组合无限增长。
- `app_state.h` 新增全局共享引擎 `g_configEngine(g_elements)`；周期表详情、能级图、2D 玻尔视图、
  控制面板摘要的中性路径每帧只取缓存指针（离子才现算一份临时结果），不再每帧构造临时引擎或拷贝
  `subshells` vector。`main.cpp` 仍 246 行。
- 新增 39 条缓存单测（`chemistry_data` 28170 断言）；30 条既有 `--dump*` 输出逐字节不变。

## 已知限制

- 只缓存中性结果，离子每次现算（后续如有需要可加小容量 LRU）。
- 引擎持有元素库引用，当前数据只在启动时加载一次；若未来支持运行时热重载需同步重建引擎。
- `--dump-cache-stats` 的耗时为量级参照（实测 100 遍总计约 0.2 ms，单遍约 0.002 ms，随机器浮动）。
- 本环境无显示服务器，未截 GUI 截图；界面预期结果（应与 D36 一致）见原理文档 §6。
- 本日版本号仍为 `0.4.0`，阶段 C 收口（D38）时统一升 `0.5.0` 并回填发布说明。
