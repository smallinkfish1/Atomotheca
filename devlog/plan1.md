# Atomotheca 开发计划

> 版本：v1.0（**已停止维护执行细节，仅作架构 / 契约 / 数据格式 / 验证策略参考**）
> 日期：2026-12-12
> 状态：第 22 天起的执行顺序由 [`plan2.md`](plan2.md)（v2.1）取代。
> 本文件继续有效的只有第 3 节（架构分层）、第 4 节（接口契约草案）、
> 第 6 节（数据格式）、第 7 节（验证策略）、第 8 节（风险登记）。
> 适用范围：Day 15 之后的所有开发

**读之前先知道哪些条目已经过期**（2026-12-12 逐条复核）：

| 位置 | 原文 | 实况 |
|---|---|---|
| §1.1 | 「元素数据库（21 元素 + 离子）」 | 已扩到 **36 元素**（H–Kr，Day 16） |
| §1.1 | 「2D 能级图 / 周期表 / 轨道 / 点云：未开始」 | **全部可用**（Day 16–20） |
| §1.2 | 「`src/main.cpp` 约 1200 行」 | **368 行**（Day 21 拆分；拆分前实为 2200 行） |
| §1.3 | T1–T3 技术债 | T1 已还大半；T3「`main.cpp` 直接调 GL」已还清（`ui/`、`app/` 零 GL 调用） |
| §5 | M0.1–M0.4 四个迭代 | 已全部完成（M0.1/M0.2 由 Day 21 落地；M0.3 模式框架、M0.4 透明排序被并入后续阶段） |
| §10 | 版本号表（M0=v0.4.0 … v1.0.0） | 与 `plan2.md` §14 冲突，**以 plan2 为准** |
| §9 | 开放问题 Q1–Q6 待确认 | 已全部回答，见本文末尾「附：Q1–Q6 的落点」 |
| §1.3 T6 | 「Web/WASM 构建未验证」 | 已排期：`plan2.md` 阶段 F（D50–D56，tag `web-v1.1.0`）；此外从 D22 起每阶段收口日跑一次 wasm 编译。**网页版走独立 workflow，日常 Release 不带 wasm** |

里程碑编号请一律改用 `plan2.md` 的 `D` 编号；下面正文里的 `M` 编号只用于追溯历史。


---

## 0. 这份文档怎么用

1. **开工前**读第 3 节（架构）和 `plan2.md` 的 §1（基线实测值）。本文第 1 节的「现状」已被
   文首那张表标注为过期，不要再当基线用。
2. 每次只做一个小迭代。迭代完成后勾选，并在「实际偏差」里写一句真实情况——包括没做完的部分。
3. 第 9 节的开放问题**已有结论**（见文末 Q1–Q6 对照表），不需要再等。
4. 感觉某个迭代超出预估两倍，停下来重新拆，不要硬推。

---

## 1. 现状

### 1.1 已完成

| 能力 | 状态 | 备注 |
|---|---|---|
| 窗口 / GLAD / 渲染循环 | 完成 | OpenGL 3.3 Core |
| VBO / VAO / EBO / 着色器 | 完成 | |
| 轨道相机、缩放 | 完成 | |
| UV 球、圆柱网格 | 完成 | 绕序已修正 |
| 球棍 / 空间填充 | 完成 | |
| Blinn-Phong 双光源、CPK 配色 | 完成 | |
| .mol (V2000) / .pdb 解析 | 完成 | 无键表时按共价半径推断 |
| ImGui 控制面板 | 完成 | 英文标签，缺中文字形 |
| 射线拾取原子 | 完成 | |
| 拖拽 / 系统文件对话框 | 完成 | Win32 / zenity / osascript |
| 跨平台资源路径（三级回退） | 完成 | |
| Linux / MSVC / MinGW 三平台 CI | 完成 | MinGW 已改用 actions/checkout 拉依赖 |
| 元素数据库（21 元素 + 离子） | 完成 | Day 15 |
| 2D 能级图 / 周期表 / 轨道 / 点云 | **未开始** | 原 Day 16–20 计划，本文件重新编排进 M1 |

### 1.2 代码规模与结构

```
src/main.cpp     约 1200 行   ← 状态、回调、UI、渲染调度全在里面
src/orbital/     element.h / element.cpp（数据层，与 OpenGL 无关）
src/*.h          sphere / cylinder / molecule / molfile / picking / path_utils / file_dialog / shader
```

### 1.3 技术债（会在 M0 集中处理）

| 编号 | 问题 | 影响 |
|---|---|---|
| T1 | `main.cpp` 1200 行，职责混杂 | 再加三个模块就改不动了 |
| T2 | 没有渲染抽象层，`main.cpp` 直接调 OpenGL | 无法复用给晶胞 / 原子视图 |
| T3 | 透明物体未排序 | 第 18 天的轨道、晶胞半透明面都会出错 |
| T4 | `ElementDatabase::configurationForCharge` 按值返回 vector | 每帧调用会分配 |
| T5 | 没有「模式」概念，所有逻辑假设「看一个分子」 | 2D/3D、原子、晶胞、编辑无法共存 |
| T6 | Web/WASM 构建未验证 | 影响发布范围，不阻塞功能。**已排进计划：`plan2.md` 阶段 F（D50–D56，tag `web-v1.1.0`），且从 D22 起每阶段收口日跑一次 wasm 编译。网页版是可选构建目标，日常 Release 不附带 wasm** |

### 1.4 约束

- 单人开发，按「天」交付，每天产出可运行版本 + 说明文档
- C++17，不引入重型依赖（Qt / Vulkan / assimp 一律不用）
- 数据必须外置（JSON / 文件），不在代码里堆化学数据
- 业务层不得 `#include <glad/glad.h>`
- 渲染循环内禁止动态分配

---

## 2. 目标与非目标

### 2.1 四个目标

| 编号 | 目标 | 关键能力 |
|---|---|---|
| **G1** | 原子与离子结构可视化 | 核内质子/中子、能级电子、2D/3D 切换、加减电子成离子、离子化合物展示 |
| **G2** | 晶体结构可视化 | 晶胞、晶格、多晶胞扩展、常见离子晶体与原子晶体 |
| **G3** | 有机分子与自定义分子 | 现有查看能力 + 编辑：放原子、连键、删改、导出 |
| **G4** | Vim 风格 UI | 底部状态行、模式指示、快捷键提示、命令模式（深度已定：视觉 + 快捷键，不做模态编辑，见第 13 节 Q1） |

### 2.2 非目标（明确不做）

- 量子化学计算、分子轨道能级精确求解
- 分子动力学、构象搜索、能量最小化
- 蛋白质 / 大分子（>5000 原子）性能优化
- 多人在线协作、云端存储
- 移动端**原生 App**（Android 暂缓，架构留接口即可）。
  注意：**「网页版」不属于这条**，它是同一份 C++ 换运行时，已在 `plan2.md` 阶段 F（D50–D56）排期。
- 3D 打印导出（可作为远期彩蛋，不进计划）

### 2.3 成功标准

计划完成时，应能做到：

1. 打开程序，默认进入 Vim 风格界面，底部有状态行
2. 输入 `:element Fe` 跳到铁原子，2D/3D 切换，点击 `+`/`-` 看到 Fe²⁺ / Fe³⁺ 的电子层变化
3. 输入 `:crystal NaCl` 看到岩盐晶胞，可扩展到 2×2×2
4. 输入 `:edit` 进入编辑模式，放三个碳、连成环，导出 `.mol` 再用查看模式打开
5. 以上四个场景共用一个渲染器、一套相机、一份元素数据

---

## 3. 架构

### 3.1 分层

```
┌─────────────────────────────────────────────┐
│  app/     生命周期、模式调度、每帧上下文        │
├─────────────────────────────────────────────┤
│  ui/      ImGui 面板、2D 视图、Vim 状态行      │
├─────────────────────────────────────────────┤
│  scene/   把数据翻译成 DrawItem，不做 GL 调用  │
├─────────────────────────────────────────────┤
│  data/    分子、元素、晶体、编辑模型、解析器     │  ← 不碰 OpenGL
├─────────────────────────────────────────────┤
│  render/  Renderer / Mesh / Shader / Camera  │  ← 唯一碰 glad 的层
├─────────────────────────────────────────────┤
│  core/    数学、路径、日志、常量               │
└─────────────────────────────────────────────┘
```

依赖方向**只能向下**。`data/` 不认识 `render/`，`scene/` 认识两者但只做翻译。

### 3.2 目标目录

```
src/
├── main.cpp                  # 只剩：解析参数 → 创建 App → run()
├── core/
│   ├── constants.h           # 颜色、尺寸、阈值等命名常量
│   ├── math_utils.h          # 夹角、投影、插值
│   └── path_utils.h          # 从现有文件迁移
├── render/
│   ├── renderer.h/.cpp       # 着色器、状态、绘制入口
│   ├── mesh.h/.cpp           # VAO/VBO/EBO 的 RAII 封装
│   ├── mesh_factory.h/.cpp   # 把顶点数据变成 Mesh：球、圆柱、立方体、线框（sphere.h/cylinder.h 保留为纯顶点生成）
│   ├── camera.h/.cpp         # 从 main.cpp 抽出
│   └── shader.h              # 现有
├── scene/
│   ├── draw_item.h           # DrawItem、DrawLayer
│   ├── scene_builder.h/.cpp  # Molecule → DrawItem[]
│   ├── atom_scene.h/.cpp     # 原子模型 → DrawItem[]
│   └── crystal_scene.h/.cpp  # 晶胞 → DrawItem[]
├── data/
│   ├── molecule.h            # 现有
│   ├── molfile.h             # 现有
│   ├── element.h/.cpp        # 现有，扩展字段
│   ├── crystal.h/.cpp        # 新增：UnitCell、晶格
│   ├── crystal_loader.h/.cpp # 新增：JSON 读取
│   └── molecule_editor.h/.cpp# 新增：编辑模型 + 撤销栈
├── ui/
│   ├── control_panel.h/.cpp  # 现有面板迁出
│   ├── periodic_panel.h/.cpp # 周期表（原 Day 16）
│   ├── level_diagram.h/.cpp  # 能级图（原 Day 17）
│   ├── atom_view_2d.h/.cpp   # 原子 2D 视图
│   ├── status_bar.h/.cpp     # Vim 底部状态行
│   └── command_line.h/.cpp   # : 命令解析
├── orbital/
│   ├── orbital_mesh.h/.cpp   # s/p/d 轨道网格（原 Day 18–19）
│   └── electron_cloud.h/.cpp # 点云（原 Day 20）
└── app/
    ├── app.h/.cpp            # 窗口、主循环、输入分发
    ├── mode.h                # AppMode 枚举
    └── modes/
        ├── molecule_mode.h/.cpp
        ├── atom_mode.h/.cpp
        ├── crystal_mode.h/.cpp
        └── edit_mode.h/.cpp
```

### 3.3 数据流

```
数据层（Molecule / Element / UnitCell）
        ↓ 纯函数转换
场景层（std::vector<DrawItem>）
        ↓ 每帧提交
渲染层（Renderer::submit + flush）
        ↓
GPU
```

**规则**：场景层每帧重建 `DrawItem` 列表，但**只做变换计算，不分配网格**。所有网格在模式进入时构建一次，存 `MeshId`（见 4.2）。列表本身用成员 `std::vector` 加 `clear()` 复用容量，避免每帧 malloc。

### 3.4 模式调度

```cpp
enum class AppMode { Molecule, Atom, Crystal, Edit };
```

`App` 持有一个 `ModeContext`（相机、视口尺寸、输入快照、共享数据引用），每个模式实现：

```cpp
void onEnter(ModeContext&);
void onExit(ModeContext&);
void update(ModeContext&, float dt);
void buildScene(ModeContext&, std::vector<DrawItem>&);
void drawUI(ModeContext&);
```

**不做多态继承**。用 `switch (mode)` 分发到四个自由函数集合，等真的出现第五个模式且行为复杂再考虑接口化。这是刻意的：AGENTS.md 要求「优先组合」，四个模式用 switch 更直白。

### 3.5 渲染抽象

`Renderer` 只做四件事：

1. 管理着色器程序（球、圆柱、线、点云各一套）
2. 设置全局状态（深度、混合、剔除）
3. 接收 `DrawItem` 列表，按 `DrawLayer` 分两批：不透明 → 透明
4. 透明批次按相机距离从远到近排序

`Mesh` 封装 VAO/VBO/EBO 的创建与销毁，禁止拷贝，允许移动。

**业务层永远拿不到 GLuint**。

---

## 4. 接口契约（草案，待第 9 节确认后冻结）

> 以下签名是计划期的设计意图，**不是已实现的 API**。写代码前如发现不合理，先改本文档。

### 4.1 数据层

```cpp
// data/element.h —— 在现有结构上扩展
struct Element {
    int      atomicNumber;
    std::string symbol, name, nameZh;
    double   atomicMass;
    int      period, group;
    std::string block;              // "s" / "p" / "d" / "f"
    std::string category;           // 现有
    int      neutronCount;          // 新增：最常见同位素的中子数
    double   ionicRadiusPm;         // 新增：常见离子半径（pm）
    std::vector<Subshell> subshells;
    std::vector<Ion>      ions;
    ElementStyle          style;
};
```

```cpp
// data/atom_instance.h —— 新增，描述「一个具体的原子/离子」
struct AtomState {
    int elementZ = 8;
    int charge   = 0;               // 电子数 = Z - charge
    int electronCount() const { return elementZ - charge; }
};
```

```cpp
// data/crystal.h —— 新增
struct LatticeSite {
    int         elementZ;
    glm::vec3   fractional;         // 0..1，晶胞内分数坐标
    int         charge = 0;
};

struct UnitCell {
    glm::vec3 a, b, c;              // 三条晶格矢量（Å）
    std::vector<LatticeSite> sites;
    std::string name;               // "NaCl" / "Diamond"
};

struct Crystal {
    UnitCell cell;
    glm::ivec3 repeat{1, 1, 1};     // 沿 a/b/c 重复次数
};
```

```cpp
// data/molecule_editor.h —— 新增
class MoleculeEditor {
public:
    int  addAtom(int elementZ, glm::vec3 pos);       // 返回原子 id
    bool removeAtom(int id);
    int  addBond(int idA, int idB, int order);       // 返回键 id
    bool removeBond(int id);
    bool moveAtom(int id, glm::vec3 pos);

    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

    const Molecule& molecule() const;
    bool exportMol(const std::string& path, std::string* error) const;

private:
    struct Command;                   // 命令模式，见 M3.4
    std::vector<std::unique_ptr<Command>> undoStack_, redoStack_;
};
```

### 4.2 渲染层

```cpp
// render/mesh.h
class Mesh {
public:
    Mesh() = default;
    ~Mesh();
    Mesh(Mesh&&) noexcept;
    Mesh& operator=(Mesh&&) noexcept;
    Mesh(const Mesh&) = delete;

    static Mesh create(const std::vector<Vertex>&, const std::vector<uint32_t>&);
    void destroy();
    bool valid() const;
    uint32_t indexCount() const;
private:
    uint32_t vao_ = 0, vbo_ = 0, ebo_ = 0, indexCount_ = 0;
};
```

```cpp
// scene/draw_item.h
enum class DrawLayer { Opaque, Transparent };

using MeshId = uint32_t;            // 0 表示无效；由 MeshCache 分配
constexpr MeshId kInvalidMesh = 0;

struct DrawItem {
    MeshId      mesh = kInvalidMesh;  // 句柄，不是指针：避免场景层持有会失效的地址
    glm::mat4   model;
    glm::vec4   color;
    float       alpha = 1.0f;
    DrawLayer   layer = DrawLayer::Opaque;
    float       sortKey = 0.0f;       // 透明层用：到相机的距离
};
```

```cpp
// render/mesh_cache.h
// 网格只在模式进入时创建一次，之后每帧只传句柄。
// 场景构建函数每帧被调用，所以不能在这里 new Mesh。
class MeshCache {
public:
    MeshId add(Mesh&& mesh);          // 返回稳定句柄，内部按 vector 追加
    const Mesh* get(MeshId id) const; // 无效 id 返回 nullptr
    void clear();                     // 切换模式时整体释放
};
```

```cpp
// render/renderer.h
class Renderer {
public:
    bool init(std::string* error);
    void beginFrame(int fbWidth, int fbHeight);
    void submit(const Camera&, const std::vector<DrawItem>&);
    void endFrame();
};
```

### 4.3 场景层

```cpp
// scene/atom_scene.h
struct AtomSceneInput {
    AtomState state;
    const Element* element;
    int   showMode;      // 0=核+电子层, 1=轨道, 2=电子云
    float electronScale;
};

void buildAtomScene(const AtomSceneInput&, const MeshCache&,
                    std::vector<DrawItem>& out);
```

### 4.4 UI 层

```cpp
// ui/status_bar.h —— Vim 风格底部栏
struct StatusInfo {
    AppMode     mode;
    std::string filename;       // "[No Name]" 表示未保存
    std::string fileType;       // "mol" / "pdb" / "crystal"
    int         atomCount;
    int         chargeSum;
    std::string hint;           // 右侧提示，如 "h/j/k/l 旋转"
};

void drawStatusBar(const StatusInfo&);          // 高度固定 1 行
void drawCommandLine(const std::string& buffer, bool active);
```

---

## 5. 里程碑

> 每个迭代 = 一次交付，对应你原来「一天」的节奏。
> 「验收」必须是可执行或可观察的，不能写「看起来正常」。

### M0：地基（4 个迭代）

> 目的：在加功能之前，让代码撑得住。**这一步不加任何用户可见功能**，但后面所有迭代都依赖它。

#### M0.1 拆分 main.cpp
- **涉及**：`main.cpp` → `app/app.*` + `ui/control_panel.*` + `render/camera.*`
- **做法**：纯搬迁，不改逻辑。每搬一块编译一次、跑一次，对比截图。
- **验收**：`main.cpp` 少于 80 行；程序行为与拆分前逐像素一致；三个平台 CI 绿。
- **预估**：1 天

#### M0.2 渲染抽象（Renderer + Mesh）
- **涉及**：`render/renderer.*`、`render/mesh.*`、`render/mesh_factory.*`
- **做法**：把 `main.cpp` 里的 VAO/VBO 操作收进 `Mesh`，把绘制循环收进 `Renderer::submit`。
- **验收**：`grep -r "glGenVertexArrays" src/` 只在 `render/` 下出现；分子渲染结果不变。
- **预估**：1 天

#### M0.3 模式框架
- **涉及**：`app/mode.h`、`app/modes/*`
- **做法**：先建 `MoleculeMode` 一个模式，跑通 `onEnter/update/buildScene/drawUI` 四段，其他模式留空壳。
- **验收**：按 `M` 键在空模式间切换，状态栏显示当前模式名；切回分子模式画面正常。
- **预估**：0.5 天

#### M0.4 透明渲染排序
- **涉及**：`render/renderer.cpp`
- **做法**：不透明批次先画；透明批次按 `sortKey` 从远到近，画时 `glDepthMask(GL_FALSE)`，画完恢复。
- **验收**：造一个测试场景（两个半透明球前后重叠），关掉排序能明显看出错误，打开后正确。
- **预估**：0.5 天

**M0 完成定义**：四个迭代全绿，CI 三平台通过，`main.cpp` < 80 行，仍能正常打开 ethanol.mol。

---

### M1：原子与离子（10 个迭代）

> 对应 G1，同时吸收原 Day 16–20。顺序按「数据 → 2D → 3D → 交互 → 组合」排，保证每个迭代都能看到东西。

#### M1.1 元素数据扩展
- **数据**：`elements.json` 增加 `neutronCount`、`ionicRadiusPm`、`isotopes`（可选）、`commonIons`（带显示用中文名）
- **代码**：`Element` 结构同步扩展；校验规则增加「中子数 ≥ 0」「离子电荷绝对值 ≤ 8」
- **验收**：`--dump Fe` 输出中子数 30、Fe²⁺/Fe³⁺ 半径；故意写错中子数为负，程序拒绝加载并报行号。
- **预估**：0.5 天

#### M1.2 周期表面板（原 Day 16）
- **涉及**：`ui/periodic_panel.*`
- **做法**：18 列 × 7 行网格；`period/group` 定位；镧系锕系留两行占位；点击回调 `onElementSelected(Z)`。
- **验收**：点击 O，右侧信息区显示名称、电子排布式、离子按钮；窗口缩到 800×600 时网格不重叠。
- **预估**：1 天

#### M1.3 2D 原子视图（玻尔模型）
- **涉及**：`ui/atom_view_2d.*`
- **做法**：`ImDrawList` 画中心核（Z 个质子小球紧凑排布）、同心圆壳层、电子点；壳层半径按 `n` 递增。
- **验收**：O 显示 2 层（2, 6）；Fe 显示 4 层（2, 8, 14, 2）；缩放到 200×200 仍能分辨层数。
- **预估**：1 天

#### M1.4 2D 能级图（原 Day 17）
- **涉及**：`ui/level_diagram.*`
- **做法**：按 `aufbauOrder()` 排布；每个轨道画方框，电子画 ↑ / ↓ 箭头，洪特规则先单占后配对；4s 画在 3d 下方。
- **验收**：Fe 的图里 4s 在 3d 下方；3d 显示 5 个单电子 + 1 对；与教科书对照无差异。
- **预估**：1 天

#### M1.5 3D 原子核 + 电子层
- **涉及**：`scene/atom_scene.*`、`render/mesh_factory.*`（新增球体实例化）
- **做法**：质子（红）/ 中子（灰）按球堆积排列，用 instancing 一次画完；电子层用半透明球壳 + 电子小球。
- **验收**：Fe 核 56 个球，帧率不低于 60；关掉 instancing 后帧率明显下降（证明真的用了 instancing）。
- **预估**：1.5 天

#### M1.6 s / p 轨道（原 Day 18）
- **涉及**：`orbital/orbital_mesh.*`、`scene/atom_scene.*`
- **做法**：s 用球体；p 用两个椭球沿轴拼接，`p_x/p_y/p_z` 分别红/绿/蓝；材质半透明，走 M0.4 的透明批次。
- **验收**：切到轨道模式后 s 是球形、p 是哑铃形；旋转时不会看到"背面先画"的错乱。
- **预估**：1.5 天

#### M1.7 d 轨道与球谐函数（原 Day 19）
- **涉及**：`orbital/orbital_mesh.*`
- **做法**：用球谐函数参数方程生成 `d_xy`、`d_yz`、`d_xz`、`d_z²`；顶点按 `|Y|` 缩放半径，颜色按符号分正负两层。
- **验收**：`d_z²` 呈双锥 + 环状；`d_xy` 四叶沿 45° 方向；切换 5 种 d 轨道不崩。
- **预估**：1.5 天

#### M1.8 电子云点云（原 Day 20）
- **涉及**：`orbital/electron_cloud.*`、`render/renderer.*`（新增点元绘制）
- **做法**：按概率密度撒点，中心密边缘疏；`glPointSize` + 软边圆点；点数可调（1 万 / 5 万 / 20 万）。
- **验收**：20 万点时 1080p ≥ 60 fps；调低点数后能明显看出"稀疏"而不是"变暗"。
- **预估**：1 天

#### M1.9 离子编辑
- **涉及**：`app/modes/atom_mode.*`、`ui/status_bar.*`
- **做法**：`+` / `-` 键改变 `AtomState.charge`，重新计算排布，重建场景；状态栏显示电荷与电子数。
- **验收**：Fe 按 `+` 三次依次显示 Fe⁺ / Fe²⁺ / Fe³⁺，电子层从 4 层变 3 层；按 `-` 加到 Fe⁸⁺ 时给出警告而不是崩溃。
- **预估**：0.5 天

#### M1.10 离子化合物展示
- **涉及**：`data/crystal.*`（先借用）、`scene/crystal_scene.*`
- **做法**：内置 NaCl 离子对 + 2×2×2 小晶格；阳离子/阴离子用不同颜色与半径。
- **验收**：`:compound NaCl` 显示 8 个 Na⁺ 与 8 个 Cl⁻，离子半径比例正确（Na⁺ 102pm / Cl⁻ 181pm）。
- **备注**：这一步只做"能看"，完整的晶胞体系在 M2。
- **预估**：1 天

**M1 完成定义**：能用周期表选元素 → 看 2D/3D → 切换电子层/轨道/点云 → 加减电子 → 看到离子化合物；`--dump` 与 UI 数据一致。

---

### M2：晶体（6 个迭代）

#### M2.1 晶胞数据格式与加载
- **数据**：`assets/data/crystals/nacl.json` 等，字段 `name / lattice{a,b,c} / sites[{element,frac,charge}]`
- **代码**：`data/crystal_loader.*`
- **验收**：加载失败时报「第 N 个 site 的 fraction 超出 0..1」；合法文件加载后 `sites.size()` 正确。
- **预估**：0.5 天

#### M2.2 晶胞线框
- **涉及**：`scene/crystal_scene.*`
- **做法**：画 8 顶点 + 12 条棱 + 三个轴（a 红 / b 绿 / c 蓝）
- **验收**：旋转时棱线不闪烁（深度测试正确）；轴颜色与右手系一致。
- **预估**：0.5 天

#### M2.3 晶胞内原子与周期边界
- **做法**：分数坐标 × 晶格矩阵 → 笛卡尔坐标；显示跨越边界的原子（相邻晶胞的镜像），用低透明度区分。
- **验收**：NaCl 中每个 Na 周围 6 个 Cl，距离相等；边界原子不重复绘制。
- **预估**：1 天

#### M2.4 多晶胞扩展
- **做法**：`repeat` 三维循环，生成 n³ 个晶胞；相同元素用 instancing。
- **验收**：3×3×3 NaCl 共 216 个位点，帧率 ≥ 60。
- **预估**：0.5 天

#### M2.5 内置晶体库
- **数据**：NaCl（岩盐）、CsCl、金刚石、石墨（层状）、干冰（分子晶体）
- **验收**：`:crystal` 列表可切换；每种都能在 3×3×3 下正常显示。
- **预估**：1 天

#### M2.6 跨晶胞成键（可选，不计入 M2 完成定义）
- **做法**：对距离小于阈值且跨越边界的原子补键。
- **验收**：金刚石里每个碳 4 根键，边界处不断裂。
- **备注**：技术难度最高，允许推迟到 M5.1 之后单独做。
- **预估**：1 天

**M2 完成定义**：`:crystal <name>` 能加载 5 种晶体，3×3×3 下流畅，边界原子处理正确。

---

### M3：分子编辑（6 个迭代）

#### M3.1 编辑模式与放置
- **做法**：空格键在相机平面上放置当前元素原子；位置吸附到 0.1 Å 网格；`[` `]` 切换元素。
- **验收**：连续放 4 个碳，坐标均为 0.1 的整数倍；状态栏显示当前元素与原子数。
- **预估**：1 天

#### M3.2 选择 / 删除 / 移动
- **做法**：复用现有射线拾取；`x` 删除选中；拖拽移动。
- **验收**：删除后原子数减 1，undo 能恢复。
- **预估**：1 天

#### M3.3 建键 / 删键 / 键级
- **做法**：选中两个原子按 `b` 建单键；再按 `b` 循环 1→2→3→1；`B` 删键。
- **验收**：建键后键长显示正确；1.5 Å 内不允许建重复键。
- **预估**：1 天

#### M3.4 撤销 / 重做
- **做法**：命令模式，每个操作一个 `Command` 子类，`undo()` 反向执行。
- **验收**：连续 20 次操作后连续撤销 20 次，状态与初始完全一致（比较原子数与坐标哈希）。
- **预估**：1 天

#### M3.5 导出 .mol
- **做法**：V2000 格式，原子块 + 键块 + 结尾 `M  END`。
- **验收**：导出的文件能被本程序重新打开，原子数与键数一致；能被 Avogadro 打开（可选）。
- **预估**：0.5 天

#### M3.6 编辑辅助
- **做法**：键角/键长实时显示；原子过近时高亮警告；网格地面。
- **验收**：两个原子距离 < 0.5 Å 时变红并提示。
- **预估**：1 天

**M3 完成定义**：能徒手搭出苯环并导出，重开无差异。

---

### M4：Vim 风格 UI（4 个迭代）

> ⚠️ 这一块的深度取决于第 9 节问题 1。以下按「视觉 + 基础命令」规划，不含完整的模态编辑。

#### M4.1 视觉层
- **做法**：优先使用系统等宽字体（`fc-match monospace` 能拿到的那个），找不到再回退 ImGui 默认字体；不打包字体文件。
- **验收**：1280×720 与 800×600 下状态栏都不换行；字体缺字时回退不崩。
- **预估**：1 天

#### M4.2 键位映射
- **做法**：`h/j/k/l` 旋转，`+/-` 缩放，`g/G` 切换元素，`:` 进入命令模式，`Esc` 回普通模式。
- **注意**：ImGui 输入框获得焦点时必须**不拦截**按键，否则打不了字。
- **验收**：焦点在输入框时输入 `h` 不会旋转相机；不在输入框时 `h` 才旋转。
- **预估**：1 天

#### M4.3 命令模式
- **命令集**：`:open <path>` `:element <sym>` `:crystal <name>` `:mode <molecule|atom|crystal|edit>` `:q` `:help`
- **实现**：命令解析与执行分离，未知命令给出提示而非静默。
- **验收**：输入 `:element fe`（小写）也能跳转；输入 `:foo` 提示「未知命令: foo」。
- **预估**：1 天

#### M4.4 帮助浮层与快捷键提示
- **做法**：`?` 或 `:help` 打开半透明浮层，列出当前模式可用键位。
- **验收**：每个模式都有自己的键位表；浮层不遮挡状态栏。
- **预估**：0.5 天

**M4 完成定义**：不看文档也能靠状态栏和 `:help` 完成「切元素 → 看 2D → 切 3D → 加电子」全流程。

---

### M5：收尾（3 个迭代）

#### M5.1 性能与实例化
- **做法**：原子/电子/晶胞位点统一走 instancing；`DrawItem` 按 mesh 分组。
- **验收**：3×3×3 NaCl（216 位点）+ 轨道 + 点云同屏，1080p 下 ≥ 60 fps。
- **预估**：1 天

#### M5.2 文档与示例
- **做法**：README 重写功能清单；`docs/` 放每个模式的截图；补充 `plan.md` 的实际偏差。
- **验收**：新用户按 README 能在 10 分钟内跑起来并打开一个晶体。
- **预估**：1 天

#### M5.3 发布与 WASM 验证
- **做法**：打 tag，确认三平台产物；本地验证 Emscripten 构建。
- **验收**：Releases 三个包都能在干净机器上运行。
- **预估**：0.5 天
- **v2.1 变更**：WASM 从「发布时顺手验证一下」升级成独立阶段 —— 打包发布留在 D49（`v1.0.0`），
  网页版单列 D50–D56，见 `plan2.md` §17。只靠发布日验一次，等于把 28 天的 Web 差异
  全压到最后一天，必然超期。
- **2026-12-12 晚补充**：网页版 tag 用 `web-v1.1.0`，走**独立 workflow `web.yml`**，
  与桌面发布线（`build.yml`，`v*`）互不干扰。**日常 Release 不附带任何 wasm 文件**，
  网页版只在「一个大功能做完、用户决定发」时单独发。详见 `plan2.md` §0.1 表 2 与 §14.1。

---

## 6. 数据格式规划

### 6.1 `elements.json` 扩展

```json
{
  "symbol": "Fe",
  "atomicNumber": 26,
  "neutronCount": 30,
  "atomicMass": 55.845,
  "period": 4,
  "group": 8,
  "block": "d",
  "category": "过渡金属",
  "ionicRadiusPm": 78,
  "electronConfiguration": "1s² 2s² 2p⁶ 3s² 3p⁶ 3d⁶ 4s²",
  "subshells": [ ... ],
  "ions": [
    { "charge": 2, "label": "Fe²⁺", "radiusPm": 78 },
    { "charge": 3, "label": "Fe³⁺", "radiusPm": 65 }
  ]
}
```

**规则**：`ions` 只存电荷与半径，排布仍然现算，不重复存。

### 6.2 晶体文件

```json
{
  "name": "NaCl",
  "displayName": "氯化钠（岩盐）",
  "lattice": {
    "a": [5.64, 0, 0],
    "b": [0, 5.64, 0],
    "c": [0, 0, 5.64]
  },
  "sites": [
    { "element": "Na", "frac": [0, 0, 0],    "charge": 1 },
    { "element": "Cl", "frac": [0.5, 0, 0],  "charge": -1 },
    { "element": "Cl", "frac": [0, 0.5, 0],  "charge": -1 },
    { "element": "Cl", "frac": [0, 0, 0.5],  "charge": -1 },
    { "element": "Cl", "frac": [0.5, 0.5, 0], "charge": -1 },
    { "element": "Cl", "frac": [0.5, 0, 0.5], "charge": -1 },
    { "element": "Cl", "frac": [0, 0.5, 0.5], "charge": -1 },
    { "element": "Cl", "frac": [0.5, 0.5, 0.5], "charge": -1 }
  ]
}
```

### 6.3 自定义分子

沿用 `.mol` V2000 作为唯一交换格式，不发明新格式。好处是能和 Avogadro、PyMOL、PubChem 互通。

---

## 7. 验证与测试策略

### 7.1 三层验证

| 层 | 手段 | 触发时机 |
|---|---|---|
| 数据层 | 不依赖 OpenGL 的独立测试程序 + 断言 | 改 element / crystal / molfile / editor |
| 场景层 | 纯函数输入输出比对（DrawItem 数量、包围盒） | 改 scene builder |
| 渲染层 | 固定相机截图，人工并排比对 | 改渲染状态、着色器、混合 |

### 7.2 数据层的无窗口测试

`data/` 不包含 `<glad/glad.h>`，所以可以单独编译成一个小程序，连窗口都不需要。沿用之前验证 molfile 的做法：

```
tests/
├── test_element.cpp
├── test_crystal.cpp
├── test_editor.cpp
└── CMakeLists.txt      # 只链接 data/，不链接 glad / glfw / imgui
```

用 CTest 挂上去，失败返回非 0：

```cmake
enable_testing()
add_executable(test_element tests/test_element.cpp src/data/element.cpp)
target_include_directories(test_element PRIVATE src external/json)
add_test(NAME element COMMAND test_element)
```

必须覆盖的断言：

| 用例 | 期望 |
|---|---|
| `Σ subshell.electrons == atomicNumber`（遍历全部元素） | 全部成立 |
| `configurationForCharge(Fe, +2)` | 电子数 24，3d 6 个 |
| `configurationForCharge(Fe, +8)` | 返回错误而不是负数电子 |
| NaCl 晶胞位点数 | 8；最近 Na–Cl 距离 = a/2 |
| 编辑 20 步 → 撤销 20 步 | 原子数、坐标哈希与初始一致 |
| 导出 .mol 再解析 | 原子数、键数一致 |

### 7.3 渲染层的截图对比

固定三件事：相机位置、窗口尺寸、背景色。截图存 `tests/golden/`，修改渲染后并排看。

**不做像素级自动 diff**——浮点误差和驱动差异会制造大量假阳性，维护成本高于收益。人工比对 + 明确的「应该看到什么」就够。

### 7.4 修 bug 的固定流程

1. 先写最小复现场景（能写成测试的就写成测试）
2. 确认它在当前代码上**确实失败**
3. 改代码
4. 确认它通过
5. 跑一遍其他用例，确认没回归

跳过第 2 步，就会出现「以为是这个原因，改完看起来好了，其实只是换了种坏法」。

### 7.5 明确不做的验证

- GPU 单元测试：跨驱动不可靠
- UI 自动化点击：ImGui 没有稳定的测试接口
- 覆盖率数字：对图形项目意义有限

---

## 8. 风险登记

| 编号 | 风险 | 影响 | 缓解 |
|---|---|---|---|
| R1 | 晶胞周期性边界与键推断冲突 | 边界键断裂或重复 | M2.3 先只画原子不画边界键，M2.6 单独处理 |
| R2 | ImGui 输入焦点与 Vim 键位冲突 | 命令输入框里按键触发旋转 | M4.2 先判断 `io.WantCaptureKeyboard`，作为硬性验收项 |
| R3 | 过渡金属排布例外（Cr、Cu、Ag、Au） | 现算会得到错误排布 | 数据里直接存 `subshells`，不依赖算法；算法只用于离子 |
| R4 | 电子数变为负数 | 崩溃或显示异常 | M1.6 明确下限：`charge <= Z`，超出给警告 |
| R5 | 透明排序与深度写入互相干扰 | 轨道/晶胞面穿透 | M0.4 先解决通用管线，M1.5 复用 |
| R6 | 中文字形缺失 | UI 显示方块 | 所有面板文案先英文；中文名只在数据里存，暂不渲染 |
| R7 | 一次改太多导致回退困难 | 无法定位问题 | 每个迭代独立 commit，验收不过就回退到上一个 tag |
| R8 | 轨道与电子层两套视觉语言冲突 | 用户困惑 | 明确模式：`showMode` 三选一，不同时显示 |

---

## 9. 开放问题（需要你先决定）

| 编号 | 问题 | 选项 | 我的建议 |
|---|---|---|---|
| Q1 | Vim UI 做到什么程度 | A. 只做视觉（配色+状态栏）<br>B. 视觉+快捷键<br>C. 完整模态（Normal/Insert/Visual） | **B**。C 会与 ImGui 输入框反复冲突，收益低 |
| Q2 | 晶胞是否支持 CIF | A. 只支持自定义 JSON<br>B. 支持 CIF 子集 | **A**。CIF 规范庞大，先覆盖 5 种内置晶体 |
| Q3 | 自定义分子是否要保存工程文件 | A. 只导出 .mol<br>B. 额外存 `.atomotheca` 工程（含相机、模式） | **A**。V2000 已足够，避免发明格式 |
| Q4 | 2D 视图放在同一窗口还是分屏 | A. 同窗口切换<br>B. 左右分屏同时显示 | **A**。分屏会让相机与布局逻辑翻倍 |
| Q5 | 是否需要中文 UI | A. 暂时全英文<br>B. 加载中文字体（体积 +8MB） | **A**，等 M5 再评估 |
| Q6 | 原子核是否要区分同位素 | A. 只按最常见中子数<br>B. 支持切换同位素 | **A**，B 作为远期 |

**Q1–Q6 已全部按「我的建议」栏结论定案**（2026-12-12），逐条落点见文末第 13 节。
因此第 4 节的接口契约可以视为冻结；但因为 `plan2.md` §12 已给出增量版本
（改了 `AtomState` 字段、新增 `electronsByShell()`、取消 `MeshCache` 的多态设想），
写代码时以 `plan2.md` §12 为准，本节只作为「为什么这么设计」的溯源。
本文件不再升 v1.1 —— 执行细节已移交 plan2，改这里只会产生两个版本的同一件事。

---

## 10. 版本与交付节奏

| 里程碑 | 迭代数 | 预估 | 版本号 |
|---|---|---|---|
| M0 地基 | 4 | 3 天 | v0.4.0（内部，不发版） |
| M1 原子与离子 | 10 | 10.5 天 | v0.5.0 |
| M2 晶体 | 6 | 4.5 天 | v0.6.0 |
| M3 分子编辑 | 6 | 5.5 天 | v0.7.0 |
| M4 Vim UI | 4 | 3.5 天 | v0.8.0 |
| M5 收尾 | 3 | 2.5 天 | v1.0.0 |

总计 **33 个迭代（含 M2.6 一个可选项），约 29.5 个工作日**。按每天 1–2 小时投入，实际约 7–9 周。

**交付规则**（延续既有约定）：

- 每个迭代一个 commit，附 `使用说明-<迭代>.md`
- 每个里程碑结束打一个 tag 并发布 Release
- 每次改动文档包含「改动内容」与「Git commit 建议」
- 不通过验收不进下一个迭代

---

## 11. 附：原 21 天计划映射

| 原计划 | 去向 |
|---|---|
| Day 16 周期表面板 | M1.2 |
| Day 17 2D 能级图 | M1.4 |
| Day 18 s/p 轨道 | M1.6 |
| Day 19 d 轨道 + 球谐 | M1.7 |
| Day 20 电子云点云 | M1.8 |

> 说明：原计划把「电子层」和「轨道」混在一起，但实际上它们是两种不同的视觉语言。本计划拆开：先做玻尔式壳层（M1.5，简单、直观、2D/3D 通用），再做真实轨道形状（M1.6–M1.8，复杂、需要球谐）。这样 M1.3 就能看到成果，不会卡在数学上。

---

## 12. 与 AGENTS.md 的对应关系

| AGENTS.md 要求 | 本计划的落实 |
|---|---|
| 先确认架构、接口契约 | 第 3 节架构 + 第 4 节契约；Q1–Q6 已定案（第 13 节），接口按 `plan2.md` §12 的增量版执行 |
| 一次只做一个小而可验证的改动 | 33 个迭代，每个都有可观察的验收 |
| 只改与任务相关的代码 | 每个迭代列明「涉及文件」，不允许顺手重构 |
| 不引入依赖 | 第 2.2 节非目标；数据格式复用 .mol / JSON |
| 发现坏味道就小步重构 | M0 集中处理 T1–T5，之后不再大改 |
| 不虚构 API | 第 4 节明确标注「草案」 |
| 交付前自检 | 每个迭代的「验收」+ 里程碑 DoD |
| 未运行不得声称通过 | 验收条件均要求可执行或可截图 |

---

## 13. 附：开放问题 Q1–Q6 的落点（2026-12-12 补）

§9 的六个问题在讨论 `plan2.md` 时已经按建议方案定了下来，这里补一张追溯表，
免得以后有人翻到 §9 以为还悬着。括号里是 plan1 的原建议。

| 编号 | 结论 | 在 `plan2.md` 里的落点 |
|---|---|---|
| Q1 Vim UI 深度 | **B：视觉 + 快捷键**（同建议） | 阶段 D（D41–D45）。做等宽字体、深色主题、底部状态栏、键位表、`:命令`、`?` 帮助；**不做** Normal/Insert/Visual 模态 |
| Q2 晶胞是否支持 CIF | **A：只支持自定义 JSON**（同建议） | D28 加载器只读自有 JSON，且只支持立方 / 正交；CIF 明确不做 |
| Q3 是否要工程文件 | **A：只导出 .mol**（同建议） | D38 只写 V2000，不发明 `.atomotheca` 格式 |
| Q4 2D 是切换还是分屏 | **A：同窗口切换**（同建议） | D23 的 `ViewMode { Atom2D, Atom3D }` 是单值枚举，不存在分屏布局 |
| Q5 是否要中文 UI | **A：暂时全英文**（同建议） | 各面板文案仍为英文；`nameZh` / `commonIons[].nameZh` 只存数据、不渲染（缺中文字形） |
| Q6 是否区分同位素 | **A：只按最常见中子数**（同建议） | D22 的 `neutronCount` 是单值（= 质量数 − Z），不做切换；B 仍是远期 |

由此，plan1 §4 的接口契约可以视为**事实冻结**，但仍以 `plan2.md` §12 的增量版本为准
（后者改了 `AtomState` 字段、加了 `electronsByShell()`，并去掉了 `MeshCache` 的多态设想）。

