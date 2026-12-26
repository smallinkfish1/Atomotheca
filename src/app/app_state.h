// src/app/app_state.h
// 第 21 天：全局状态的唯一存放处。
//
// 以前这些东西散在 main.cpp 的前 300 行里。拆成多文件之后，只要各层
// 都 include 这个头，名字还是 g_app / g_ui / g_cameraPos，调用点不用改一行。
//
// 为什么用 `inline` 变量（C++17）：头文件里定义变量，链接时会合成**唯一**一份，
// 既不用写 `extern` + 另建一个 .cpp，也不会每个翻译单元各有一份。
//
// 为什么状态必须是全局的：Web（Emscripten）用 emscripten_set_main_loop 驱动，
// main 的栈帧会被回收，任何跨帧数据都不能是 main 的局部变量。

#pragma once

#include "app/atom_state.h"
#include "app/excitation.h"
#include "app/ionic_state.h"
#include "app/mode.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "chemistry/transition.h"
#include "data/crystal_loader.h"
#include "molecule.h"
#include "orbital/cloud.h"
#include "orbital/shape.h"
#include "ui/cloud_panel.h"
#include "ui/command_line.h"
#include "ui/energy_diagram.h"
#include "ui/molecules_panel.h"
#include "ui/orbital_panel.h"
#include "ui/periodic_table.h"

#include <glm/glm.hpp>

#include <string>
#include <utility>
#include <vector>

// 只需要指针，不需要 GLFW 的完整定义 —— 这样这个头不会把 OpenGL 拖进来。
struct GLFWwindow;

// ==================== 窗口与相机常量 ====================
constexpr unsigned int SCR_WIDTH  = 1100;
constexpr unsigned int SCR_HEIGHT = 700;
constexpr float        FOV_DEG    = 45.0f;

// ==================== UI 可调状态 ====================
struct UiState
{
    int   renderMode = 0;          // 0 = 球棍, 1 = 空间填充
    float ballScale  = 1.0f;
    float vdwScale   = 0.98f;

    bool  autoRotate  = false;
    float rotateSpeed = 0.6f;

    float ambientStrength  = 0.35f;
    float specularStrength = 0.55f;
    float shininess        = 64.0f;
    float fillStrength     = 1.0f;

    // 阶段 E（D43）：底色改为主题深色 #0D1118（Vim UI 计划 §3.1）；
    // 渲染层仍清成纯色（渐变留给后续，不改 renderer）。
    float bgColor[3] = { 13.0f / 255.0f, 17.0f / 255.0f, 24.0f / 255.0f };

    // 第 44 天起默认关闭：启动页 / 启动后无面板是阶段 E 的默认画面（D47 统一注册表）。
    bool showPanel          = false;
    bool showSelectedLabels = true;
    bool showAllLabels      = false;
};

// ==================== 阶段 E：Vim 式 Shell 状态 ====================
// D43 先立骨架（固定 Normal）；D44 启动页与 Startup 模式；D45 改用 app::Mode
// 纯函数状态机（app/mode.*，含 Esc 优先级）并接入命令行输入缓冲 / 历史 / 补全。
// 这里只放 Shell 自己的跨帧状态，不复制文件名 / 原子 / 视图（仍读 g_app / g_atom / g_ui）。
using ShellMode = app::Mode;

struct ShellState
{
    ShellMode mode          = ShellMode::Startup;   // 无文件参数启动默认 Startup
    int       startupIndex  = 0;                    // 启动页菜单光标（0..4）
    ShellMode commandReturn = ShellMode::Normal;    // Command 取消 / 执行成功后返回的模式
    ui::CommandLineState commandLine;               // D45：Command 输入 / 历史 / 补全

    // D45 临时：普通面板的打开顺序（只用于 :close / Esc 关最上层）。
    // D47 面板注册表上线后换成 PanelId + zOrder 栈，这里整组删除。
    std::vector<std::string> panelOrder;
};

// ==================== 应用状态（跨帧）====================
// 第 21 天：这里**只放与 OpenGL 无关的东西**。
// GPU 句柄（VAO / VBO / uniform 位置）全部搬进了 render/renderer.cpp，
// 好处是这份状态可以脱离 GL 上下文单独推理，也便于以后做 headless 截图。
struct AppState
{
    GLFWwindow* window = nullptr;

    Molecule                 molecule;
    std::vector<std::string> elements;
    std::string              fileName;
    std::string              filePath;

    float molR = 1.0f;

    // ---------- 文件加载结果提示 ----------
    // 加载失败时不能只往 stderr 打，用户在图形界面里看不到终端。
    // 所以在面板上显示一段时间，成功（绿）/失败（红）用颜色区分。
    std::string statusMsg;
    bool        statusIsError = false;
    double      statusTime    = 0.0;   // 显示到这个时刻为止（glfwGetTime）
};

// ==================== Atomotheca 数据层 ====================
// 第 15 天：化学数据全部来自 assets/data/elements.json，C++ 里不硬编码。
// 第 33 天：换成 chemistry 引擎的 schema v2 数据库（118 个元素）。
// 数据层加载失败不影响分子查看器的正常使用，只是周期表面板暂时不可用。
inline chemistry::ElementDatabase g_elements;

// 第 37 天：共享的电子排布引擎。内部缓存 118 个中性结果（固定数组不扩容），
// 周期表详情 / 能级图 / 2D 视图每帧只取缓存指针，不再构造临时引擎或拷贝 vector。
// 注意：引擎持有 g_elements 的引用，元素库只在启动时加载一次，之后不再整体替换。
inline chemistry::ElectronConfigEngine g_configEngine(g_elements);

// ==================== 面板状态 ====================
// 每个面板自己的状态归自己，不塞进 UiState —— 那里放的是分子显示相关的东西。
//
// 但「现在在看哪个原子」不归面板：那是下面 g_atom 的唯一职责。
// 第 23 天之前它散在 PeriodicTableState::selectedZ / ionIndex 里，
// 再被能级图和 2D 视图各自换算一遍，端口一多就不一致。

// 当前原子：原子序数 + 离子电荷 + 2D/3D 视图模式。
// 键盘 +/- 改电荷、周期表点格子换元素、V 切视图，全部只写这一个对象。
inline app::AtomState g_atom;

// 第 25 天：晶体数据库（assets/data/crystals/index.json 里列出的全部晶体）。
// 和 g_elements 一样，加载失败不影响分子查看器本身，只是晶体面板暂时不可用。
inline data::CrystalDatabase g_crystals;

// 第 25 天：离子晶体视图（看不看、看哪个、复制几次、球多大）。
inline app::IonicState g_ionic;

// 第 26 天：跃迁演示用的示意跃迁表（assets/data/transitions.json）。
// 和元素库、晶体库一样，加载失败不影响其他功能；类氢体系不依赖它。
inline chemistry::TransitionDatabase g_transitions;

// 第 26 天：正在演示的那一次单电子跃迁（跨帧、有三段相位）。
inline app::ExcitationState g_excitation;

inline ui::PeriodicTableState g_periodic;
inline ui::EnergyDiagramState g_energy;
inline ui::MoleculesPanelState g_molecules;

// ==================== 「一次只看一个物体」的互斥规则 ====================
// 分子、3D 原子模型、离子晶体都摆在原点、尺寸同一量级。
// 同时画的结果是一堆互相穿插的球，谁也看不清。
//
// 这三条规则必须只有一份实现：如果按键、面板勾选框、命令行各写一遍，
// 迟早出现「按 A 打开了原子模型、晶体还亮着」这种半状态。
//
// 注意：晶体和原子模型都是「换了个物体在看」，所以互相排斥；
// 分子不需要显式关闭 —— 它由 scene::moleculeHidden() 统一让位。
inline bool ionicActive()
{
    return g_ionic.visible && !g_crystals.empty();
}

inline void setIonicVisible(bool on)
{
    g_ionic.visible = on;
    if (on)
    {
        g_atom.showAtom3D = false;          // 原子模型让位
        g_atom.view       = app::ViewMode::Atom3D;   // 2D 玻尔视图里看不到晶体
    }
}

inline void setAtomModelVisible(bool on)
{
    g_atom.showAtom3D = on;
    if (on)
    {
        g_ionic.visible = false;            // 晶体让位
        g_atom.view     = app::ViewMode::Atom3D;
    }
}

// 轨道形状（|Y| 外壳）与电子云（|ψ|² 点云）并列但互不影响，可以同时开。
inline ui::OrbitalState g_orbital;
inline ui::CloudState   g_cloud;

// ==================== 选中与鼠标 ====================
inline std::vector<int>   g_selected;
constexpr std::size_t     MAX_SELECTION = 2;

inline float g_mouseX = SCR_WIDTH  / 2.0f;
inline float g_mouseY = SCR_HEIGHT / 2.0f;

inline bool  g_leftPressed = false;
inline float g_pressX = 0.0f;
inline float g_pressY = 0.0f;

constexpr float CLICK_THRESHOLD = 5.0f;

// ==================== 帧与自动旋转 ====================
inline float g_autoAngle = 0.0f;
inline float g_lastFrame = 0.0f;

// 自动旋转的累积矩阵。所有几何（原子 / 键 / 轨道 / 点云）都乘它，
// 所以「转起来」是一处改、四处生效。
inline glm::mat4 g_spinMatrix = glm::mat4(1.0f);

// 窗口尺寸（逻辑像素，用于投影矩阵与鼠标换算）
inline int g_winW = static_cast<int>(SCR_WIDTH);
inline int g_winH = static_cast<int>(SCR_HEIGHT);

// ==================== 光照常量 ====================
inline const glm::vec3 KEY_LIGHT_OFFSET  = glm::vec3( 2.0f,  2.0f, 0.0f);
inline const glm::vec3 FILL_LIGHT_OFFSET = glm::vec3(-2.5f, -1.5f, 0.0f);
inline const glm::vec3 FILL_LIGHT_BASE   = glm::vec3( 0.38f,  0.38f, 0.45f);

inline const glm::vec3 BOND_COLOR  = glm::vec3(0.62f, 0.62f, 0.66f);
constexpr float        BOND_RADIUS = 0.07f;

inline const glm::vec3 HIGHLIGHT_COLOR = glm::vec3(1.00f, 0.80f, 0.15f);

// 轨道形状的整体尺寸 = 分子半径 × 这个系数。
// 取 1.3 是为了让 p 的两瓣伸出分子外壳一点 —— 正好包住就看不清"哑铃"了。
constexpr float ORBITAL_EXTENT_FACTOR = 1.30f;

// 电子云的半径 = 分子半径 × 这个系数。
// 比轨道形状大一点：点云没有硬轮廓，靠外圈零散的点才看出"云"，
// 收得太紧会显得像一团实心球。真实半径（r98）在面板上以 a₀ 显示。
constexpr float CLOUD_RADIUS_FACTOR = 1.70f;

// 第 24 天：3D 玻尔模型的最外层壳半径 = 分子半径 × 这个系数。
// 取 1.05：比分子半径略大一点点。分子半径是「最远原子中心 + 球半径」，
// 所以壳层正好能把分子整个包住 —— 切到原子模型时不会觉得原子比分子还小。
constexpr float ATOM_SHELL_FACTOR = 1.05f;

// 第 25 天：离子晶体的包围半径 = 分子半径 × 这个系数。
// 理由和 ATOM_SHELL_FACTOR 一样：晶体替换了分子在画面上的位置，
// 尺寸也该差不多，否则一切换就像镜头拉远/拉近了。
// 注意它只约束「位点中心」的包围半径，离子球半径另外叠加（真实比例）。
constexpr float CRYSTAL_RADIUS_FACTOR = 1.00f;

// ==================== 相机 ====================
// 球坐标：yaw 绕 y 轴、pitch 抬降、radius 距离。原点固定看分子中心。
inline float g_yaw    = 0.6f;
inline float g_pitch  = 0.4f;
inline float g_radius = 5.0f;

inline float g_lastX = SCR_WIDTH  / 2.0f;
inline float g_lastY = SCR_HEIGHT / 2.0f;

inline bool  g_firstMouse = true;

constexpr float SENSITIVITY = 0.005f;
constexpr float PITCH_LIMIT = 1.5533f;

inline float g_radiusMin = 1.0f;
inline float g_radiusMax = 30.0f;

// 每帧由 camera::update() 从球坐标算出来。
// 渲染、拾取、光照都读它，所以只能有一处写（见 app/camera.h）。
inline glm::vec3 g_cameraPos(0.0f, 0.0f, 5.0f);

inline AppState g_app;
inline UiState  g_ui;
inline ShellState g_shell;
