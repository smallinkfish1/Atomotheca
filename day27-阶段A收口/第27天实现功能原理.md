# 第 27 天实现功能原理：阶段收口日到底在做什么

今天没有新功能，只有三件事：**把 main 搬瘦**、**给数据层加自动测试**、**按规则发版**。
这一篇解释这三件事背后的道理，以及为什么「搬代码」也需要验收标准。

---

## 第一部分：重构

### 1. 一个文件该有多大？

`main.cpp` 在最开始的第 0–14 天是全部程序（2000 多行），后来按层切到 368 行（D21），
D22–D26 又陆续加了 `updateExcitation()` 与数据库加载，涨回 412 行。

一个文件的合适大小没有绝对数字，但有一个可操作的标准：**它是否只承担一种职责**。
今天的 main 承担了十几种职责（窗口提示、GL 状态、ImGui 开关、数据库加载、分子加载、打印摘要、
每帧面板、每帧同步、相机、绘制编排、清理），其中至少三类完全不需要待在「入口」里：

- 「怎么初始化 GLFW、失败时给人看什么」—— 启动时执行一次；
- 「清屏后按什么顺序画哪几批」—— 属于渲染层；
- 「启动时打印分子摘要」—— 属于应用层。

因此计划给出的行数上限（D21→368、D27→≤300、D33→≤280、D40→≤250、D45→≤200、D46→≤150）
不是「为了短而短」：它是在每次阶段收口时**逼着你把新长出来的东西放回它该去的层**。

### 2. 为什么窗口生命周期放 `app/window`，而 GL 状态放 `render`

依赖方向是一条单向链：

```
main → {render, ui} → app → orbital
```

- `app/` 的契约是「不碰 OpenGL」。它要判断 `glfwCreateWindow` 是否失败、要设置窗口标题，
  这些是 GLFW 的窗口 API，不是 GL API。只要用 `#define GLFW_INCLUDE_NONE`，
  `glfw3.h` 就不会把 `<GL/gl.h>` 带进来，文件里也不会出现任何 `gl*` 函数调用 —— 分层没有被破坏。
- `glEnable(GL_DEPTH_TEST)`、`glClear`、`drawMoleculeOpaque()` 这些必须留在 `render/`：
  `renderer.cpp` 本来就是「唯一调用 OpenGL 的地方」。
- `framebufferSizeCallback` 的 `glViewport` 留在 `main.cpp`：回调是 GLFW 注册的，里面调了 GL，
  如果把它挪到 `app/` 就需要 app include glad，违反铁律。这也是为什么 `glad/include` 检出来仍然是
  3 行：`main.cpp`、`shader.h`、`render/renderer.cpp`。

### 3. 「只搬不改」为什么难，以及怎么保证

搬代码时人最容易顺手「优化」：把循环合并、改一下打印格式、把 `std::endl` 换成 `"\n"`。
单看都没错，但程序的行为可能变了：

- `std::cout << ... << std::endl` 会刷新缓冲区，换成 `"\n"` 在异常退出时可能丢最后几行；
- 两行日志的顺序换了，CI 日志里 grep 出来的上下文就不一样；
- `std::max(1.0f, molR)` 改成 `std::max(1.0, molR)` 在双精度下结果相同，但类型不同，
  传入 `glm::vec3 * float` 时可能生成 `double` 版本的乘法 —— 数值会有 1e-7 级差异。

所以 D27 的守则是两条：

1. **代码逐行搬**：函数体、注释、错误文案、调用顺序原样复制；
2. **输出逐字节对比**：改之前先把所有 `--dump*` 命令的 stdout + stderr + 退出码存成文件，
   改完用 `cmp` 一条条比较；只允许出现版本号这种事先声明的差异。

这和 D21 的「重构验收标准是输出逐字相同」完全一样，也是 plan2 §1 里保留五个 `--dump` 基线的理由。

### 4. 一次 `renderFrame()` 里到底剩下什么

搬走之后，主循环的骨架可以一眼读完：

```
时间/事件 → 更新跃迁相位 → 自动旋转矩阵
→ ImGui 面板（控制面板 / 周期表 / 能级图 / 2D 视图）
→ 场景 sync（点云 / 原子模型 / 晶体：都是「逐帧调用、内部比对」）
→ camera::update() → 取 view / projection
→ 分子可见时画标签
→ ImGui::Render()
→ render::drawScene()（清屏 + 三阶段绘制）
→ ImGui 后端渲染 + SwapBuffers
```

可以检查一个原则：**凡是和「这一帧要看什么」有关的判断都在 main**（哪个面板开着、哪种视图、
哪些物体要同步）；**凡是「怎么画」的都在 render**（GL 状态、uniform、批次顺序）。
`render::drawScene()` 内部重新调用 `scene::moleculeHidden()` 等，是因为渲染层不能依赖 main 传下来的
临时布尔量 —— 同一份判断只有一个函数，三处（拾取、标签、渲染）共用。

---

## 第二部分：测试

### 5. 没有框架的测试怎么写

单元测试的本质就是三件事：

1. 调用一个函数，拿返回值；
2. 和期望值比较；
3. 全部通过返回退出码 0，有失败返回非 0 并打印原因。

`tests/check.h` 用 90 行宏完成这些：

```cpp
#define CHECK(cond)  do { ++test::checks; if (!(cond)) test::reportFailure(__FILE__, __LINE__, #cond); } while (0)
#define CHECK_EQ(actual, expected)  … 相等比较后打印 got / expected …
#define TEST_MAIN_END()  … 打印汇总，return failures == 0 ? 0 : 1 …
```

- `CHECK` 用 `#cond` 把表达式原文变成字符串，失败信息就自带上下文；
- `CHECK_EQ` 用 `const auto&` 绑定两边，兼容 `int`、`std::size_t`、`std::string`；
- 每个测试是一个普通 `main()` 可执行文件，不依赖任何测试运行器。

### 6. CTest 是什么

CTest 是 CMake 自带的测试驱动：`add_test(NAME … COMMAND …)` 往构建里登记一个「跑某个可执行文件」的条目，
`ctest` 依次运行并只看**退出码**。所以在 `CMakeLists.txt` 里：

```cmake
include(CTest)                     # 定义 BUILD_TESTING（默认 ON）
if(BUILD_TESTING AND NOT EMSCRIPTEN)
    add_subdirectory(tests)
endif()
```

`tests/CMakeLists.txt`：

```cmake
add_library(mv_data STATIC
    src/orbital/element.cpp
    src/data/crystal.cpp
    src/data/crystal_loader.cpp)
add_executable(test_element test_element.cpp)
target_link_libraries(test_element PRIVATE mv_data)
add_test(NAME element_data COMMAND test_element)
```

### 7. 为什么 `mv_data` 不链 GL

测试 target 只链三个纯数据源文件。这有三个效果：

- 无窗口环境（CI Linux runner、本机沙箱）可直接运行，几毫秒完成；
- **结构性守卫**：哪天有人在 `element.cpp` 里 include 了 glad 或调了 GL，
  `test_element` 编译/链接就会失败，不必靠人检查；
- 测试与程序读同一份数据：`MV_SOURCE_DIR` 是 CMake 在配置时写进编译器的宏，
  测试直接拼 `assets/data/elements.json` 的绝对路径，不依赖工作目录。

### 8. 测试覆盖什么、不覆盖什么

覆盖的是「**纯函数 / 纯数据**」的验收项 —— 它们有确定输入和确定输出，能被机器判定：

- 元素 36 个：`Σ electrons == atomicNumber`、`neutronCount >= 0`、`massNumber == Z + N`；
- 离子推算：`makeIon(Fe, +2)` 24 电子，`1s2 2s2 2p6 3s2 3p6 3d6`；
- 电荷范围：`addCharge` 夹紧 `[-4, Z]`，`makeIon(Fe, +27)` 不产生负电子；
- 跃迁：Hα 656.4 nm、红色、不可见光白色、`excitationTargets` 顺序；
- 数据加载：`transitions.json` 7 条、坏数据（反向 / 缺 note）被拒且报错带 `transitions[0]`；
- 晶体：NaCl 8 个位点、Na–Cl 282 pm × 6、`replicate` 2×2×2 = 64、`frac=1.2` 被拒。

不覆盖的：CLI 文案（依赖完整 app 层与窗口）、OpenGL 渲染、ImGui 面板交互。
这些仍然靠 `--dump*` 输出比对与人工打开窗口确认 —— 也就是 plan2「验证策略」里
「能机算的进 CTest，画面类靠肉眼」的分工。

### 9. 计划与代码对不上时怎么办

计划写「`makeIon(Fe,+8)` 返回错误」，但 D23 定下来的接口是：

```cpp
Ion Element::makeIon(int charge) const;   // 没有 error 参数，纯推算
```

范围校验由两处负责：

- `app::AtomState::addCharge()`：`std::clamp(charge + delta, MIN_CHARGE, z)`（界面 `+` / `-` 键）；
- `app/cli.cpp`：`charge > element->atomicNumber || charge < app::MIN_CHARGE` 时报错退出
  （`--dump-shells Fe 27` 期望退出码 255，已进回归清单）。

所以测试按**真实接口**写（`makeIon(Fe,+2)=24`、夹紧、剥光即停），并把「计划说的是旧接口」写入
plan2 §0.2 的偏离修订表 —— 文档跟着代码走，不反过来让代码迁就过期的计划。

---

## 第三部分：发版

### 10. 版本号的三段含义

plan2 §14.0：`major.minor.patch`

- `major` 保持 `0`，直到 D49 收口才进 `1.0.0`；
- `minor` = 阶段：A 原子与离子 = `3`，B 晶体 = `4`，C 编辑器 = `5`，D UI = `6`；
- `patch` = 这个阶段第几次发布，从 0 开始，只增不减、不复用。

阶段 A 在 D24 提前发过 `0.3.1`，因此收口号是下一个未用号 `0.3.2`，`0.3.1` 不能再用。
唯一来源是 `CMakeLists.txt` 的 `project(MoleculeViewer VERSION 0.3.2)`，它经 `APP_VERSION` 编进程序。

### 11. CI 怎么把多天的说明拼成一篇 Release

`build.yml` 的 Release job 在 tag push 时：

1. 取 `GITHUB_REF_NAME` 去掉前缀 `v` 与后缀（如 `-rc`）得到 `TAG_VERSION`；
2. `find devlog -maxdepth 2 -name releasenote.md | sort` 按路径排序遍历（即按天）；
3. 读每份文件 front matter 的 `version`，**等于** `TAG_VERSION` 的才收；
4. 每份之间插 `---`；`title` 作为 `## <title>`；正文里的 `##` 降一级成 `###`。

因此 D25、D26、D27 三篇的 `version` 必须都写成 `0.3.2`，才会拼成一篇
「D25 离子晶体 → D26 电子跃迁 → D27 收口」的 Release 正文。
非发版日写 `version: pending` 的原因也在这里：`pending` 永远匹配不到任何 tag，
不会把没打算发的某一天吸进别的版本里。

### 12. 为什么阶段收口日往往没有「新功能」

计划把功能和收口分开（每 5–7 天：前 N-1 天写功能，最后一天收口）。这不是偷懒：

- 功能日可以自由试错，收口日才做清理与重构，两者的验收标准不同
  （功能日看新输出，重构日看**旧输出逐字不变**）；
- 所有文档、`releasenote` 的版本号、回填、索引和 tag 都在收口日一次完成，
  避免「边写功能边改版本号」造成的积累误差（D22–D24 之前曾把版本号写错成 `0.14.0`）。

---

## 附：今天引入的术语

| 词 | 意思 |
|---|---|
| CTest | CMake 自带的测试驱动，用 `add_test()` 登记测试并只看退出码 |
| 退出码 | 进程 `return` 的值（UNIX 上 0–255）；CTest、CI 都靠它判断成败 |
| 逐字节回归 | 把程序输出存成文件，改动前后用 `cmp` 比较是否完全相同 |
| 夹紧（clamp） | `std::clamp(x, lo, hi)`：小于 lo 取 lo、大于 hi 取 hi |
| 单元测试 | 只测一个数据层函数/模块的输入输出，不启动窗口、不依赖外部服务 |
| front matter | Markdown 文件开头 `---` 之间的 `key: value` 元数据（这里的 `version` / `day` / `title`） |
| tag | git 里给某次提交起的名字；`v0.3.2` 会触发 CI 编译并创建 Release |
| 阶段收口 | 每个阶段最后一天：重构、补文档、回填版本号、打 tag 发版 |
