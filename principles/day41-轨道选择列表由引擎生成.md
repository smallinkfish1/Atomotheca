# 第 41 天实现原理：轨道选择列表由引擎生成

阶段 D（能级图与轨道面板接入新引擎）第 3 天。

前两天的能级图已经改成逐轨道读引擎 `OrbitalState`（D39）并支持全部 118 元素（D40），
但左侧控制面板里的 **ORBITAL SHAPE** 还是旧的样子：形状下拉框固定九种（s / p / d），
和当前停在哪个元素、带什么电荷毫无关系。用户点开 Fe 看到的是「s / p / d 随便挑」，
点开 U 也一样 —— 面板不知道这个原子到底有哪些亚层，更不知道哪些亚层有电子。

D41 把**亚层选择列表**接进引擎：可选亚层来自 `ElectronConfigResult::subshells`
（和能级图同一份数据），默认只列价层、可展开全部有电子亚层，选中项随元素 / 电荷切换校验并回退，
形状下拉按选中亚层的角量子数 `l` 过滤；f 亚层可以选中但只提示 `f shape not implemented yet`
（f 形状网格不在本轮）。

| 改动前 | 改动后 |
|---|---|
| 面板只有 9 种形状下拉，与元素无关 | 先列当前原子的亚层（`3d (6 e-)`），再列该亚层 `l` 对应的形状 |
| 不知道哪些亚层有电子 | 默认价层（Fe：`3d` / `4s`；U：`5f` / `6d` / `7s`），`All subshells` 展开全部 |
| `(n,l)` 无处可放 | `ui::OrbitalState` 增 `selectedN / selectedL`（不进 `AtomState`，D11） |
| 选不到 f 亚层 | 能选到并提示 `f shape not implemented yet`；3D 视图不绘制 |

只改 UI / 控制面板调用与两处绘制判断，**不动** `chemistry/` 规则，也不改 `--dump-orbital`。

---

## 1. 数据从哪来：`subshells` 而不是自己数电子

引擎 `ElectronConfigResult::subshells` 是一组 `SubshellResult`：

```cpp
struct SubshellResult
{
    Subshell                  key;        // n / l / rank / capacity()
    int                       electrons;  // 该亚层电子数（0 也可能保留：阳离子被剥空的亚层）
    std::vector<OrbitalState> orbitals;   // 2l+1 个（ml = -l..+l，spinUp / spinDown）
};
```

轨道面板只读 `key`（`n` / `l`）、`electrons` 与 `orbitals.size()`，**不读 JSON、不自己填电子**。
和能级图一样，它只做「怎么显示」，化学结果全部来自 `chemistry::ElectronConfigEngine`。

### 1.1 什么时候取结果

`drawOrbitalControls(state, engine, z, charge)` 的调用方 `control_panel.cpp` 只传
`g_configEngine`、`g_atom.z`、`g_atom.charge`；函数在 `CollapsingHeader` 确认展开之后才向引擎取结果：

```cpp
chemistry::ElectronConfigResult ionValue;
const chemistry::ElectronConfigResult* config = nullptr;
if (charge == 0)
    config = engine.getCachedByZ(z);          // D37：共享引擎缓存指针
if (config == nullptr)
{
    ionValue = engine.computeByZ(z, charge);  // 离子现算到局部变量
    config   = &ionValue;
}
```

- 中性原子直接拿 119 格缓存的 `const` 指针，不拷贝 `subshells`；
- 离子（`charge != 0`）每次在展开状态下现算一份，存在函数局部变量里随函数结束销毁；
- 折叠区收起时不碰引擎 —— 之前每帧无条件取结果会在离子状态下每帧复制 vector。

---

## 2. 默认只列价层：判据与例子

`subshells` 本身按 `rank` 升序包含全部有电子的亚层（阳离子还可能保留 `electrons == 0` 的被剥空亚层）。
面板先排除 `electrons <= 0`，再按下面的**价层判据**过滤（`All subshells` 关时）：

设占据的最高主壳层为 `maxN`，`hasDFAtMaxN` 表示 `maxN` 壳层是否有 d 或 f 占据：

```cpp
bool isValenceSubshell(const chemistry::SubshellResult& s, int maxN,
                       bool hasDFAtMaxN)
{
    if (s.electrons <= 0) return false;
    const bool df = (s.key.l == 2 || s.key.l == 3);
    if (s.key.n == maxN)
        return hasDFAtMaxN ? df : true;
    if (!df) return false;
    return s.electrons < s.key.capacity() || s.key.n == maxN - 1;
}
```

逐条解释：

1. **最大占据壳层 `n = maxN`**：
   - 该层没有 d/f 占据时，列这层的 s/p（Fe 的 `4s`，O 的 `2s` / `2p`，U 的 `7s`）；
   - 该层有 d/f 占据时只列该层 d/f（Fe²⁺ / Fe³⁺ 的 `3d`，不会把 `3s2 / 3p6` 当价层）。
2. **更低 `n` 的 d/f**：部分填充（`0 < electrons < capacity`）一定列（Fe 的 `3d6`、Gd 的 `4f7`、U 的 `5f3 / 6d1`）。
3. **紧邻外层的 d/f（`n == maxN - 1`）**：即使填满也列（Cu `3d10 4s1`、Zn `3d10 4s2`、Au `5d10 6s1`），
   因为 d 区元素的外层 d 壳层习惯上算价层；更内层填满的 d/f 不算（Hg 的 `4f14` 不列）。

实测（临时脚本调引擎打印，脚本不入库）：

| 元素 / 离子 | 默认价层列表（按 n、l 升序） | 全部有电子亚层（`All subshells`） |
|---|---|---|
| H | `1s (1 e-)` | `1s` |
| O | `2s (2 e-)`、`2p (4 e-)` | `1s`、`2s`、`2p` |
| Fe | `3d (6 e-)`、`4s (2 e-)` | `1s`…`3p`、`4s`、`3d` |
| Cr | `3d (5 e-)`、`4s (1 e-)` | `1s`…`3p`、`4s`、`3d` |
| Fe²⁺ | `3d (6 e-)` | `1s`…`3p`、`3d`（4s 被剥空，不列） |
| Fe³⁺ | `3d (5 e-)` | `1s`…`3p`、`3d` |
| Cu | `3d (10 e-)`、`4s (1 e-)` | `1s`…`3p`、`4s`、`3d` |
| Pd | `4d (10 e-)` | `1s`…`4p`、`4d` |
| U | `5f (3 e-)`、`6d (1 e-)`、`7s (2 e-)` | 18 个有电子亚层（`1s`…`6p`、`7s`、`5f`、`6d`） |
| H⁺ | 空（0 电子，`subshells` 全空） | 空 |
| `Xx` / invalid | 无列表，退回旧的九种形状选择 | — |

### 2.1 列表顺序

过滤后的候选按 **`n` 升序、同 `n` 按 `l` 升序**排序（与排布式书写顺序一致）：
Fe 显示 `3d` 在 `4s` 之前，U 显示 `5f`、`6d`、`7s`。
每个选项标签由 `subshellName(n, l)` + 电子数现拼：

```text
3d (6 e-)
```

（全 ASCII；ImGui 默认字体不含上标与中文。）

### 2.2 `All subshells` 开关

`OrbitalState::allSubshells` 默认 `false`。关时只列价层；打开后列全部 `electrons > 0` 的亚层。
`All subshells` 复选框在构建候选列表**之前**绘制，所以取消勾选当帧列表就收回价层。

---

## 3. 选中状态放哪、何时回退

### 3.1 不进 `AtomState`（D11）

`AtomState` 只放「看哪个原子」（`z` / `charge` / `view`）；`(n, l)` 是视图选择，D41 放进 `ui::OrbitalState`：

```cpp
struct OrbitalState
{
    bool visible = false;
    orbital::ShapeKind kind = orbital::ShapeKind::S;
    float alpha = 0.28f;
    bool hideMolecule = true;

    int  selectedN = 0;          // 0/0 = 还没选过
    int  selectedL = 0;
    bool allSubshells = false;

    bool shapeSupported() const { return selectedL >= 0 && selectedL <= 2; }
};
```

不另存 `cachedZ / cachedCharge`：每帧拿当前 `config` 与 `selectedN / selectedL` 比一下即可，
不需要「元素变了要刷新」的另一份状态（D23 的原则：只存用户选了什么，派生值现算）。

### 3.2 校验与回退

每次画面板：

1. 在候选列表（当前受 `allSubshells` 过滤后）里找 `key.n == selectedN && key.l == selectedL`；
2. 找不到 → 回退到**价层第一个**候选；优先挑 `l <= 2` 的（能画的），
   避免 U 这类元素一上来落在 `5f`；
3. 没有候选（无数据 / invalid / H⁺ 这样 0 电子）→ 把 `selectedN / selectedL` 清 0，
   面板显示 `No occupied subshells` / `No element data`，退回旧的「九种形状全列」行为。

这条规则覆盖三种情况：

- **换元素**：Fe 选了 `3d` → 点 H → H 的候选只有 `1s`，`3d` 不在列表 → 回退 `1s`，不崩；
- **换电荷**：Fe 选了 `3d` → Fe²⁺ 仍有 `3d`（6 e-）→ 保留选择不变；
  Fe 选了 `4s` → Fe²⁺ 的 4s 被剥空（`electrons == 0`，不列）→ 回退价层第一个 `3d`；
- **收起 `All subshells`**：Fe 全列表里选了 `1s` → 取消勾选 → `1s` 不在价层列表 → 回退 `3d`。

---

## 4. 形状下拉按 `l` 过滤；f 只提示不画

### 4.1 `l` 与形状的对应

`orbital::ShapeKind` 仍是既有 9 种（D19），不新增形状：

| 选中的亚层 `l` | 可用形状 | 切换亚层时的默认形状 |
|---|---|---|
| `l = 0`（s） | `S` | `S` |
| `l = 1`（p） | `Px` / `Py` / `Pz` | `Pz` |
| `l = 2`（d） | `Dxy` / `Dyz` / `Dxz` / `Dx2Y2` / `Dz2` | `Dz2` |
| `l = 3`（f） | 无（不显示形状下拉） | 不改 `kind`，只提示 |

规则：选中亚层的 `l <= 2` 时，若当前 `kind` 的 `l` 与它不同，就切到该 `l` 的默认形状；
相同则保留用户在当前 `l` 里选的具体朝向（例如 `3d` 里选了 `d_xy`，换到 `4d` 仍是 `d_xy`）。
形状下拉只列 `shapeL(kind) == l` 的形状，避免「亚层是 `4s`、画的却是 `p_z`」这种不一致。

选中 f 亚层（`l == 3`）时：

- 面板显示橙色提示 `f shape not implemented yet` 与
  `choose an s / p / d subshell to view its shape`，不显示形状下拉与不透明度控件；
- `OrbitalState::shapeSupported()` 返回 `false`；
- `app/scene.cpp` 的 `moleculeHidden()` 与 `render/renderer.cpp` 的三阶段绘制入口都加上
  `g_orbital.shapeSupported()` 判断，所以即使 `Show in 3D view` 勾着，3D 里也不会继续画上一个形状
  （否则会出现「面板写着 5f、场景里却画着 6d」的误导）。切回 `6d` 或别的 s/p/d 亚层后恢复绘制。

---

## 5. 面板长什么样（预期，供用户自查）

`ORBITAL SHAPE  (O)` 折叠区从上到下：

```text
[ ] Show in 3D view
[ ] All subshells
Subshell  [3d (6 e-) v]
Shape     [d_z2       v]
angular part: r = |3z^2-1|/2
drawn at molecule centre
Opacity  [====......]  0.28
[ ] Hide molecule
```

- 无亚层数据（数据库没加载 / invalid / 零电子）时 `Subshell` 不显示，改为一行灰色提示
  `No element data` 或 `No occupied subshells`，下面仍是原来的九种形状选择；
- 选中 f 时把 `Shape` 一行换成：
  ```text
  f shape not implemented yet
  choose an s / p / d subshell to view its shape
  ```
- 下拉列表里的每一行就是 `subshellLabel` 文本，`ImGui::Selectable` 判断当前选中项并
  `SetItemDefaultFocus()` 让键盘上下键焦点跟随。

---

## 6. 验证

| 项 | 结果 |
|---|---|
| 构建（`cmake --build build -j 4`） | 0 warning |
| `ctest --test-dir build --output-on-failure` | 3/3 passed：`element_data` 6457、`crystal_data` 48、`chemistry_data` 28170 |
| 30 条 `--dump*` 与 D40 基线（`build/regress/d40`） | 逐字节一致，差异列表为空（含 `--dump-orbital p_z`） |
| `--dump-orbital`（省略形状 = 九种全打） | exit 0，九种形状自检输出不变 |
| 非 ASCII 源码字面量扫描（`~/.cache/mv-scripts/scan_zh.py`） | `TOTAL 0` |
| glad include 检查 | 恰好 3 行（`main.cpp` / `shader.h` / `render/renderer.cpp`） |
| `main.cpp` 行数 | 246（不变） |
| 价层判据核对（临时脚本调引擎） | Fe `3d/4s`、Cr `3d/4s`、U `5f/6d/7s`、Fe²⁺ `3d`、Fe³⁺ `3d`、Cu `3d/4s`、Pd `4d`、O `2s/2p`、H `1s`、H⁺ 空，符合预期 |
| 新增数据层单测 | 无（纯 UI 选择 / 过滤改动，未改规则与数据层） |

---

## 7. GUI 预期结果（本环境无显示服务器，未截屏）

启动 `./build/molecule_viewer`（默认看 O 原子）：

- **默认 O**：`ORBITAL SHAPE` 展开后可见 `Subshell [2s (2 e-) v]`，下拉列表只有 `2s (2 e-)` 与
  `2p (4 e-)`；`Shape` 下拉只有 `s`（当前），选 `2p` 后形状下拉只剩 `p_x / p_y / p_z`，
  当前为 `p_z`，公式变成 `r = |z|`；
- **Fe**：点周期表 Fe → `Subshell` 下拉列表为 `3d (6 e-)`、`4s (2 e-)`（顺序如此），默认选中 `3d`，
  `Show in 3D view` 后画 `d_z2`；打开 `All subshells` 后列表出现 `1s (2 e-)`、`2s`、`2p`、`3s`、`3p`、`4s`、`3d`；
  只打开 `All subshells` 不改变当前选中项；
- **Cr**：`Subshell` 列表显示 `3d (5 e-)` 与 `4s (1 e-)`，默认 `3d`；
- **先选 Fe 的 3d 再切到 H**：点周期表 H，`Subshell` 自动变成 `1s (1 e-)`，`Shape` 只剩 `s`，
  3D 形状从 d 变成 s 球，不崩溃、不残留 3d 选择；
- **切电荷**：Fe 选 `4s` 后按 `-` 减电子？按 `+` 变成 Fe²⁺：`4s` 不再出现在列表（0 电子被剥空），
  选中项自动回退到 `3d (6 e-)`；再按 `-` 回中性，`4s` 重新出现；
- **U**：`Subshell` 列表为 `5f (3 e-)`、`6d (1 e-)`、`7s (2 e-)`，默认回退到可绘制的 `6d (1 e-)`
  （`d_z2` 形状）；手动选 `5f (3 e-)` 后形状区显示 `f shape not implemented yet`，3D 视图里不画任何轨道形状；
  选回 `6d` / `7s` 恢复；
- **收起 All**：打开 `All subshells` 选 `1s`，取消 `All subshells` 后自动回到价层第一个（O 是 `2s`，Fe 是 `3d`）；
- **无数据 / invalid**：若元素库加载失败，面板显示 `No element data` 与九种形状下拉，行为同 D19；
- **快捷键**：`O` 仍然只切换 `Show in 3D view`；`--dump-orbital` 九种形状输出与 D40 完全一致。

---

## 8. 改动文件

| 文件 | 改动 |
|---|---|
| `src/ui/orbital_panel.h` | 包含 `chemistry/electron_config.h`；`OrbitalState` 增 `selectedN / selectedL / allSubshells` 与 `shapeSupported()`；`drawOrbitalControls` 签名改为 `(state, engine, z, charge)` |
| `src/ui/orbital_panel.cpp` | 展开后按 D37 方式取引擎结果（中性缓存指针 / 离子局部现算）；`shapeL` / `defaultShapeForL` / `isValenceSubshell` / `subshellLabel` 辅助；`All subshells` 开关；亚层候选过滤 + 按 `(n, l)` 排序；选中校验与价层回退（优先 `l <= 2`）；`Subshell` 下拉 + 标签；形状下拉按 `l` 过滤与同步 `kind`；f 亚层提示。旧九种形状行为在无数据时保留 |
| `src/ui/control_panel.cpp` | 调用改为 `drawOrbitalControls(g_orbital, g_configEngine, g_atom.z, g_atom.charge)` |
| `src/app/scene.cpp` | `moleculeHidden()` 的轨道项加 `g_orbital.shapeSupported()` |
| `src/render/renderer.cpp` | 三阶段绘制里 `drawOrbitals` 调用条件加 `g_orbital.shapeSupported()`（f 亚层不画） |
| `README.md` | 3D 轨道形状特性、面板说明、轨道形状章节（亚层下拉 / 价层判据 / 回退 / f 提示）、技术要点、目录树注释 |
| `AGENTS.md` | 进度概览、Day 41 进度行、当前推进提示（下一开发日 D42）、目录树行数与说明、技术债（f 提示 / 选择状态归档位置） |
| `devlog/dailyplan.md` | D41 状态改「完成」 |
| `devlog/milestone.md` | 当前位置 D41 完成、阶段进度、阶段总表 D 行、进度快照加 D41 |
| `devlog/generalplan.md` | 基线标题（第 41 天）、Git 行、调用点列表、轨道 / 云面板基线行、f 轨道限制描述、代码规模 |

devlog 分支新增：`principles/day41-轨道选择列表由引擎生成.md`、`releasenotes/day41-轨道选择列表由引擎生成.md`；
更新 `README.md` 索引。

---

## 9. 已知限制

- **f 形状未实现**：`ShapeKind` 仍只有 9 种（s/p/d）；选到 f 亚层只提示 `f shape not implemented yet`
  并停止绘制，f 轨道形状（7 个实球谐网格）仍在 `devlog/backlog.md` 等待排期。
- **`All subshells` 不列 0 电子亚层**：阳离子被剥空的亚层（如 Fe²⁺ 的 4s）只出现在能级图里，
  不进入轨道面板列表（按计划「有电子的亚层」）。
- **价层判据是教学简化**：最大 `n` 壳层 + 部分填充 d/f + 邻外层（`n = maxN - 1`）d/f；
  像 Hg 的 `4f14` 这类深层满壳不默认列出，需要勾选 `All subshells`；如需改判据只动 `isValenceSubshell`。
- **形状只按 `l` 过滤**：不区分 `m`（`ml`），也不把 `subshells[i].orbitals` 的电子占用画到 3D 形状上 ——
  3D 里画的仍是单个角向形状的示意（与 D18/D19 一致）。
- **轨道仍画在分子中心**：不跟随选中原子（既有技术债，未在本轮处理）。
- **切换时形状自动切换**：切换亚层 `l` 会自动把 `Shape` 切到该 `l` 的默认形状
  （`s` / `p_z` / `d_z2`）；同 `l` 内切亚层保留用户已选的朝向。
- 无新增数据层单测与 GUI 自动化；界面观感需用户按 §7 自查。

---

## 10. 提交建议（已按此提交）

```bash
# main
git add src/ui/orbital_panel.h src/ui/orbital_panel.cpp \
        src/ui/control_panel.cpp src/app/scene.cpp src/render/renderer.cpp \
        README.md AGENTS.md \
        devlog/dailyplan.md devlog/milestone.md devlog/generalplan.md
git commit -m "feat(ui): 轨道面板亚层列表改读引擎 subshells（价层过滤、回退、形状按 l、f 提示）"
# devlog 分支（worktree ../molecule-viewer-devlog）
git add principles/day41-轨道选择列表由引擎生成.md \
        releasenotes/day41-轨道选择列表由引擎生成.md README.md
git commit -m "docs(day41): 轨道面板亚层选择原理、发布说明与索引"
```
