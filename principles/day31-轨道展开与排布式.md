# 第 31 天实现原理：轨道展开（泡利 + 洪特）与 ASCII 排布式

阶段 B 的第 4 天。昨天算出了「每个亚层装几个电子」，今天把它们**摆到具体轨道上**：
每个亚层展开成 `2l+1` 个空间轨道，每个轨道标出 `ml` 与上下自旋；再把占据亚层按
「`n` 升序、同 `n` 按 `l` 升序」拼成一条纯 ASCII 排布式（`1s2 2s2 2p4`）。
`--dump-config` 增加排布式与 `u / d / ud` 轨道箭头，`--dump-element` 末尾追加 `config=`。

---

## 1. 三条规则如何变成几行代码

对一个装了 `e` 个电子的亚层（角量子数 `l`，空间轨道数 `m = 2l + 1`）：

1. **泡利不相容**：每个空间轨道最多 2 个电子，且自旋相反 → 容量 `2m = 2(2l+1)`（D29 已有）。
2. **洪特规则**：电子先以相同自旋分占不同轨道，尽量不成对。于是
   - `single = min(e, m)`：前 `single` 个轨道各放一个 `spinUp`；
   - `pairs = e - single`：剩下 `pairs` 个电子才在前 `pairs` 个轨道各补一个 `spinDown`。
3. **`ml` 取值**：`-l, -l+1, …, +l`，第 `k` 个轨道 `ml = k - l`。

验证几个典型电子数（`l=1`，`m=3`，容量 6）：

| e | single | pairs | 三个轨道（ml=-1,0,+1） |
|---:|---:|---:|---|
| 1 | 1 | 0 | `u  -  -` |
| 3 | 3 | 0 | `u  u  u` |
| 4 | 3 | 1 | `ud u  u` |
| 6 | 3 | 3 | `ud ud ud` |

`l=2`（`m=5`）同理：Fe 的 `3d6` → `single=5, pairs=1` → `ud u u u u`（Hund 最大自旋平行）；
Cu 的 `3d10` → 五个全 `ud`。所有 `e ∈ [0, 2m]` 都满足：
- 不会出现「只填 down 不填 up」（`spinDown => spinUp`）；
- `Σ(up+down) == e`；
- `orbitals.size() == 2l+1`，且 `ml` 顺序固定。

## 2. 两种排序，别用错

`result` 里同时存在两个顺序，这是有意的：

| 字段 | 排序 | 用途 |
|---|---|---|
| `subshells`（`SubshellResult` 列表） | 按 **rank**（填充顺序：`4s` 在 `3d` 前） | 能级图 / 轨道面板（能级高低，4s 能量低于 3d） |
| `configText` / `configAscii` | 按 **n 升序，同 n 按 l 升序**（`…3d6 4s2`） | 教科书排布式、详情面板显示 |

所以 Fe 的 `subshells` 里 4s 在 3d 前面，但 `configText` 是
`1s2 2s2 2p6 3s2 3p6 3d6 4s2`。测试里专门断言了这两点，防止以后有人「顺手统一」成一个顺序。

## 3. 为什么只出 ASCII

D10 / D26 约定：控制台输出与 ImGui 默认字体兼容 → 排布式只用 `1s2 2s2 2p4`，
不用 `1s² 2s² 2p⁴` 这种 Unicode 上标。`configText` 与 `configAscii` 两个字段同值
（保留 `configAscii` 名字兼容旧测试/后续代码），都是纯 ASCII。字符串拼接只发生在
`chemistry/electron_config.cpp` 的 `buildConfigText()` 里，UI 层不做拼接（迁移检查项）。

## 4. CLI 输出的变化（过渡命令，D33 删除）

`--dump-config <符号>` 第一行末尾加 `config=…`，表格加一列轨道箭头（ASCII `u` / `d` / `ud`；
自旋向下但未向上不可能出现，空格子显示 `--` 以便肉眼对齐）：

```text
Fe Z=26 total=26 shells=2,8,14,2 config=1s2 2s2 2p6 3s2 3p6 3d6 4s2
 rank  subshell  electrons  orbitals
    0  1s          2  ud
    1  2s          2  ud
    2  2p          6  ud ud ud
    3  3s          2  ud
    4  3p          6  ud ud ud
    5  4s          2  ud
    6  3d          6  ud u u u u
```

`--dump-element <符号>` 在静态字段行末尾追加 ` config=<configText>`（D32 验收的
`--dump-element Au` 显示 `5d10 6s1` 就依赖这一列）：

```text
--dump-element O
Z=8 period=2 group=16 block=p en=3.44 cov=0.66 vdw=1.52 ox=-2,-1 config=1s2 2s2 2p4
```

## 5. 改动的文件

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/chemistry/electron_config.cpp` | 新增 `fillOrbitals()`（泡利+洪特）与 `buildConfigText()`（按 n,l 拼接 ASCII）；计算成功时填 `orbitals`、`configText`、`configAscii` | 引擎第 5 步 |
| `src/app/cli.cpp` | `--dump-config` 打印 `config=` 与轨道箭头列；`--dump-element` 追加 `config=`；更新帮助文本 | 终端验收 |
| `tests/test_chemistry.cpp` | 第 5 节：O/Fe/Cr/Cu/N/He/Na/Cl 的排布式与箭头；两种顺序的断言；对 10 个元素逐个检查 `orbitals.size()==2l+1`、`ml` 顺序、无只填 down、`Σ=e`、壳层和=Z；invalid 时字符串为空 | 覆盖验证矩阵与三条全局断言 |

无新源文件，`CMakeLists.txt` 不改。新增字符串仍全部 ASCII，`chemistry/` 不碰 GL/ImGui/glm。

## 6. 验证

```bash
cmake --build build -j$(nproc)          # 0 warning
ctest --test-dir build --output-on-failure
#   3/3 passed：chemistry_data 831 条断言（+529，含逐元素轨道遍历），0 失败
./build/molecule_viewer --dump-config Fe   # 见上：config=... 与 3d 行 ud u u u u
./build/molecule_viewer --dump-config Cr   # config=...3d5 4s1；3d 行 u u u u u，4s 行 u
./build/molecule_viewer --dump-config Cu   # config=...3d10 4s1；3d 行 ud ud ud ud ud
./build/molecule_viewer --dump-element O   # ... ox=-2,-1 config=1s2 2s2 2p4
./build/molecule_viewer --dump O | head -2 # 旧路径不变
```

## 7. 今日功能的变化与修改

- **界面没有变化**；旧 `elements.json` 相关面板与 `--dump*` 不变。
- `--dump-config` 输出新增 `config=<排布式>` 与 `orbitals` 列（ASCII `u/d/ud`）；
  `--dump-element` 行尾新增 `config=<排布式>`。两者都是 D28–D32 过渡命令，D33 删除。
- CTest `chemistry_data` 由 302 条断言增至 831 条。
- 本版不支持：离子排布（D36）、配置缓存（D37）、f 轨道 3D 形状；数据仍只有 10 个代表元素（D32 补齐 118）。

## 8. 提交建议（已按此提交）

```bash
# devlog 分支
git add README.md principles/day31-轨道展开与排布式.md releasenotes/day31-轨道展开与排布式.md
git commit -m "docs(day31): 轨道展开与 ASCII 排布式原理、发布说明与索引"
git push origin devlog

# main 分支（只 add 当天文件；CMakeLists 无改动）
git add src/chemistry/electron_config.cpp src/app/cli.cpp tests/test_chemistry.cpp
git commit -m "feat(chemistry): 轨道展开（泡利+洪特）与 ASCII 排布式字符串"
git push origin main
```
