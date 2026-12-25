# Atomotheca 里程碑（Milestone）

> 这份文件回答：**现在走到哪了、每个阶段的完成标准是什么、什么时候发什么版本**。
> 配套文档：
> - [generalplan.md](generalplan.md) —— 总纲与长期规则（架构、契约、schema、验证、版本规则、交付约定）
> - [dailyplan.md](dailyplan.md) —— D28–D49 逐日任务
> - [backlog.md](backlog.md) —— D50+ 顺延事项（Web / 晶体迭代 / 分子编辑器 / 1.0.0）
>
> 2026-12-19 整理：取代已弃用的 `plan1.md` / `plan2.md` / `plan3.md`（旧版本保存在 git 历史里）。
> 本目录的四个计划文件留在 `main`；每日原理 `principles/`、截图 `screenshots/`、发布说明 `releasenotes/` 在独立 `devlog` 分支（本地 worktree `../molecule-viewer-devlog`；「使用说明」已取消）。

---

## 当前位置（2026-12-25，阶段 D 完成并收口 `0.6.0`）

- 阶段 B 收口提交 `e4f45d6`（`feat(chemistry): 切换全部调用点到 chemistry 引擎并收口阶段 B（0.4.0）`），
  随后用户提交 README 更新并打 tag **`v0.4.0`**（`9e6a25f`，已推送）。
  发布说明 D28–D33 已全部回填 `0.4.0` 并推送 devlog 分支。
- 阶段 C 收口提交（D38，`chore(release): 阶段 C 收口（0.5.0）与数据来源/文档更新`），`CMakeLists.txt` 版本 **`0.5.0`**；
  D34–D38 五篇 `releasenotes` 已回填 `0.5.0` 并推送 devlog 分支，用户已打 tag **`v0.5.0`**（`932c4bb`）。
- 阶段 C 进度：D34（118 格周期表布局）、D35（元素详情面板）、D36（离子的电子排布）、D37（配置缓存与性能）、D38（阶段 C 收口 `0.5.0`）全部完成。
- 阶段 D 进度：D39（能级图读取 `OrbitalState`）、D40（能级图支持全部元素与能级交错）、D41（轨道选择列表由引擎生成）、D42（阶段 D 收口 `0.6.0`）全部完成；
  阶段 D 收口提交后 `CMakeLists.txt` 版本 **`0.6.0`**，D39–D42 四篇 `releasenotes` 已回填 `0.6.0` 并推送 devlog 分支，待用户打 tag **`v0.6.0`**；下一个开发日 **D43**（阶段 E UI 重做开始）。
- 当前有效路线：**化学规则引擎与 118 元素（B，完成）→ 周期表补全（C）→ 能级图/轨道接入（D）→ UI 重做（E）**；
  D50+ 顺延项见 [backlog.md](backlog.md)。
- 工作树冻结项（D28–D49 不提交、不修改）：仅 Web 相关改动（`web/`、`web.yml`、`CMakeLists.txt` / `AGENTS.md` / `src/app/input.cpp` 的 Web 段落），详见
  [generalplan.md](generalplan.md)「工作树冻结项」。**README.md 不再冻结**：2026-12-20 起每天随功能变化同步更新并提交。

## 阶段总表

| 阶段 | 天数 | 主题 | 版本段 | 收口日 | 状态 |
|---|---|---|---|---|---|
| A | D22–D27 | 原子与离子补完 | `0.3.x` | D27 | **完成**，已发 `v0.3.2` |
| **B** | **D28–D33** | **化学规则引擎与 118 元素数据** | `0.4.x` | D33 | **完成**，已收口并打 tag `v0.4.0`（`9e6a25f`） |
| **C** | **D34–D38** | **周期表补全与元素详情 / 离子** | `0.5.x` | D38 | **完成**，已收口 `0.5.0`（待用户打 tag） |
| **D** | **D39–D42** | **能级图与轨道面板接入新引擎** | `0.6.x` | D42 | **完成**，已收口 `0.6.0`（待用户打 tag `v0.6.0`） |
| **E** | **D43–D49** | **UI 重做** | `0.7.x` | D49 | 待开始，收口 `0.7.0` |
| F+ | D50+ | Web / WebAssembly、晶体与晶胞迭代、分子编辑器、`1.0.0` | 待定 | 待重新排期 | 顺延，见 [backlog.md](backlog.md) |

> 用户 2026-12-19 定的方向：先往**原子 / 结构化学**推进，补全 118 元素周期表，然后重做 UI；
> Web 等 UI 重做完再做。D50+ 的顺序到时再确认。

---

## 各阶段目标与完成定义

### 阶段 A：原子与离子补完（D22–D27，已完成）

- 交付：元素数据 14 字段（36 元素 H–Kr、43 条离子记录）、`AtomState` 单一来源、2D 玻尔视图、3D 原子核与壳层、
  NaCl 离子晶体、电子跃迁示意（能级图点击激发 + 2D 跳层 + 3D 闪光）、`app/window.*` 抽离、`main.cpp` 412→246 行、
  `tests/` 首次进 CTest（2 组 915 断言）。
- 版本：`v0.3.1`（D24 提前）、`v0.3.2`（D27 收口；D25–D27 三份发布说明同填 `0.3.2`）。
- 后续补记（2026-12-19）：Emscripten 3.1.69 实际编过 wasm 并无头 Chromium 实测可运行；改动冻结未提交。

### 阶段 B：化学规则引擎与 118 元素数据（D28–D33，已完成，`0.4.0`）

- **目标**：把「电子排布」从存储数据变成规则计算结果，元素数据从 36 扩到 118，旧 `orbital/element.*` 退场。
- **完成定义（实际验收）**：D33 已删除过渡命令 `--validate-elements`（由 `ctest` 3 组与 `--dump` 统一报告取代）；
  `ctest` 3/3 全绿（`element_data` 6427 + `crystal_data` 48 + `chemistry_data` 27211 checks）；
  `--dump O` 显示新报告（`1s2 2s2 2p4` + 电负性/共价与范德华半径/氧化态/`subshells` 条带图/离子详情）；
  30 条既有 `--dump*` 命令回归（退出码全一致、非预期格式差异 0）；`main.cpp` 仍 246 行；构建 0 warning。
- **关键交付**：`src/chemistry/{orbital_state.h, element_database.*, aufbau_order.*, electron_config.*, transition.*}`、
  `assets/data/elements.json`（v2 schema，118 条 + `exceptions`）、`docs/data-sources.md`、`.dev/build_elements.py`、
  `tests/test_chemistry.cpp`；旧 `orbital/element.*`、`elements.v2.json`、4 个过渡命令已清理。
- **收口版本**：`0.4.0`（D28–D33 六篇发布说明同填 `0.4.0`）。
- **文档目录**（devlog 分支）：阶段总览 `principles/day28-33-化学引擎.md` + 逐日 `principles/day28-*.md` ~ `day33-*.md`；`releasenotes/day28-*.md` ~ `day33-*.md` 全填 `0.4.0`；截图放 `screenshots/`。

### 阶段 C：周期表补全与元素详情 / 离子（D34–D38，收口 `0.5.0`）

- **目标**：118 格完整周期表（含镧系 / 锕系两行）、元素详情、离子排布、配置缓存。
- **完成定义**：能点中 1–118 任意元素；选 O 看到完整静态属性与 `1s2 2s2 2p4`；Fe²⁺ / Fe³⁺ / O²⁻ 排布正确；
  热路径不再每帧重算（缓存命中、指针稳定）。
- **关键交付**：`ui/periodic_table.*` 118 格布局 + 详情 + 氧化态按钮（由 `common_oxidation_states` 生成）、
  `chemistry/electron_config.*` 离子排布与 `getCachedByZ`、`--dump-table` 新基线。
- **文档目录**（devlog 分支）：阶段总览 `principles/day34-38-周期表补全.md` + 逐日 `principles/day34-*.md` ~ `day38-*.md`；`releasenotes/day34-*.md` ~ `day38-*.md`。

### 阶段 D：能级图与轨道面板接入新引擎（D39–D42，收口 `0.6.0`）

- **目标**：删除能级图自己的电子填充 / 洪特逻辑，轨道面板的可选亚层来自引擎；所有元素都能画。
- **完成定义**：Fe / Cr / U 的能级图箭头与排布式一致，能级图可滚动；轨道下拉随元素与电荷变化；
  全仓库只有一份洪特实现。
- **关键交付**：`ui/energy_diagram.*` 改读 `chemistry::SubshellResult` 与 `rank` 排序、滚动定位 HOMO；
  `ui/orbital_panel.*` 亚层列表由引擎生成（选择状态在 `ui::OrbitalState`，不进 `AtomState`）。
- **文档目录**（devlog 分支）：阶段总览 `principles/day39-42-能级图与轨道接入.md` + 逐日 `principles/day39-*.md` ~ `day42-*.md`；`releasenotes/day39-*.md` ~ `day42-*.md`。

### 阶段 E：UI 重做（D43–D49，收口 `0.7.0`）

- **目标**：把当前「按 1100×700 摆的多个浮动 ImGui 面板」重做成统一的 **App Shell**：
  顶栏 + 可折叠侧栏 + 中央视口 + 底部状态栏 + 浮层；118 元素周期表、能级图、2D 原子视图都在新框架里，
  窗口从 640×480 到 4K 都可用，为后面的 Web / 触控铺路。
- **约束**：
  - 不换技术栈：仍是 Dear ImGui（当前 `v1.90.9` 非 docking 分支），**不引入 docking 分支 / 新第三方库 / 中文字体包**；
    布局用 `io.DisplaySize` + child window / 自算矩形实现。
  - UI 文案保持英文 ASCII；中文名只进数据 / 文档，不在 UI 直接渲染。
  - 不减功能：功能保全清单（示例分子、球棍/填充、光照、周期表、能级图、轨道、电子云、3D 原子、2D 视图、
    NaCl、快捷键、状态消息等）每项都要可达。
  - 所有位置每帧由窗口尺寸推导，不写死固定坐标。
- **完成定义**：功能保全清单全部可达；1280×720 / 800×600 / 640×480 布局通过（预期结果 + 用户自查）；
  `main.cpp` ≤ 220 行；`grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；
  `ctest` 全绿；版本 `0.7.0`。
- **文档目录**（devlog 分支）：阶段总览 `principles/day43-49-UI重做.md` + 逐日 `principles/day43-*.md` ~ `day49-*.md`；`releasenotes/day43-*.md` ~ `day49-*.md`。

### 阶段 F+：顺延项（D50+，待重新排期）

| 项 | 原位置 | 现状与说明 |
|---|---|---|
| Web / WebAssembly 网页版 | 旧 plan2 阶段 F（原 D50–D56，`web-v1.1.0`） | 已本地编过 + 无头 Chromium 实测 + `web.yml` / `shell.html`（工作树冻结）；等 UI 重做后再解冻，细节见 [backlog.md](backlog.md) |
| 晶体与晶胞迭代 | 旧 plan2 阶段 B（原 D28–D33） | 暂缓；现有 D25 的 NaCl 最小能力必须保持可用；未来作为「结构化学」阶段重启 |
| 分子编辑器 | 旧 plan2 阶段 C（原 D34–D40） | 暂缓 / 可选；`molfile_writer` 导出等随之顺延 |
| f 轨道形状（7 个） | 旧计划未排 | 本轮只做 f 数据与能级/轨道列表（形状仅 s/p/d 9 种）；需要时另加 |
| `1.0.0` 总收口 | 旧 plan2 D46–D49 | 不再绑定 D49；等顺延项完成后作为最终收口日 |

---

## 阶段收口门槛（每个阶段的最后一天都逐条过）

1. **功能与验收**：阶段完成定义逐条达到；新 GUI 视觉项把「预期结果」写进当日原理文档，由用户自查（**不自动启动 GUI 截图**）；
   既有能力底线不回归（2D 玻尔 / 3D 原子核 / NaCl / D26 跃迁 / CPK / 所有 `--dump*`）。
2. **构建与测试**：`cmake --build build -j$(nproc)` 零告警；`ctest --test-dir build --output-on-failure` 全绿；
   `grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/` 恰好 3 行；
   `chemistry/`、`data/`、`scene/`、`orbital/` 不 include glad / ImGui，`chemistry/` 不 include glm。
3. **回归与清理**：既有 `--dump*` 命令逐字回归（功能日格式变化须在文档写明）；源码字符串字面量非 ASCII 扫描为 0（D26 规则）；
   阶段 §清理清单逐项通过（见 [generalplan.md](generalplan.md)「迁移与清理清单」）。
4. **版本与文档**：`CMakeLists.txt` 升到阶段收口版本；本阶段所有天的 `releasenotes/dayNN-主题.md` 回填同一版本号；
   阶段总览 + 逐日原理写完；更新 [milestone.md](milestone.md) 进度快照与 `AGENTS.md` 当前进度；
   README 每天随用户可见功能 / 操作 / 命令 / 结构变化同步更新并提交（2026-12-20 起，不再只给建议）。
5. **提交与 CI**：发布说明 `releasenotes/dayNN-主题.md` 必须在打 tag 之前提交；push 后 CI（Linux + Windows MSVC 两平台）绿；
   tag 仍由用户打，授权开发期内 AI 按天 commit / push。
6. **行数预算**：`main.cpp` 246 行（D27 基线）——D33 不明显增长，D38 ≤ 246，D49 ≤ 220。

---

## 版本节奏（Tag 表）

| tag | 时间 | 内容 | 状态 |
|---|---|---|---|
| `v0.1.0` | Day 13 收尾 | 球棍/填充模型、文件解析、ImGui 面板、原子拾取（当时无发布说明，正文自动生成） | 已发 |
| `v0.2.0` | Day 18 收尾 + CI 修好 | 元素数据库、周期表、能级图、s/p 轨道 | 已发 |
| `v0.2.1` | Day 19 收尾后 | 五个 d 轨道、逐瓣索引区间、体积自检 | 已发 |
| `v0.2.2` | Day 20 收尾后 | 电子云点云、径向函数、相位染色、统计自检 | 已发 |
| `v0.3.0` | Day 21 收尾后 | 架构拆分：四层目录、`main.cpp` 2200→368 行、行为不变 | 已发 |
| `v0.3.1` | Day 24 收尾后（2026-12-13） | 原子视觉补完 D22–D24 三天合一 | 已发 |
| `v0.3.2` | Day 27 收尾后（2026-12-19） | 阶段 A 收口：离子化合物、电子跃迁、原子场景抽离 + CTest（含 D27 补记 wasm） | 已发 |
| `v0.4.0` | D33 收尾后（2026-12-19） | 阶段 B 化学规则引擎：v2 数据、Aufbau / ElectronConfig、118 元素、旧模块切换 | 已收口，已打 tag `v0.4.0`（`9e6a25f`） |
| `v0.5.0` | D38 收尾后（2026-12-20） | 阶段 C 周期表补全：118 格 + 镧系/锕系、元素详情、离子排布、缓存 | 已收口，已打 tag `v0.5.0`（`932c4bb`） |
| `v0.6.0` | D42 收尾后（2026-12-25） | 阶段 D 能级图与轨道面板接入新引擎：能级图全元素 / f 区 7 框 / 滚动定位 HOMO、轨道面板亚层列表读引擎 | 已收口，待用户打 tag `v0.6.0` |
| `v0.7.0` | D49 收尾后 | 阶段 E UI 重做：App Shell、检查器、周期表/能级图浮层、响应式与 HiDPI | 计划 |
| `web-v1.1.0` | 顺延（D50+，待排期） | Web / WebAssembly 网页版（独立 workflow，不进桌面发布线） | 顺延 |
| `v1.0.0` | 顺延（待定） | 最终收口 | 顺延 |

> 版本号怎么数（第二位 = 阶段、第三位 = 阶段内第几次发布、已发过的号不复用）见
> [generalplan.md](generalplan.md)「版本号规则」。发版前跑 `git tag --sort=-v:refname | head -5` 核对下一个未用号。
> 自 2026-12-19 起桌面 CI 只保留 Linux + Windows MSVC 两平台（`windows-mingw` job 已从 `build.yml` 移除）。

---

## 进度快照（每次阶段收口更新）

| 日期 | 节点 | 状态 / 证据 |
|---|---|---|
| 2026-12-19 | 阶段 A 完成 | `main` 提交 `f9222f8`，tag `v0.3.2`；`CMakeLists` 版本 `0.3.2`；`main.cpp` 246 行；`elements.json` 36 元素；`tests/` CTest 2 组 915 断言；glad include 恰好 3 行 |
| 2026-12-19 | 计划改为 v3.0（化学方向） | 按用户新方向重排 D28–D49 为 B/C/D/E 四阶段；Web、晶体迭代、分子编辑器顺延 D50+ |
| 2026-12-19 | 计划文档整理 | 弃用 `plan1/2/3.md`，拆为 `generalplan.md` / `dailyplan.md` / `milestone.md` / `backlog.md`；`build.yml` 移除 MinGW job |
| 2026-12-19 | 工作树冻结项 | 未提交：`README.md` 既有改动；Web 改动（`web/`、`web.yml`、`CMakeLists.txt` / `AGENTS.md` / `src/app/input.cpp` 的 Web 段落）。D28–D49 只 add 当天文件，禁止 `git add -A` |
| 2026-12-19 | devlog 分支拆分 | 每日日志/截图/`releasenote.md` 迁到 `devlog` 分支（`git subtree split` 保留 20 条历史）；四份计划文档留在 main 的 `devlog/`；`build.yml` release job 额外检出 `devlog` 分支读取发布说明（`devlog-src`）；打 tag 前先 `git push origin devlog` |
| 2026-12-19 | devlog 目录整理 | `devlog` 分支根目录只留 `README.md` + `principles/` + `screenshots/` + `releasenotes/`；删除全部「使用说明」与旧 README 建议版；wasm 原理收进 `principles/day27-wasm编译实现原理.md`；main 清理旧 `devlog/dayNN-*`；`build.yml` 改扫 `devlog-src/releasenotes/*.md` |
| 2026-12-19 | 阶段 B 完成（D28–D33） | `CMakeLists` 版本 `0.4.0`（后由用户打 tag `v0.4.0`，指向 `9e6a25f`）；`assets/data/elements.json` 为 schema v2（118 元素 + 20 例外）；`src/chemistry/` 五组文件；旧 `orbital/element.*` 与 4 个过渡命令已删除；`main.cpp` 246 行；`tests/` CTest 3 组（6427 + 48 + 27211 断言）；glad include 恰好 3 行；devlog 分支 `principles/day28-33-化学引擎.md` + `day33-旧模块切换与阶段B收口.md` |
| 2026-12-20 | 发版与文档同步约定 | 用户提交 README 重写（`9e6a25f`）并打 tag `v0.4.0`；约定后续开发每天同步修改并提交 `README.md`、main 的 `devlog/{milestone,dailyplan,generalplan}.md` 与 devlog 分支 `principles/releasenotes/README.md`；README 移出冻结清单（仅 Web 改动继续冻结） |
| 2026-12-20 | 阶段 C 完成（D34–D38） | `CMakeLists` 版本 `0.5.0`（待用户打 tag `v0.5.0`）；`ui/periodic_table_layout.h` 新布局函数；118 格周期表 + 元素详情；离子排布并入引擎（D36）；119 格中性缓存 + `--dump-cache-stats`（D37）；`main.cpp` 246 行；`tests/` CTest 3 组（6457 + 48 + 28170 断言）；30 条 `--dump*` 逐字节回归 + `--dump-cache-stats`；devlog 分支 `principles/day34-38-周期表补全.md` + `day38-阶段C收口.md` |
| 2026-12-25 | 阶段 D 进行中（D39） | `ui/energy_diagram.{h,cpp}`（72 / 676 行）改读 `chemistry::SubshellResult` / `OrbitalState`，删除 `splitElectrons` 与 `paired` / `single`；30 条回归逐字一致；`main.cpp` 246 行 |
| 2026-12-25 | 阶段 D 进行中（D40） | `ui/energy_diagram.{h,cpp}`（78 / 718 行）：按 `rank` 稳定排序、f 区 7 框（`kWidestL = 3`）、`BeginChild` 滚动 + 自动定位 HOMO；`--dump-levels U` 19 行对齐、Pd 5s 占位回到 4d 前；118 元素行序检查 0 违例；30 条回归逐字一致 |
| 2026-12-25 | 阶段 D 进行中（D41） | `ui/orbital_panel.{h,cpp}`（65 / 284 行）：亚层下拉读引擎 `subshells`（价层默认 + `All subshells`、`3d (6 e-)` 标签、切换回退、形状按 l 过滤、f 提示 `f shape not implemented yet`）；`(n,l)` 存 `ui::OrbitalState`；30 条回归与 D40 逐字一致 |
| 2026-12-25 | 阶段 D 完成（D42，`0.6.0`） | `CMakeLists` 版本 `0.6.0`；`docs/data-sources.md` 第 8 节；清理清单全部通过；118 元素 `--dump` / `--dump-levels` 遍历 0 失败；30 条回归与 D40 逐字一致 + `--dump-cache-stats` exit 0；`ctest` 3/3（6457 + 48 + 28170）；`main.cpp` 246 行；glad 3 行；ASCII 0；devlog 阶段总览 `principles/day39-42-能级图与轨道接入.md` + D42 收尾 |
| 计划中 | E | 收口日 D49，版本 `0.7.0` |
