# 第 29 天实现原理：`AufbauOrder` 与 rank

阶段 B（化学规则引擎与 118 元素数据）的第 2 天。昨天把 schema v2 的数据层立了起来，
今天做**规则引擎的第一步**：不再手写 19 个亚层的填充顺序，而是由构造原理（Aufbau / Madelung 规则）
现算出来，给出 `rank`（第几个填）与每个亚层的容量。新增 `src/chemistry/aufbau_order.{h,cpp}`，
并在命令行加一个过渡调试命令 `--dump-aufbau`。

---

## 1. 为什么顺序要由规则生成

旧 schema 里每个元素都手写 `subshells: [{n,l,e}, ...]`；电子先填哪个亚层这件事本身
在旧代码里隐式散落在各处（数据顺序、能级图排序、轨道面板）。表格化以后有两个问题：

1. **118 个元素都要靠手写**，写错不报错；
2. **同一份规则在多处各写一遍**（能级图按能量排、排布式按填充顺序排），容易分叉。

构造原理本来就是一条**排序规则**：

> 电子按主量子数 `n` 与角量子数 `l` 之和 `n + l` 递增填入亚层；
> `n + l` 相同时先填 `n` 小的；`n + l` 与 `n` 都相同时先填 `l` 小的。

即按三元组 `(n+l, n, l)` 升序。这样 `4s` 的 `(4,4,0)` 排 `(5,3,2)` 的 `3d` 前面，
`4f` 的 `(7,4,3)` 排在 `6s` `(6,6,0)` 之后——19 个亚层的顺序全部从这一条规则长出来。

## 2. 从规则到 19 项：怎么筛、怎么停

枚举 `n = 1..7`、`l = 0..n-1`（`l` 必须小于 `n`：第 1 层只有 `1s`，没有 `1p`），共 28 个候选。
按 `(n+l, n, l)` 排序后，从累加容量从 0 开始取，**累加到达 118 就停**：

| rank | 亚层 | 容量 | 累计 | | rank | 亚层 | 容量 | 累计 |
|---:|---|---:|---:|---|---:|---|---:|---:|
| 0 | 1s | 2 | 2 | | 10 | 5p | 6 | 54 |
| 1 | 2s | 2 | 4 | | 11 | 6s | 2 | 56 |
| 2 | 2p | 6 | 10 | | 12 | 4f | 14 | 70 |
| 3 | 3s | 2 | 12 | | 13 | 5d | 10 | 80 |
| 4 | 3p | 6 | 18 | | 14 | 6p | 6 | 86 |
| 5 | 4s | 2 | 20 | | 15 | 7s | 2 | 88 |
| 6 | 3d | 10 | 30 | | 16 | 5f | 14 | 102 |
| 7 | 4p | 6 | 36 | | 17 | 6d | 10 | 112 |
| 8 | 5s | 2 | 38 | | 18 | 7p | 6 | **118** |
| 9 | 4d | 10 | 48 | | | | | |

累计到 `7p` 恰好是 118 = 目前已知元素总数（`1s` 到 `7p` 的亚层全部填满刚好）：
这不是巧合，而是周期表长度 2、8、8、18、18、32、32 的来源——`2n²` 外壳容量按周期累加。
所以「取到累计 118」既不需要写死「19 项」，也不需要写死「停在 7p」：换一个电子数上限
（比如假设到 8 周期）顺序仍然成立。

### 容量公式

- 单个亚层：`l` 决定空间轨道数 `2l + 1`（`s` 1 个、`p` 3 个、`d` 5 个、`f` 7 个），
  每个空间轨道容纳 2 个自旋相反的电子 → **容量 = 2(2l+1)**：`s=2, p=6, d=10, f=14`。
- 主壳层 `n`：`l = 0..n-1` 求和 `Σ 2(2l+1) = 2n²` → `2, 8, 18, 32, 50, 72, 98`。

`Subshell::capacity()`（D28 头文件里已有）和 `capacityOfL(l)` 必须给同一个值，单测逐项核。
`capacityOfL(l)` 对 `l < 0` 返回 0、`shellCapacity(n)` 对 `n < 1` 返回 0，避免负数造出怪值。

## 3. 为什么返回 `const std::vector<Subshell>&`

D28 契约草图写的是 `std::vector<Subshell> aufbauSubshells()`（按值返回）。实现时改成**返回 const 引用**，
原因有两层：

1. 每日计划 D29 的验收要求「连续调用 `aufbauSubshells()` 1000 次返回同一地址（不重新分配）」——
   按值返回每次都会拷贝一个新的 vector，地址必然不同，这条验收无法通过，也违背「不每帧构造」；
2. 调用方是能级图、轨道面板、排布式计算，这些都可能在每帧里查顺序；一份函数内 `static const` 表
   只初始化一次（C++11 起局部静态初始化线程安全），返回引用零成本。

接口改动只在返回类型加 `const ...&`，名字与语义不变。单测里用 `data()` 指针 1000 次比对和
`&aufbauSubshells() == &aufbauSubshells()` 两条断言把这件事钉死。

## 4. 为什么例外不在这里处理

Cr 的 `3d5 4s1`、Cu 的 `3d10 4s1`、Pd 的 `4d10` 等 20 个例外**不改变填充顺序**，
而是在 Aufbau 填完之后按 `(n, l)` 打补丁（schema v2 的 `exceptions[Z]`，D30 实现）。
如果为了让 Cr 对而把 4s 调到 3d 后面，会连带 Cu、Ag、Au、La、Ce…全部错位。
规则和例外分开，是这个引擎能扩到 118 个元素的关键。

## 5. 改动的文件

| 文件 | 改动 | 为什么 |
|---|---|---|
| `src/chemistry/aufbau_order.h` | 新增：`aufbauSubshells()`、`capacityOfL()`、`shellCapacity()` | 规则引擎的公开接口；只依赖 `element_database.h` 里的 `Subshell` 类型 |
| `src/chemistry/aufbau_order.cpp` | 新增：枚举 `(n,l)` → 排序 → 取满 118；函数内静态缓存 | 把构造原理写成规则，不手写表 |
| `src/app/cli.cpp` | 加 `--dump-aufbau`（过渡，D33 删除）：打印 `rank / subshell / capacity / cumulative` 19 行表 | 不开窗口也能验收当天功能 |
| `tests/test_chemistry.cpp` | 新增第 3 节断言（19 项、前 10 项顺序、rank 连续、容量和 118、`rank(4s) < rank(3d)`、末项 7p、1000 次同地址、容量辅助函数） | 规则生成的顺序要让测试能反证 |
| `tests/CMakeLists.txt` | `mv_data` 加 `aufbau_order.cpp` | 测试链接 |
| `CMakeLists.txt` | `molecule_viewer` 加 `src/chemistry/aufbau_order.cpp` | 主程序链接（只暂存当天一行，Web 冻结改动留工作区） |

分层约束不变：`chemistry/` 不 include glad / GLFW / ImGui / glm；新增字符串字面量全部 ASCII；
`glad` include 仍恰好 3 行。

## 6. 验证

```bash
cmake --build build -j$(nproc)          # 0 warning
ctest --test-dir build --output-on-failure
#   3/3 passed：element_data / crystal_data / chemistry_data（238 条断言，0 失败）
./build/molecule_viewer --dump-aufbau
#   表头 rank subshell capacity cumulative，19 行：
#    0  1s   2    2
#    1  2s   2    4
#    2  2p   6   10
#    3  3s   2   12
#    4  3p   6   18
#    5  4s   2   20     ← 4s 在 3d 之前
#    6  3d  10   30
#    7  4p   6   36
#    8  5s   2   38
#    9  4d  10   48
#   10  5p   6   54
#   11  6s   2   56
#   12  4f  14   70
#   13  5d  10   80
#   14  6p   6   86
#   15  7s   2   88
#   16  5f  14  102
#   17  6d  10  112
#   18  7p   6  118
./build/molecule_viewer --dump-element O   # 与 D28 相同：Z=8 period=2 group=16 block=p en=3.44 cov=0.66 vdw=1.52 ox=-2,-1
./build/molecule_viewer --dump O | head -3  # 旧路径不变：36 elements、Oxygen (O)
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/ | wc -l   # 3
```

## 7. 今日功能的变化与修改

- **界面没有变化**，旧 `elements.json`（v1）与所有既有面板/`--dump*` 行为不变。
- 新增过渡命令行 `--dump-aufbau`：不需要参数、不读数据文件、不开窗口，打印 19 行填充顺序表（`rank`、亚层、容量、累计电子）。
- CTest `chemistry_data` 断言从 142 条增至 238 条（新增 96 条）。
- 本版不支持：`--dump-aufbau` 只是 D29–D32 的过渡验收命令，D33 会并入统一的化学报告并删除；
  这里只给顺序与容量，**不含**例外补丁与电子填充（D30）。

## 8. 提交建议（已按此提交）

```bash
# devlog 分支
git add README.md principles/day29-AufbauOrder与rank.md releasenotes/day29-AufbauOrder与rank.md
git commit -m "docs(day29): AufbauOrder 与 rank 原理、发布说明与索引"
git push origin devlog

# main 分支（只 add 当天文件；CMakeLists 只暂存 D29 那一行，Web 改动留在工作区）
git add src/chemistry/aufbau_order.h src/chemistry/aufbau_order.cpp src/app/cli.cpp \
        tests/CMakeLists.txt tests/test_chemistry.cpp
git commit -m "feat(chemistry): 新增 AufbauOrder 与 --dump-aufbau（19 亚层按规则生成）"
git push origin main
```
