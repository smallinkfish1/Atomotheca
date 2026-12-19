# 第 21 天实现功能原理：把 2200 行拆成五层，为什么这么做、怎么保证没改坏

> 这份文档面向「知道 C++ 语法、但没做过分层重构」的读者。
> 不解释「什么是函数」，只解释「为什么这一行必须放在这个文件里」。

---

## 一、先看清问题：2200 行到底哪里难受

如果把 `main.cpp` 打印出来，它是这样一个东西：

```text
行 1–70       include、常量
行 74–187     UiState、AppState、g_app
行 189–300    元素库、各面板状态、鼠标、相机、光照常量
行 325–460    工具函数、加载分子、拖拽回调
行 460–674    拾取、四个 GLFW 回调
行 676–823    键模型、邻居、键角、选择信息（ImGui）
行 825–1048   控制面板（ImGui）、3D 标签（ImGui）
行 1050–1327  三个绘制阶段（OpenGL）
行 1329–1447  renderFrame（把上面全串起来）
行 1449–1596  网格上传（OpenGL）
行 1598–2200  main()：命令行、窗口、ImGui 初始化、主循环、清理
```

**它不是一个"大函数"，它是 8 个互不相关的东西住在同一个屋子里。**

这种状态的具体代价，用今天的真实例子说明：

第 20 天加电子云，需要改三处：

1. `renderFrame()` 里插一个 `if (g_cloud.visible) drawCloud(...)`；
2. `DrawControlPanel()` 里插一行 `ui::drawCloudControls(...)`；
3. `main()` 里插 `--dump-cloud` 的解析与打印。

三处相距 1500 行。每次跳过去都得重新回答一遍「这里的 `app` 是谁、
`g_ui` 现在是什么模式、这个函数在第几层」。这就是**认知负担** ——
不是 CPU 的负担，是你的短期记忆的负担。

更麻烦的是**改错的地方不会有任何提示**。比如在 `DrawControlPanel` 里
写 `g_app.molecule.atoms.size()` 和写 `app.molecule.atoms.size()` 都能编译
（后者在作用域内也有效），但含义完全不同。2200 行里有 `AppState& app = g_app;`
这样的局部别名 6 处，全靠人记。

---

## 二、分层到底是什么：一句话定义

> **分层 = 规定「谁能看见谁」，并且只允许单向。**

不是「把文件切小」。切小了但互相乱 include，问题一点没解决 ——
那只是把 2200 行拆成 8 个互相纠缠的文件，总行数还是 2200。

真正的判据是**依赖方向**。今天的四层：

```text
main        知道一切（它是调度器）
 ├─ render  知道 app（要读状态）和 orbital（要几何）
 ├─ ui      知道 app（要读状态）和 orbital（要数据）
 └─ app     知道 orbital
     └─ orbital   谁都不知道，只做数学
```

箭头只能向下。**"向下"意味着：改了下面，上面可能要改；改了上面，下面绝不用改。**

举个能立刻验证的例子：把 `orbital/cloud.cpp` 里的采样算法换成别的实现，
只要 `buildCloud()` 的签名不变，`renderer.cpp`、`control_panel.cpp`、
`main.cpp` 一行都不用动。这就是单向依赖的价值。

反过来，如果 `orbital/cloud.cpp` 里 `#include <glad/glad.h>` 直接调 `glBufferData`，
那么「换采样算法」就会牵扯到「要不要 GL 上下文」——
这就是**反向依赖**，是分层的头号敌人。

### 怎么用机器检查，而不是靠自觉

```bash
grep -rnE "^[[:space:]]*#[[:space:]]*include[[:space:]]*<glad" src/
# src/shader.h:16
# src/render/renderer.cpp:11
# src/main.cpp:33            ← 只有这三个
```

只要有人在下层写了真的 `#include <glad/glad.h>`，这条命令的结果就会变。

**注意正则为什么要这么写**：第一版我用的是 `grep -rl "glad/glad.h" src/`，
结果命中 10 个文件 —— 因为 `orbital/*.h` 的注释里就写着
「本文件与 element.cpp 都【不允许】include `<glad/glad.h>`」。
**「文档里声明不要做的事」和「代码里实际做的事」会一起被 grep 到**，
所以检查架构的命令必须锚定到行首的 `#include` 关键字。
**能用一个 grep 检查的架构约束，才是真约束**；写在文档里靠自觉的，早晚失守。

---

## 三、头文件、翻译单元、前向声明

### 1. `#include` 是「复制粘贴」

```cpp
#include <glad/glad.h>
```

编译器做的就是把那个文件的全部内容**原样贴进来**。所以：
**你 include 了什么，你的翻译单元里就有什么。**

这解释了两件事：

1. 为什么 `app_state.h` 要写 `struct GLFWwindow;` 而不是 `#include <GLFW/glfw3.h>` ——
   如果 include 了，那么每一个「只是想读 `g_ui`」的 .cpp 都会被塞进整个 GLFW 头
   （以及它可能带进来的 GL 头）。
2. 为什么编译慢。改一个被 20 个文件 include 的头，就要重编 20 个文件。

### 2. 前向声明（forward declaration）

```cpp
struct GLFWwindow;      // 只告诉编译器「有这么个类型」，不给定义

struct AppState
{
    GLFWwindow* window = nullptr;   // 指针只需要「有这个类型」，不需要知道它多大
};
```

**能用前向声明的场合只有一种：只需要「名字」，不需要「大小」或「成员」。**
指针、引用可以；按值存对象、调用成员函数不行。

这就是 `app_state.h` 能把 GLFW 挡在门外的原因：它只存 `GLFWwindow*`。
真正调用 `glfwGetWindowSize(g_app.window, ...)` 的 `renderer.cpp` 自己 include GLFW。

### 3. 翻译单元（translation unit）

一个 `.cpp` + 它 include 的所有头 = 一个翻译单元，独立编译成一个 `.o`。
**翻译单元之间唯一的联系是「声明」**：编译器看到声明就相信你，
真正的地址由链接器在最后一步拼起来。

这个机制带来一条铁律，下一节就用得上。

---

## 四、`inline` 变量：一行解决「全局变量放哪」

### 1. 老问题：头文件里不能定义变量

```cpp
// state.h
AppState g_app;     // ← 如果 5 个 .cpp 都 include 这个头
```

每个 .cpp 都会得到一个 `g_app` 的定义，链接时报：

```text
multiple definition of `g_app'
```

因为链接器看到 5 个同名的**定义**，不知道听谁的。

### 2. 传统解法：`extern` + 一个 .cpp

```cpp
// state.h
extern AppState g_app;     // 声明：有那么个东西，别处定义了
// state.cpp
AppState g_app;            // 定义：就在这里
```

能用，但要维护一个「只放定义、没有任何逻辑」的 .cpp。
这种文件会慢慢变成垃圾场 —— 因为「反正它什么都能放」。

### 3. C++17 的解法：`inline` 变量

```cpp
// app_state.h
inline AppState g_app;     // 定义，但链接器保证全局只有一份
```

语义是：「这是一个定义，但**允许多个翻译单元各有一份声明，链接时合并成一份**」。

不用 `extern`、不用额外的 .cpp、写法就是普通变量定义。
所以今天 `app_state.h` 里 20 多个全局变量全是这个写法。

### 4. 为什么名字一个都没改

```cpp
inline AppState g_app;     // 以前是 AppState g_app;
inline UiState  g_ui;
inline glm::vec3 g_cameraPos(0.0f, 0.0f, 5.0f);
```

**名字不变，所以 300+ 处调用点一行都不用动。**

这一点在重构里极其重要。如果今天顺手把它们塞进 `namespace app { }`，
那就要改 `g_app` → `app::g_app` 三百多次，diff 会有几千行，
任何一处打错都是一个 bug，而收益只是「看起来更整洁」。

**重构的风险和 diff 大小成正比。** 所以能不改名的，坚决不改名。

---

## 五、为什么 Web 逼着状态必须全局

桌面版的 `main` 是这样：

```cpp
while (!glfwWindowShouldClose(window))
    renderFrame();      // 每帧返回，栈帧还在
```

`renderFrame` 退出后回到 `while`，`main` 的栈帧一直活着。
所以理论上可以把状态放 `main` 的局部变量里传引用。

Web 版不是：

```cpp
emscripten_set_main_loop(renderFrame, 0, 1);
// 这一行不会返回 —— Emscripten 内部抛一个异常，把 main 的栈帧拆掉
```

浏览器每帧调用 `renderFrame` 时，`main` 早就「结束」了。
如果 `renderFrame` 去读 `main` 的局部变量，读到的是**已经释放的栈内存** ——
表现是「跑一会儿画面就不对了」，最难查的那类 bug。

所以本项目从第 1 天起就把跨帧状态全放全局。今天的 `app_state.h`
只是把这些全局收进一个文件、加上 `inline`，**语义没变**。

> 这也是为什么 `renderFrame()` 的函数体里没有任何 `static` 局部变量 ——
> 那不是风格问题，是 Web 上的正确性问题。

---

## 六、「只挪不改」：重构唯一的安全守则

今天的 12 个文件里，代码几乎全是复制粘贴过去的。为什么不做「顺手优化」？

假设你在搬 `drawOrbitals` 时顺手把瓣心排序从冒泡改成插入排序，
上机后发现「某些角度下轨道前后顺序不对」。现在你面对两个可能的元凶：

1. 搬的时候漏了一行（比如忘了 `glDepthMask(GL_FALSE)`）；
2. 排序改成插入排序时写错了边界。

**你无法判断是哪一个**，只能把两件事都回滚。

如果坚持「只挪不改」，出问题时只有一个可能：搬运漏了东西。
而「搬运」是可以机械验证的 —— 把所有 `--dump` 输出和昨天对比。

所以今天的验收标准写得非常死：

```bash
./build/molecule_viewer --dump-cloud | diff - 昨天输出.txt   # 必须为空
```

数字、缩进、标点全部一致。**这是唯一能证明「没改坏」的证据。**

### 允许的例外

只有三类改动可以在搬运时做：

1. **去重**：同一段代码出现两次，合并成一次（`camera::position`、`uploadMesh`）；
2. **改名**：为了让接口读起来通顺（`DrawControlPanel` → `ui::drawControlPanel`）；
3. **补注释**：说明「为什么放在这一层」。

这三类都不会改变运行时行为，而且都能在 diff 里一眼看出来。

---

## 七、函数内静态变量：用编译期手段做封装

`renderer.cpp` 里所有 GPU 资源住在：

```cpp
struct Resources { /* 着色器、VAO、VBO、uniform 位置 */ };

Resources& gpu()
{
    static Resources r;     // 第一次调用时构造，进程结束时析构
    return r;
}
```

这个 `static` 局部变量有两个作用：

1. **它不是全局可见的**。`main.cpp` 想写 `gpu().sphereVAO` 会直接编译失败 ——
   因为 `gpu()` 在匿名 namespace 里。于是「只有渲染层能碰 GPU 资源」这条规则
   从「约定」升级成了「编译器强制」。
2. **延迟构造**。`Resources` 里的 `std::vector` 在第一次调用 `gpu()` 时才构造，
   不会在 `main` 之前跑任何静态初始化 —— 静态初始化顺序问题（static init order fiasco）
   在跨平台时尤其容易咬人。

对比一下以前的写法：

```cpp
// AppState 里
unsigned int sphereVAO = 0, sphereVBO = 0, ...;
GLint s_model = -1, ...;
```

那时候任何能拿到 `g_app` 的代码都能改 `g_app.sphereVAO`，
编译器不管，代码审查也容易漏。**访问范围越小，出错概率越低。**

---

## 八、行数不是目标，边界才是

结果：`main.cpp` 2200 → 368 行。

但要强调：**368 这个数字本身没有意义。** 如果只是把代码挪进一个
`utils.cpp`（2200 行），`main` 也能变成 300 行，但问题一点没解决。

有意义的是下面这张表：

| 想改什么 | 以前 | 现在 |
|---|---|---|
| 加一个 GL 绘制阶段 | 在 2200 行里找 `glClear` 附近 | `render/renderer.cpp` |
| 加一个面板控件 | 找 `DrawControlPanel` | `ui/control_panel.cpp` |
| 加一个命令行开关 | `main()` 开头 300 行 if | `app/cli.cpp` |
| 改「原子画多大」 | 找 `displayRadius` | `app/scene.cpp` |

判据：**「闭着眼睛也知道该去哪个文件改」**。这才是分层的成果。

顺带一个经验数字：单个文件超过 **500–700 行**就该考虑拆了。
不是硬规定，但超过这个量级后，「这个符号是从哪来的」会开始消耗你的注意力。

---

## 九、今天踩的两个坑

### 1. 拾取用的相机不能是「上一帧的」

原代码里，`renderFrame` 和 `mouse_button_callback` **各写了一遍**
球坐标公式。看起来是重复代码，其实是两个不同的需求：

- 渲染：用**这一帧**的相机；
- 拾取：用**松开鼠标那一刻**的相机。

如果把它们合并成一个「读 `g_cameraPos`」的函数，拾取就会用上一帧的位置。
拖拽刚转完立刻点击时，会按旧视角算射线 —— 命中旁边的原子。

所以 `camera.h` 提供了两个入口：

```cpp
glm::mat4 view();                          // 读缓存的 g_cameraPos（渲染用）
glm::mat4 viewAt(const glm::vec3& eye);    // 指定视点（拾取用 camera::position()）
```

**「看起来重复」的代码，可能是两个不同的语义。** 合并之前先问一句：
它们读的是同一个时刻的值吗？

### 2. UI 需要渲染层的数据，但不能依赖渲染层

`drawCloudControls` 要显示「mean r / r98」，这两个数在 `Resources` 里。

错的写法：

```cpp
// ui/cloud_panel.cpp
#include "render/renderer.h"      // ← ui 依赖 render，层次乱了
... render::cloudStats() ...
```

对的写法：**让调用方（main）传参数**。

```cpp
// ui/control_panel.h
void drawControlPanel(const orbital::CloudStats& stats);

// main.cpp
ui::drawControlPanel(render::cloudStats());
```

这叫**依赖注入**，说人话就是「你需要什么，让人递给你，别自己去别人家拿」。
代价是 `main` 多写一个参数，收益是 `ui` 与 `render` 互相不认识 ——
以后想把 `ui` 换成别的 GUI 库，不需要碰渲染层。

---

## 十、一张图总结

```text
                ┌──────────────────────────────┐
                │  main.cpp (368)              │
                │  窗口 / ImGui / 调度 / 清理   │
                └───────┬───────────┬──────────┘
                        │           │
        ┌───────────────▼──┐   ┌────▼─────────────────┐
        │ render (752)     │   │ ui (1400+)           │
        │ 唯一碰 GL 的地方  │   │ 只碰 ImGui           │
        └───────┬──────────┘   └────┬─────────────────┘
                │                   │
        ┌───────▼───────────────────▼──────────┐
        │ app (1117)                           │
        │ 状态 / 相机 / 场景 / 输入 / 命令行     │
        └───────────────────┬──────────────────┘
                            │
        ┌───────────────────▼──────────────────┐
        │ orbital (数据层，纯数学 / 化学)        │
        │ element / shape / cloud              │
        └──────────────────────────────────────┘

规则：
  · 箭头只能向下
  · orbital 不许 include glad / imgui / GLFW
  · ui 不许 include glad
  · 全局状态用 inline 变量，只有一份
  · 跨帧状态必须在全局（Web 的 main 栈帧会被回收）
```
