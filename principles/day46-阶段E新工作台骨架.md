# 第 46 天 · 阶段 E 预览：Blender 式新工作台（W0 + W1）原理

## 为什么做阶段 E

v0.6.0 的界面是若干独立的 ImGui 浮动窗口（控制面板 / 周期表 / 能级图 / 2D 视图），屏幕一满就互相遮挡，
也没有「工作区 / 编辑器 / 布局」概念。阶段 E 把界面重做为 Blender 式单窗口工作台：
一个顶栏 + 可拆分的区域树 + 每区域一个编辑器。目标在阶段 E 收口时发布 `1.0.0`；
本预览线按 Q7 走 `0.8.0-alphaN`，先从 W0 原型 + W1 工作台骨架开始。

## 分层与所有权（关键设计）

- **布局纯逻辑** `app/layout.*`：`AreaTree` 是一棵二叉树，叶子是区域（带 `EditorType`），内部节点是分隔条（带 `axis` 与 `ratio`）。
  能力：`split`（左右/上下拆分）、`close`（折叠父节点）、`join`（v1 只允许兄弟叶子：目标叶子保留 id 与类型取代父节点，兄弟与父节点销毁）、
  `setRatio`（clamp 0.15–0.85）、`setEditorType`、`computeRects`（确定性布局，先保最小尺寸 160×120，再按比例分余量）、
  `hitTest`。不依赖 ImGui / GL，可无窗口单测（`layout` 组 401 checks）。
- **工作区模型** `ui/workspace_model.*`：`Atom / Periodic / Energy` 三工作区 + 预留 `Edit`；
  每个工作区有独立 `AreaTree`、`activeAreaId`（以树的 active 为唯一来源）、`instances: map<AreaId, EditorInstanceState>`；
  树操作后 `syncInstances()` 以「树为唯一事实来源」对账，保证实例键集合恒等于叶子集合；
  切工作区只改 `current_`（O(1)），各工作区状态原样保留；`OutputLog` 为会话级 500 行环形。
- **状态归属**：实例私有状态（页签 / 折叠 / 筛选 / 滚动等）放 `EditorInstanceState`，随叶子增删；
  会话共享状态（`g_atom` 当前元素 / 电荷 / 2D-3D 视角、`g_ui` 显示/光照/背景、`g_orbital` / `g_cloud` 等）仍在 `app_state.h`。
  切换编辑器不会丢共享选择（例如 Periodic 换成 View3D 再换回来，选中的元素仍在），这是「当前看什么只有一个来源」原则的延续。
- **编辑器注册表** `ui/editor_registry.*`：固定 10 类编辑器的静态元数据（名称、图标占位字符、可用性、是否允许多实例、`draw(rect, instance, env)` 签名）。
  `View3D` 不允许同工作区多实例（Q8），`Edit` 预留灰显；绘制实现由 `setEditorDrawFn()` 在宿主初始化时绑定（非插件注册）。
  `EditorDrawEnv` 是宿主每帧填的只读上下文：窗口尺寸、DPI 缩放 + `elements / engine / atom / cloudStats` 指针（从 app_state 与 render 取得，不新增全局）。
- **宿主** `ui/workspace_host.*`：状态自持在文件级 `HostState`（不写 `app_state.h`）；
  顶栏 28 px（工作区标签切换）、区域壳（每区域独立 `BeginChild`，View3D 子窗口背景透明露出帧缓冲里的 3D）、
  区域头菜单（Split / Join / Change Editor / Close，含单 View3D 策略：从 View3D 拆出固定 Properties，已有别的 View3D 时 Cannot change to View3D）、
  分隔条 4 px 命中带拖动（反推父 rect 与 ratio）、视口输入路由（中键环绕 / 滚轮缩放 / 左键拾取，按下起点必须在视口内，拖分隔条/菜单/Splash 时不响应），
  键盘用 `WantCaptureKeyboard=true` 压住冻结的 `input.cpp` 全局快捷键。
- **3D 视口**：`render::drawView(x,y,w,h,fbW,fbH,view,proj)` 保存/恢复 viewport、scissor、depthMask、blend、cull、depth；
  先清整窗 UI 底色再在 View3D 内容矩形里清屏并跑三阶段绘制；相机投影用视口宽高比（`camera::projection(aspect)`）；
  标签 `drawAtomLabelsInRect` 用同一视口矩形换算屏幕坐标并裁剪在视口内。
- **编辑器迁移**：Periodic / Energy 把窗口 wrapper 里的内容抽成 `draw*Editor(rect, instance, env)`（旧 wrapper 复用同一内容保持 legacy 等价）；
  Properties 把原控制面板拆成 12 个区块函数（Molecule / Selection / Display / AtomModel / Ionic / Orbital / Cloud / Animation / Lighting / Background / Legend / Keyboard）；
  Schematic2D 由 `atom_view_2d` 抽出 rect 内绘制；Library 新增（5 个示例，点击 `scene::loadMoleculeFile`）。
  一个踩坑：最初在各编辑器里 `PushClipRect(rect)` 防溢出，结果 ImGui 把被裁剪的 item 提前 cull、窗口内容高度不增长，
  子窗口无法滚动（Properties 下半截消失）；修正为依赖宿主每个区域的子窗口自身裁剪（标签的 `fg->PushClipRect` 保留）。
- **`main.cpp` 精简到 220 行**：默认新工作台；`--legacy-ui` 走 `ui::legacy_ui` 的旧面板调用；Web 冻结期维持旧界面；
  `renderFrame` 只保留时间/事件、ImGui 帧、宿主或旧面板、场景同步、相机、标签、Render、场景绘制、Swap。
  隐藏标志 `--legacy-ui` / `--w0-prototype` 都不出现在 `--help` 里。

## 阶段计划位置

- 阶段 E 进度：Batch 0 基线、W0 原型（T2-01..T2-05，用户 GO）、W1 工作台骨架（W1-01..W1-11，用户粗验通过）。
- 下一步 W2（8 任务）：视口 chrome / 交互补全、命令系统与 `:` 命令条 + Output、Properties 分页 + Outliner、Library/Output/Preferences + 文件流程统一、旧快捷键兼容别名、删除旧路径（需用户确认）、W2 验收。
- 之后 W3（6 任务）：主题 v2、图标集、开源 ASCII TTF 字体、帮助/快捷键表/状态栏、响应式与最小尺寸、文档测试与最终验收 → 阶段 E 目标 `1.0.0`。
