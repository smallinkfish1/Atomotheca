---
version: pending
day: 36
title: 第 36 天 · 离子的电子排布
---

## 新增

- `ElectronConfigEngine::compute(symbol, charge)` / `computeByZ(z, charge)` 正式支持离子电荷：
  阳离子从最外层失电子（`n` 大先、同 `n` 时 `l` 大先，外层剥空后可动内层），阴离子按 Aufbau 续填；
  Fe²⁺ `…3d6`（24e）、Fe³⁺ `…3d5`（23e）、Cu²⁺ `…3d9`、Cr³⁺ `…3d3`、O²⁻ `1s2 2s2 2p6`（10e）均有单测覆盖。
- 电荷上限 `kMaxAbsCharge = 8`：`|charge| > 8` 或正电荷超过总电子数返回 invalid（英文 `error`），
  结果保留 `meta` 与 `charge`、`totalElectrons = 0`；H⁺ 合法返回 `(empty)`。
- 阳离子被剥空的亚层保留 `electrons = 0`（如 Fe²⁺ 的 `4s 0/2`），能级图继续画出「4s 空了」这一行。

## 改进

- 删除 D33 全部过渡适配接口（`applyIonCharge` / `computeIon` / `computeIonByZ` / `computeIonConfig`），
  `AtomState`、2D / 3D 原子模型、能级图、周期表、CLI 与测试全部改用 `compute(..., charge)`；
  中性填充与离子修正合并为引擎内一趟计算，不再先算中性再复制修改。
- 非法电荷处理：周期表详情红字 `invalid: charge 9 is out of supported range [-8, 8]` 并显示当前电子数 / 电荷；
  能级图清空不残留旧行；`--dump-shells` / `--dump-atom3d` / `--dump-transition` 输出 `[error] …` 并以非零码退出；
  `AtomState::addCharge` 仍夹紧 `[-4, Z]`，因此 Fe 连按 9 次 `+` 能看到 invalid 提示且不崩。
- 新增 95 条断言（`element_data` 6457、`chemistry_data` 28131）；30 条既有 `--dump*` 与 D35 基线逐字节一致。

## 已知限制

- 键盘 `+` 可把电荷加到 Z，超过 +8 后进入 invalid 提示状态（不强制夹在 8，按验收要求保留提示）。
- 2D / 3D 视图在 invalid 电荷下只画零电子状态，错误文字统一由周期表详情 / CLI 给出。
- 本环境没有显示服务器，未截 GUI 截图；界面预期写在原理文档 §5.4。
- 本日版本号仍为 `0.4.0`，阶段 C 收口（D38）时统一升 `0.5.0` 并回填发布说明。
