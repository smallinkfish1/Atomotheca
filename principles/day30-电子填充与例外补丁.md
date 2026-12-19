# 第 30 天实现原理：电子填充、例外补丁与壳层汇总

阶段 B 的第 3 天。昨天有了 19 个亚层的填充顺序（`aufbauSubshells()`），今天让它真正**装电子**：
新增 `src/chemistry/electron_config.{h,cpp}`，按 rank 顺序把 Z 个电子填进亚层，再应用 schema v2 的
`exceptions[Z]` 补丁（Cr 3d5 4s1、Cu 3d10 4s1 这类），校验后按主量子数 `n` 汇总成壳层电子数。
配套新增过渡命令 `--dump-config <符号>`。

---

## 1. 四步计算流程

`ElectronConfigEngine::compute(symbolOrZ, charge)` / `computeByZ(z, charge)` 内部都走 `computeForMeta`：

1. **解析元素**：`ElementDatabase::parseInput` 把 `"O"` / `"o"` / `"8"` 都变成 `Z=8`；
   解析不到返回 `z=0`，结果 `valid=false`、`error="unknown element: <原输入>"`。
   失败用结果对象报告而不是抛异常（D3 约定），调用方（CLI / UI）不用套 `try/catch`。
2. **按 Aufbau 顺序填充**：拿 `aufbauSubshells()`（昨天那 19 项，rank 0..18），
   从 rank 0 开始逐个装 `take = min(剩余电子, 亚层容量)`，直到剩余为 0。
   因为容量和恰好是 118，`Z<=118` 都能装完；万一装不完返回错误，不静默截断。
3. **打例外补丁**：读 `db.exceptionsFor(Z)`，逐条 `{n, l, electrons}`：
   在 19 个亚层里按 `(n, l)` 找到对应位置，**覆盖**它的电子数（其余亚层不动，这是 D2「补丁不是整体替换」）。
   找不到对应亚层、电子数为负、超过亚层容量，都直接返回 `valid=false` 并带具体原因，不静默忽略。
4. **校验并汇总**：先算总电子数。总电子 != Z（例如把 Cr 的 3d 写成 6，原本 `3d5 4s1` 变成
   `3d6 4s1`，总数 24 → 25）就返回 `error="total 25 != 24"`——这就是数据写错时的兜底：
   单看某个补丁值 `5 <= 10` 是合法的，loader 拦不住，必须靠「总电子守恒」在引擎里拦。
   通过后按 `n` 累加 `shellElectrons[n]`（下标 1..7，`[0]` 恒 0），并把 `electrons > 0`
   的亚层按 rank 升序放进 `subshells`。

### 为什么补丁要按 `(n, l)` 找而不是按 rank 索引

`exceptions[Z]` 的键是 `(n, l)`（人读数据时写的是「3d」「4s」），而填充顺序是引擎算出来的。
如果补丁按「第几个填」定位，一旦排序规则调整（或新增周期）旧数据就全错位。
按 `(n, l)` 找不存在的亚层会被显式报错，例如补丁写 `7f`（不在 19 个亚层里）→
`exception patch 7f matches no Aufbau subshell`。

### 用 Cr / Cu 看一遍

| 元素 | Aufbau 填充 | 例外补丁 | 最终亚层（rank 升序） | 壳层 |
|---|---|---|---|---|
| Fe (26) | 4s² 3d⁶ | 无 | …4s2 3d6 | 2, 8, 14, 2 |
| Cr (24) | 4s² 3d⁴ | 3d=5, 4s=1 | …4s1 3d5 | 2, 8, 13, 1 |
| Cu (29) | 4s² 3d⁹ | 3d=10, 4s=1 | …4s1 3d10 | 2, 8, 18, 1 |

注意 `subshells` 的长度按 **rank** 排（4s 在 3d 前），壳层汇总按 **n** 排（`shellElectrons[3]` 包含 3s 3p 3d）。
这两个顺序是不同东西，后面 D31 生成排布式字符串时要按 `n` 再按 `l` 排（`…3d6 4s2`），别用错。

## 2. 两个入口的职责

- `ElectronConfigEngine(db)`：把数据库引用绑进对象，测试可以注入不同库（比如把 Cr 的补丁改坏的那份）；
- `computeElectronConfig(symbolOrZ, charge)`：便捷入口，用 `activeDatabase()` 绑定的当前库；
  没绑库时返回 `valid=false`、`error="no active element database"`，不崩。

结果结构 `ElectronConfigResult` 按 D28 契约建好，今天用到的字段：`meta`（值拷贝，结果自带生命周期）、
`charge`（先固定 0）、`shellElectrons`、`subshells`、`totalElectrons`、`valid`、`error`。
`orbitals` 与 `configText` / `configAscii` 字段已留好，明天 D31 填。

## 3. 本版暂不支持的部分

`charge != 0`（离子）今天**显式返回** `valid=false`、`error="charge correction is not implemented yet (scheduled D36)"`，
而不是悄悄按中性原子返回——避免以后调用方拿到「Fe²⁺ 显示 26 电子」这种静默错误。
轨道展开（泡利 + 洪特）与排布式字符串也在 D31。

## 4. 改动的文件

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/chemistry/electron_config.h` | 新增：`SubshellResult`、`ElectronConfigResult`、`ElectronConfigEngine`、`computeElectronConfig` | 对外接口；只依赖 chemistry 内部头，不碰 GL |
| `src/chemistry/electron_config.cpp` | 新增：解析、填充、补丁、校验、壳层汇总；错误全英文 ASCII | 规则引擎第 2 步 |
| `src/app/cli.cpp` | 加 `--dump-config <符号>`（过渡，D33 删除）与帮助行 | 终端可直接验收排布 |
| `tests/test_chemistry.cpp` | 第 4 节：O/8/o、Fe、Cr、Cu、He/C/N/Na/Cl 的亚层与壳层；Xx/9/空串/0/999 的 invalid；`computeElectronConfig` 与 activeDatabase；改坏 Cr 补丁 → `total 25 != 24`；补丁指向 7f → 报错 | 覆盖每天验收与数据错误路径 |
| `tests/CMakeLists.txt` | `mv_data` 加 `electron_config.cpp` | 测试链接 |
| `CMakeLists.txt` | `molecule_viewer` 加 `src/chemistry/electron_config.cpp` | 主程序链接（只暂存当天一行，Web 冻结改动留工作区） |

约束不变：`chemistry/` 不 include glad / GLFW / ImGui / glm；新增字符串字面量全 ASCII；`glad` include 仍 3 行。

## 5. 验证

```bash
cmake --build build -j$(nproc)          # 0 warning
ctest --test-dir build --output-on-failure
#   3/3 passed：chemistry_data 302 条断言（+64），0 失败
./build/molecule_viewer --dump-config O
#   O Z=8 total=8 shells=2,6
#    rank  subshell  electrons
#       0  1s          2
#       1  2s          2
#       2  2p          4
./build/molecule_viewer --dump-config Fe
#   Fe Z=26 total=26 shells=2,8,14,2   （7 行亚层，4s 在 3d 前：rank 5 / 6）
./build/molecule_viewer --dump-config Cr
#   Cr Z=24 total=24 shells=2,8,13,1   （4s=1 at rank 5，3d=5 at rank 6）
./build/molecule_viewer --dump-config Cu
#   Cu Z=29 total=29 shells=2,8,18,1   （4s=1，3d=10）
./build/molecule_viewer --dump-config Xx
#   stderr: [error] electron config: unknown element: Xx   （退出码 255）
./build/molecule_viewer --dump-element O      # 与 D28 一致
./build/molecule_viewer --dump-aufbau | tail -1  # 18  7p  6  118
./build/molecule_viewer --dump O | head -2    # 旧路径不变
```

## 6. 今日功能的变化与修改

- **界面没有变化**，旧 `elements.json` 与所有既有面板 / `--dump*` 不变。
- 新增过渡命令行 `--dump-config <符号>`：读 `elements.v2.json`，打印总电子数、壳层汇总（`2,6`）和按 rank 升序的占据亚层表；不开窗口。D33 删除。
- CTest `chemistry_data` 由 238 条断言增至 302 条。
- 本版不支持：离子排布（`charge != 0` 返回 invalid，D36）、轨道箭头与 ASCII 排布式字符串（D31）、
  配置缓存（D37）；`elements.v2.json` 仍只有 10 条代表元素（D32 补齐 118）。

## 7. 提交建议（已按此提交）

```bash
# devlog 分支
git add README.md principles/day30-电子填充与例外补丁.md releasenotes/day30-电子填充与例外补丁.md
git commit -m "docs(day30): 电子填充、例外补丁与壳层汇总原理、发布说明与索引"
git push origin devlog

# main 分支（只 add 当天文件；CMakeLists 只暂存 D30 那一行，Web 改动留在工作区）
git add src/chemistry/electron_config.h src/chemistry/electron_config.cpp src/app/cli.cpp \
        tests/CMakeLists.txt tests/test_chemistry.cpp
git commit -m "feat(chemistry): 电子排布引擎：Aufbau 填充、例外补丁、壳层汇总与 --dump-config"
git push origin main
```
