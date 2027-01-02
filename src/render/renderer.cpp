// src/render/renderer.cpp
// 第 21 天：从 main.cpp 搬出来的全部 OpenGL 代码。
//
// 搬的是**原样**：这段渲染逻辑经过第 18–20 天三轮打磨（透明排序、
// 点云不排序、深度写入开关），任何"顺手重写"都可能把某个只有肉眼能发现的
// 效果弄坏。重构的目标是把位置挪对，不是改行为。

#ifdef __EMSCRIPTEN__
#  include <GLES3/gl3.h>
#else
#  include <glad/glad.h>      // 必须在 GLFW 之前
#endif

#include "render/renderer.h"

#include "app/app_state.h"
#include "app/scene.h"
#include "cylinder.h"
#include "orbital/shape.h"
#include "path_utils.h"
#include "scene/atom_scene.h"
#include "scene/ionic_scene.h"
#include "shader.h"
#include "sphere.h"

#include <GLFW/glfw3.h>

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

namespace render {

namespace {

// ============================================================
//  GPU 资源。第 21 天之前这些字段全在 AppState 里，
//  和「分子叫什么名字」混在一起；现在它们只属于渲染层。
// ============================================================
struct Resources
{
    Shader* sphereShader   = nullptr;
    Shader* cylinderShader = nullptr;
    Shader* orbitalShader  = nullptr;   // 半透明轨道外壳
    Shader* cloudShader    = nullptr;   // 电子云点云
    Shader* atomShader     = nullptr;   // 第 24 天：核子 / 电子（实例化）

    // ---------- 球与圆柱 ----------
    unsigned int sphereVAO = 0, sphereVBO = 0, sphereEBO = 0;
    unsigned int cylVAO    = 0, cylVBO    = 0, cylEBO    = 0;

    GLsizei sphereIndexCount = 0;
    GLsizei cylIndexCount    = 0;

    // ---------- 轨道形状（9 个形状各一份）----------
    // 每个形状一份 VBO/EBO。看着比"一个网格 + 旋转矩阵"浪费，
    // 但对称轴直接烘进顶点里，渲染时不用再维护一堆旋转矩阵，
    // 也避免了"p_y 的模型矩阵写错 90°"这类只有肉眼能发现的 bug。
    unsigned int orbVAO[orbital::SHAPE_COUNT] = {};
    unsigned int orbVBO[orbital::SHAPE_COUNT] = {};
    unsigned int orbEBO[orbital::SHAPE_COUNT] = {};

    // 每瓣在 EBO 里的区间。s / p 每瓣索引数相同，用「总长 ÷ 瓣数」够用；
    // d 的腰环和两极瓣三角形数差很多（见 --dump-orbital 的 tris/lobe），
    // 必须逐瓣记账，否则偏移量会全部错位。
    std::vector<int> orbLobeFirst[orbital::SHAPE_COUNT];
    std::vector<int> orbLobeSize[orbital::SHAPE_COUNT];

    // 瓣心（单位尺度，3 个 float 一组）。渲染时乘上 model 得到世界坐标，
    // 按到相机的距离从远到近排序 —— 半透明不排序就会前后乱穿。
    std::vector<float> orbLobeCenter[orbital::SHAPE_COUNT];

    // ---------- 电子云 ----------
    // 只有一份点云：换轨道就整批重传。点云没有拓扑关系，重建成本就是一次
    // glBufferData（几万个点 × 16 字节 ≈ 1 MB），比维护九份缓存简单得多。
    unsigned int cloudVAO = 0, cloudVBO = 0;
    GLsizei      cloudPointCount = 0;

    // 已经上传的是哪一套量子数 —— 和面板请求的不一致时才重新采样。
    // 这是「渲染循环内禁止动态分配」的落地方式。
    int                cloudBuiltN          = 0;
    orbital::ShapeKind cloudBuiltKind       = orbital::ShapeKind::S;
    int                cloudBuiltPointCount = 0;
    unsigned           cloudBuiltSeed       = 0;

    orbital::CloudStats cloudStats;   // 面板显示 mean r / r98，渲染按 r98 归一缩放

    // ---------- 第 24 天：核 + 电子壳层 ----------
    // atomVAO 复用球网格的位置/法线，另外挂一份「每实例」的缓冲：
    //   属性 2 = vec4(xyz 球心, w 半径)   属性 3 = vec3 颜色
    // 两个属性的 divisor 都是 1，所以 N 个球只需一次 glDrawElementsInstanced。
    unsigned int atomVAO         = 0;
    unsigned int atomInstanceVBO = 0;
    GLsizei      atomInstanceCount = 0;

    // 已上传的那份场景（壳层半径/颜色也在这里，画壳层时不用再算一遍）。
    scene::AtomScene atomScene;

    // 上次构建用的参数。这五个里任何一个变了就重建 —— 和点云的
    // cloudBuilt* 是同一套「逐帧调用、内部比对」的做法。
    int   atomBuiltZ       = -1;
    int   atomBuiltCharge  = 0;
    bool  atomBuiltNucleus = false;
    bool  atomBuiltShells  = false;
    float atomBuiltRadius  = 0.0f;

    // ---------- 第 25 天：离子晶体 ----------
    // 和原子模型完全同构：一份实例缓冲 + 共用球网格。
    // 之所以不共用 atomInstanceVBO，是因为两种场景可能被同时请求
    // （这一帧勾了晶体、下一帧按 A 切回原子），共用一份缓冲就要
    // 每帧互相踩；两份 VAO 指向同一个 sphereVBO，显存只多几 KB。
    unsigned int ionVAO           = 0;
    unsigned int ionInstanceVBO   = 0;
    GLsizei      ionInstanceCount = 0;

    scene::IonicScene ionicScene;

    int   ionBuiltCrystal      = -1;    // g_crystals 下标
    int   ionBuiltRepeat       = -1;
    float ionBuiltRadiusScale  = -1.0f;
    float ionBuiltTargetRadius = -1.0f;

    // 原子的远→近绘制顺序。放这里当渲染期的暂存缓冲，
    // 每帧 clear + push_back 复用容量，不产生新的分配。
    std::vector<std::pair<float, int>> drawOrder;

    // ---------- uniform 位置 ----------
    // sphere
    GLint s_model = -1, s_view = -1, s_proj = -1, s_normalMat = -1;
    GLint s_objColor = -1, s_lightColor = -1, s_lightPos = -1;
    GLint s_fillPos = -1, s_fillColor = -1, s_viewPos = -1, s_normalOff = -1;
    GLint s_ambient = -1, s_specular = -1, s_shiny = -1;
    // cylinder
    GLint c_model = -1, c_view = -1, c_proj = -1, c_normalMat = -1;
    GLint c_objColor = -1, c_lightColor = -1, c_lightPos = -1;
    GLint c_fillPos = -1, c_fillColor = -1, c_viewPos = -1;
    GLint c_ambient = -1, c_specular = -1, c_shiny = -1;
    // orbital
    GLint o_model = -1, o_view = -1, o_proj = -1, o_normalMat = -1;
    GLint o_color = -1, o_alpha = -1, o_rim = -1, o_viewPos = -1, o_lightPos = -1;
    // cloud
    GLint cl_model = -1, cl_view = -1, cl_proj = -1, cl_viewPos = -1;
    GLint cl_sizeWorld = -1, cl_sizeScale = -1;
    GLint cl_colorPos = -1, cl_colorNeg = -1, cl_opacity = -1;
    // atom（核子 / 电子，实例化）
    GLint a_model = -1, a_view = -1, a_proj = -1, a_normalMat = -1;
    GLint a_lightColor = -1, a_lightPos = -1, a_fillPos = -1, a_fillColor = -1;
    GLint a_viewPos = -1, a_ambient = -1, a_specular = -1, a_shiny = -1;
};

Resources& gpu()
{
    static Resources r;
    return r;
}

// ==================== 网格 ====================
// 顶点布局统一为 [pos xyz][normal xyz]，6 个 float。
void uploadMesh(unsigned int& vao, unsigned int& vbo, unsigned int& ebo,
                const std::vector<float>& verts,
                const std::vector<unsigned int>& idx)
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(verts.size() * sizeof(float)),
                 verts.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(idx.size() * sizeof(unsigned int)),
                 idx.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void setupMeshes()
{
    Resources& r = gpu();

    std::vector<float>        sphereVerts;
    std::vector<unsigned int> sphereIdx;
    generateSphere(1.0f, 32, 16, sphereVerts, sphereIdx);

    std::vector<float>        cylVerts;
    std::vector<unsigned int> cylIdx;
    generateCylinder(1.0f, 20, cylVerts, cylIdx);

    r.sphereIndexCount = static_cast<GLsizei>(sphereIdx.size());
    r.cylIndexCount    = static_cast<GLsizei>(cylIdx.size());

    uploadMesh(r.sphereVAO, r.sphereVBO, r.sphereEBO, sphereVerts, sphereIdx);
    uploadMesh(r.cylVAO, r.cylVBO, r.cylEBO, cylVerts, cylIdx);
}

// ============================================================
//  实例化球的一对 VAO + 实例缓冲
//
//  关键点：它**共用** sphereVBO / sphereEBO，不复制网格。
//  VAO 记录的是「哪个缓冲绑在哪个属性上」，所以多个 VAO 可以指向同一份顶点数据：
//  一个按普通方式画（分子），其余按实例方式画（核子/电子、离子）。
//  副作用是：sphereVBO 的显存不会被重复占用，改球的分辨率也只改一处。
//
//  第 25 天从 setupAtomVAO() 里抽出来，因为晶体场景要用同一套绑定 ——
//  复制一份的话，以后改实例属性布局必须记得改两处。
// ============================================================
void setupInstanceVAO(unsigned int& vao, unsigned int& instanceVBO)
{
    Resources& r = gpu();

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // 属性 0/1：共用球网格（和 sphereVAO 完全相同的两份指针）
    glBindBuffer(GL_ARRAY_BUFFER, r.sphereVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // 索引缓冲也是 VAO 状态的一部分，必须在这个 VAO 里再绑一次
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r.sphereEBO);

    // 属性 2/3：每实例数据。divisor = 1 表示「每个实例前进一格」，
    // 这是实例化和普通顶点属性唯一的区别。
    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(scene::SphereInstance),
                          reinterpret_cast<void*>(
                              offsetof(scene::SphereInstance, centerRadius)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(scene::SphereInstance),
                          reinterpret_cast<void*>(
                              offsetof(scene::SphereInstance, color)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// 9 个轨道形状在启动时一次建好。几何是 orbital/shape.cpp 算出来的纯数学产物，
// 这里只做两件事：上传显存、记下每瓣的索引区间（半透明排序时要分瓣画）。
void setupOrbitalMeshes()
{
    Resources& r = gpu();

    for (int i = 0; i < orbital::SHAPE_COUNT; ++i)
    {
        const orbital::ShapeKind kind = static_cast<orbital::ShapeKind>(i);

        // 统一按单位尺度生成，实际大小由 model 矩阵缩放 ——
        // 这样面板里调尺寸不用重建 VBO。
        orbital::ShapeMesh mesh;
        orbital::buildShape(kind, 1.0f, mesh);

        r.orbLobeCenter[i] = mesh.lobeCenters;
        r.orbLobeFirst[i]  = mesh.lobeFirst;
        r.orbLobeSize[i]   = mesh.lobeSize;

        glGenVertexArrays(1, &r.orbVAO[i]);
        glGenBuffers(1, &r.orbVBO[i]);
        glGenBuffers(1, &r.orbEBO[i]);

        glBindVertexArray(r.orbVAO[i]);

        glBindBuffer(GL_ARRAY_BUFFER, r.orbVBO[i]);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(float)),
                     mesh.vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r.orbEBO[i]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(unsigned int)),
                     mesh.indices.data(), GL_STATIC_DRAW);

        // 顶点布局和原子球完全一致：[pos xyz][normal xyz] 各 6 个 float
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                              (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glBindVertexArray(0);
    }
}

void setupCloudPoints()
{
    Resources& r = gpu();

    if (r.cloudVAO == 0)
    {
        glGenVertexArrays(1, &r.cloudVAO);
        glGenBuffers(1, &r.cloudVBO);
    }

    std::vector<orbital::CloudPoint> points;
    orbital::CloudStats              stats;
    orbital::buildCloud(g_cloud.n, g_cloud.angular, g_cloud.pointCount,
                        g_cloud.seed, points, stats);

    r.cloudStats      = stats;
    r.cloudPointCount = static_cast<GLsizei>(points.size());

    glBindVertexArray(r.cloudVAO);
    glBindBuffer(GL_ARRAY_BUFFER, r.cloudVBO);

    // GL_DYNAMIC_DRAW：换轨道就整块替换，不是一次上传终身不变
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(points.size() * sizeof(orbital::CloudPoint)),
                 points.empty() ? nullptr : points.data(),
                 GL_DYNAMIC_DRAW);

    // 顶点布局：[x, y, z, phase]，4 个 float 一组。
    // 和球/轨道网格的 [pos, normal] 不同，所以 stride 与偏移量都是自己的。
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    r.cloudBuiltN          = g_cloud.n;
    r.cloudBuiltKind       = g_cloud.angular;
    r.cloudBuiltPointCount = g_cloud.pointCount;
    r.cloudBuiltSeed       = g_cloud.seed;
}

// 建着色器并缓存全部 uniform 位置。
// 位置缓存集中在一处：改 shader 里的变量名时，只有这里会静默变成 -1
// （glUniform* 传 -1 是合法空操作），所以这段要跟着 shader 一起改。
bool createShaders(std::string* error)
{
    Resources& r = gpu();

    const std::string svPath  = pathutil::resolveResource("src/shaders/sphere.vert");
    const std::string sfPath  = pathutil::resolveResource("src/shaders/sphere.frag");
    const std::string cvPath  = pathutil::resolveResource("src/shaders/cylinder.vert");
    const std::string cfPath  = pathutil::resolveResource("src/shaders/cylinder.frag");
    const std::string ovPath  = pathutil::resolveResource("src/shaders/orbital.vert");
    const std::string ofPath  = pathutil::resolveResource("src/shaders/orbital.frag");
    const std::string clvPath = pathutil::resolveResource("src/shaders/cloud.vert");
    const std::string clfPath = pathutil::resolveResource("src/shaders/cloud.frag");
    const std::string avPath  = pathutil::resolveResource("src/shaders/atom.vert");
    const std::string afPath  = pathutil::resolveResource("src/shaders/atom.frag");

    if (svPath.empty() || sfPath.empty() || cvPath.empty() || cfPath.empty() ||
        ovPath.empty() || ofPath.empty() || clvPath.empty() || clfPath.empty() ||
        avPath.empty() || afPath.empty())
    {
        *error = "cannot find shader files (src/shaders/*.vert / *.frag)";
        return false;
    }

    r.sphereShader   = new Shader(svPath.c_str(),  sfPath.c_str());
    r.cylinderShader = new Shader(cvPath.c_str(),  cfPath.c_str());
    r.orbitalShader  = new Shader(ovPath.c_str(),  ofPath.c_str());
    r.cloudShader    = new Shader(clvPath.c_str(), clfPath.c_str());
    r.atomShader     = new Shader(avPath.c_str(),  afPath.c_str());

    {
        const GLuint sid = r.sphereShader->ID;
        r.s_model      = glGetUniformLocation(sid, "model");
        r.s_view       = glGetUniformLocation(sid, "view");
        r.s_proj       = glGetUniformLocation(sid, "projection");
        r.s_normalMat  = glGetUniformLocation(sid, "normalMatrix");
        r.s_objColor   = glGetUniformLocation(sid, "objectColor");
        r.s_lightColor = glGetUniformLocation(sid, "lightColor");
        r.s_lightPos   = glGetUniformLocation(sid, "lightPos");
        r.s_fillPos    = glGetUniformLocation(sid, "fillLightPos");
        r.s_fillColor  = glGetUniformLocation(sid, "fillLightColor");
        r.s_viewPos    = glGetUniformLocation(sid, "viewPos");
        r.s_normalOff  = glGetUniformLocation(sid, "normalOffset");
        r.s_ambient    = glGetUniformLocation(sid, "ambientStrength");
        r.s_specular   = glGetUniformLocation(sid, "specularStrength");
        r.s_shiny      = glGetUniformLocation(sid, "shininess");

        const GLuint cid = r.cylinderShader->ID;
        r.c_model      = glGetUniformLocation(cid, "model");
        r.c_view       = glGetUniformLocation(cid, "view");
        r.c_proj       = glGetUniformLocation(cid, "projection");
        r.c_normalMat  = glGetUniformLocation(cid, "normalMatrix");
        r.c_objColor   = glGetUniformLocation(cid, "objectColor");
        r.c_lightColor = glGetUniformLocation(cid, "lightColor");
        r.c_lightPos   = glGetUniformLocation(cid, "lightPos");
        r.c_fillPos    = glGetUniformLocation(cid, "fillLightPos");
        r.c_fillColor  = glGetUniformLocation(cid, "fillLightColor");
        r.c_viewPos    = glGetUniformLocation(cid, "viewPos");
        r.c_ambient    = glGetUniformLocation(cid, "ambientStrength");
        r.c_specular   = glGetUniformLocation(cid, "specularStrength");
        r.c_shiny      = glGetUniformLocation(cid, "shininess");

        const GLuint oid = r.orbitalShader->ID;
        r.o_model     = glGetUniformLocation(oid, "model");
        r.o_view      = glGetUniformLocation(oid, "view");
        r.o_proj      = glGetUniformLocation(oid, "projection");
        r.o_normalMat = glGetUniformLocation(oid, "normalMatrix");
        r.o_color     = glGetUniformLocation(oid, "shapeColor");
        r.o_alpha     = glGetUniformLocation(oid, "baseAlpha");
        r.o_rim       = glGetUniformLocation(oid, "rimStrength");
        r.o_viewPos   = glGetUniformLocation(oid, "viewPos");
        r.o_lightPos  = glGetUniformLocation(oid, "lightPos");

        const GLuint clid = r.cloudShader->ID;
        r.cl_model     = glGetUniformLocation(clid, "model");
        r.cl_view      = glGetUniformLocation(clid, "view");
        r.cl_proj      = glGetUniformLocation(clid, "projection");
        r.cl_viewPos   = glGetUniformLocation(clid, "viewPos");
        r.cl_sizeWorld = glGetUniformLocation(clid, "pointSizeWorld");
        r.cl_sizeScale = glGetUniformLocation(clid, "sizeScale");
        r.cl_colorPos  = glGetUniformLocation(clid, "colorPositive");
        r.cl_colorNeg  = glGetUniformLocation(clid, "colorNegative");
        r.cl_opacity   = glGetUniformLocation(clid, "opacity");

        const GLuint aid = r.atomShader->ID;
        r.a_model      = glGetUniformLocation(aid, "model");
        r.a_view       = glGetUniformLocation(aid, "view");
        r.a_proj       = glGetUniformLocation(aid, "projection");
        r.a_normalMat  = glGetUniformLocation(aid, "normalMatrix");
        r.a_lightColor = glGetUniformLocation(aid, "lightColor");
        r.a_lightPos   = glGetUniformLocation(aid, "lightPos");
        r.a_fillPos    = glGetUniformLocation(aid, "fillLightPos");
        r.a_fillColor  = glGetUniformLocation(aid, "fillLightColor");
        r.a_viewPos    = glGetUniformLocation(aid, "viewPos");
        r.a_ambient    = glGetUniformLocation(aid, "ambientStrength");
        r.a_specular   = glGetUniformLocation(aid, "specularStrength");
        r.a_shiny      = glGetUniformLocation(aid, "shininess");
    }

    return true;
}

}   // namespace

// ============================================================
//  对外接口
// ============================================================

bool init(std::string* error)
{
    // 第 27 天：原来在 main.cpp 里的初始 GL 状态搬到这里 —— main 不再直接设 GL 状态。
    // 顺序与 D26 的 main 一致：viewport → 深度 → 剔除 → 填充模式 → 点大小。
    // （framebuffer 尺寸变化的回调仍在 main：它只调 glViewport，是 main 保留 glad 的原因。）
    //
    // viewport 必须用**实际 framebuffer 尺寸**：Web 的 canvas 是窗口大小 × devicePixelRatio，
    // HiDPI 桌面上窗口尺寸也只是逻辑像素；写死 SCR_WIDTH×SCR_HEIGHT 会把 3D 画面
    // 缩在左下角或裁掉，而 ImGui 仍是全屏 —— 两者比例对不上。
    int fbW = static_cast<int>(SCR_WIDTH);
    int fbH = static_cast<int>(SCR_HEIGHT);
    glfwGetFramebufferSize(g_app.window, &fbW, &fbH);
    if (fbW > 0 && fbH > 0)
        glViewport(0, 0, fbW, fbH);
    else
        glViewport(0, 0, static_cast<int>(SCR_WIDTH), static_cast<int>(SCR_HEIGHT));
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
#ifndef __EMSCRIPTEN__
    // WebGL2 / GLES3 没有 glPolygonMode（§17.4）；默认就是实心填充，不用调。
    // 之前漏了这层隔离，桌面从没过这条 Web 分支 —— 首次真编 wasm 时在这里报错。
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#endif

    // 第 20 天：Core Profile 里 gl_PointSize 默认**不生效** ——
    // 不开这个开关，所有点都会是最小的 1 像素，点云看起来像一层噪点。
    // Web（GLES3）不需要也不该调：那边 gl_PointSize 一直有效。
#ifndef __EMSCRIPTEN__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif

    if (!createShaders(error))
        return false;

    setupMeshes();
    // 两个实例化批次（核子/电子、离子）依赖 setupMeshes() 建好的 sphereVBO / sphereEBO：
    // 它们的 VAO 只是「指向同一份球网格 + 各自的实例缓冲」。
    setupInstanceVAO(gpu().atomVAO, gpu().atomInstanceVBO);
    setupInstanceVAO(gpu().ionVAO,  gpu().ionInstanceVBO);
    setupOrbitalMeshes();
    return true;
}

void shutdown()
{
    Resources& r = gpu();

    delete r.sphereShader;
    delete r.cylinderShader;
    delete r.orbitalShader;
    delete r.cloudShader;
    delete r.atomShader;
    r.sphereShader   = nullptr;
    r.cylinderShader = nullptr;
    r.orbitalShader  = nullptr;
    r.cloudShader    = nullptr;
    r.atomShader     = nullptr;

    glDeleteVertexArrays(1, &r.sphereVAO);
    glDeleteBuffers(1, &r.sphereVBO);
    glDeleteBuffers(1, &r.sphereEBO);
    glDeleteVertexArrays(1, &r.cylVAO);
    glDeleteBuffers(1, &r.cylVBO);
    glDeleteBuffers(1, &r.cylEBO);

    // 第 24 天：原子实例 VAO（顶点缓冲是共用的，只删 VAO 和自己的实例缓冲）
    glDeleteVertexArrays(1, &r.atomVAO);
    glDeleteBuffers(1, &r.atomInstanceVBO);
    r.atomVAO         = 0;
    r.atomInstanceVBO = 0;
    r.atomInstanceCount = 0;

    // 第 25 天：离子实例 VAO，同样只删 VAO 与实例缓冲
    glDeleteVertexArrays(1, &r.ionVAO);
    glDeleteBuffers(1, &r.ionInstanceVBO);
    r.ionVAO            = 0;
    r.ionInstanceVBO    = 0;
    r.ionInstanceCount  = 0;
    r.atomScene = scene::AtomScene{};

    for (int i = 0; i < orbital::SHAPE_COUNT; ++i)
    {
        glDeleteVertexArrays(1, &r.orbVAO[i]);
        glDeleteBuffers(1, &r.orbVBO[i]);
        glDeleteBuffers(1, &r.orbEBO[i]);
    }

    // VAO 为 0 表示从没显示过点云（没建过缓冲），跳过
    if (r.cloudVAO != 0)
    {
        glDeleteVertexArrays(1, &r.cloudVAO);
        glDeleteBuffers(1, &r.cloudVBO);
        r.cloudVAO = 0;
        r.cloudVBO = 0;
    }

    r.drawOrder.clear();
}

void syncCloud()
{
    Resources& r = gpu();

    if (g_cloud.n          != r.cloudBuiltN ||
        g_cloud.angular    != r.cloudBuiltKind ||
        g_cloud.pointCount != r.cloudBuiltPointCount ||
        g_cloud.seed       != r.cloudBuiltSeed)
    {
        setupCloudPoints();
    }
}

const orbital::CloudStats& cloudStats()
{
    return gpu().cloudStats;
}

// ============================================================
//  第 24 天：原子模型的几何同步
//
//  为什么不在 draw 里构建：
//    buildAtomScene() 要排序、要分配 vector。每帧做一次，60 fps 下
//    就是每秒 60 次几十个元素的堆分配 —— Web 上尤其明显。
//    这里沿用点云的做法：逐帧调用，内部比对五个标量，变了才重建。
//
//  为什么半径也算进比对键：
//    g_app.molR 随分子变（甲烷 1.4 埃 vs 苯 2.6 埃），
//    换分子后不重建，原子模型就会沿用旧尺寸，看起来像「壳缩了」。
// ============================================================
void syncAtomScene()
{
    Resources& r = gpu();

    const float outerRadius = std::max(g_app.molR, 0.35f) * ATOM_SHELL_FACTOR;
    const bool  wantNucleus = g_atom.showNucleus;
    const bool  wantShells  = g_atom.showShells;

    if (r.atomBuiltZ == g_atom.z && r.atomBuiltCharge == g_atom.charge &&
        r.atomBuiltNucleus == wantNucleus && r.atomBuiltShells == wantShells &&
        std::abs(r.atomBuiltRadius - outerRadius) < 1e-6f)
    {
        return;
    }

    r.atomBuiltZ       = g_atom.z;
    r.atomBuiltCharge  = g_atom.charge;
    r.atomBuiltNucleus = wantNucleus;
    r.atomBuiltShells  = wantShells;
    r.atomBuiltRadius  = outerRadius;

    r.atomScene         = scene::AtomScene{};
    r.atomInstanceCount = 0;

    if (const chemistry::ElementMeta* el = g_elements.findByZ(g_atom.z))
    {
        scene::AtomSceneParams params;
        params.outerRadius    = outerRadius;
        params.includeNucleus = wantNucleus;
        params.includeShells  = wantShells;

        r.atomScene         = scene::buildAtomScene(*el, g_atom.charge, params);
        r.atomInstanceCount = static_cast<GLsizei>(r.atomScene.solids.size());
    }

    glBindBuffer(GL_ARRAY_BUFFER, r.atomInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(r.atomScene.solids.size() *
                                         sizeof(scene::SphereInstance)),
                 r.atomScene.solids.empty() ? nullptr : r.atomScene.solids.data(),
                 GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ============================================================
//  第 25 天：离子晶体的同步
//
//  和 syncAtomScene 完全同一个套路：逐帧调用，比对四个量
//  （哪个晶体 / 复制几次 / 球多大 / 目标尺寸），变了才重建。
//
//  为什么目标尺寸也进比对键：它来自 g_app.molR，换分子后会变；
//  晶体若沿用旧比例，就会显得比分子大一圈或小一圈。
//
//  为什么把 buildIonicScene 的结果整份留着：
//  壳层/离子的颜色在画的时候还要用，重建一次要遍历几百个位点，
//  没必要为了「省几 KB」每帧算两遍。
// ============================================================
void syncIonicScene()
{
    Resources& r = gpu();

    const float target = std::max(g_app.molR, 0.35f) * CRYSTAL_RADIUS_FACTOR;

    if (r.ionBuiltCrystal == g_ionic.crystalIndex &&
        r.ionBuiltRepeat == g_ionic.repeat &&
        std::abs(r.ionBuiltRadiusScale - g_ionic.radiusScale) < 1e-6f &&
        std::abs(r.ionBuiltTargetRadius - target) < 1e-6f)
    {
        return;
    }

    r.ionBuiltCrystal      = g_ionic.crystalIndex;
    r.ionBuiltRepeat       = g_ionic.repeat;
    r.ionBuiltRadiusScale  = g_ionic.radiusScale;
    r.ionBuiltTargetRadius = target;

    r.ionicScene       = scene::IonicScene{};
    r.ionInstanceCount = 0;

    const std::vector<data::Crystal>& list = g_crystals.crystals();
    if (g_ionic.crystalIndex >= 0 &&
        g_ionic.crystalIndex < static_cast<int>(list.size()))
    {
        scene::IonicSceneParams params;
        params.targetRadius = target;
        params.radiusScale  = g_ionic.radiusScale;
        params.repeat       = g_ionic.repeat;

        r.ionicScene = scene::buildIonicScene(list[static_cast<std::size_t>(
                                                  g_ionic.crystalIndex)],
                                              g_elements, params);
        r.ionInstanceCount = static_cast<GLsizei>(r.ionicScene.ions.size());
    }

    glBindBuffer(GL_ARRAY_BUFFER, r.ionInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(r.ionicScene.ions.size() *
                                         sizeof(scene::SphereInstance)),
                 r.ionicScene.ions.empty() ? nullptr : r.ionicScene.ions.data(),
                 GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

// ============================================================
//  不透明阶段：原子与键
//
//  第 18 天从 renderFrame 里原样抽出来的，不是新功能。
//  抽出来的唯一理由是：轨道是半透明的，而透明物体必须
//  「等所有不透明物体画完」再画。如果两个阶段继续挤在同一个函数里、
//  只靠缩进区分，以后加新的透明物体时迟早会插到原子前面去。
// ============================================================
void drawMoleculeOpaque(const glm::mat4& view, const glm::mat4& projection,
                        const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                        const glm::vec3& fillColor)
{
    Resources& r = gpu();

    r.drawOrder.clear();
    for (int i = 0; i < static_cast<int>(g_app.molecule.atoms.size()); ++i)
    {
        const float d = glm::length(scene::atomWorldPos(g_app.molecule.atoms[i]) - g_cameraPos);
        r.drawOrder.push_back({ d, i });
    }
    std::sort(r.drawOrder.begin(), r.drawOrder.end(),
              [](const std::pair<float, int>& a, const std::pair<float, int>& b)
              {
                  return a.first > b.first;
              });

    // ---------- 原子 ----------
    r.sphereShader->use();

    glUniformMatrix4fv(r.s_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(r.s_proj, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3f(r.s_lightColor, 1.0f, 1.0f, 1.0f);
    glUniform3f(r.s_lightPos, lightPos.x, lightPos.y, lightPos.z);
    glUniform3f(r.s_fillColor, fillColor.r, fillColor.g, fillColor.b);
    glUniform3f(r.s_fillPos, fillLightPos.x, fillLightPos.y, fillLightPos.z);
    glUniform3f(r.s_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
    glUniform1f(r.s_ambient,  g_ui.ambientStrength);
    glUniform1f(r.s_specular, g_ui.specularStrength);
    glUniform1f(r.s_shiny,    g_ui.shininess);
    // 空间填充模式把法线往内推一点，压掉相邻球面共面处的 Z-fighting
    glUniform1f(r.s_normalOff, (g_ui.renderMode == 1) ? -0.002f : 0.0f);

    glBindVertexArray(r.sphereVAO);

    for (const auto& pair : r.drawOrder)
    {
        const int    idx  = pair.second;
        const Atom&  atom = g_app.molecule.atoms[idx];

        const float radius = scene::displayRadius(atom);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, atom.position);
        model = glm::scale(model, glm::vec3(radius));
        model = g_spinMatrix * model;

        const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

        glm::vec3 color = getElementStyle(atom.element).color;
        if (scene::isSelected(idx))
            color = glm::mix(color, HIGHLIGHT_COLOR, 0.60f);

        glUniformMatrix4fv(r.s_model, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix3fv(r.s_normalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));
        glUniform3f(r.s_objColor, color.r, color.g, color.b);

        glDrawElements(GL_TRIANGLES, r.sphereIndexCount, GL_UNSIGNED_INT, 0);
    }

    // ---------- 键 ----------
    if (g_ui.renderMode == 0)
    {
        r.cylinderShader->use();

        glUniformMatrix4fv(r.c_view, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(r.c_proj, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3f(r.c_lightColor, 1.0f, 1.0f, 1.0f);
        glUniform3f(r.c_lightPos, lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(r.c_fillColor, fillColor.r, fillColor.g, fillColor.b);
        glUniform3f(r.c_fillPos, fillLightPos.x, fillLightPos.y, fillLightPos.z);
        glUniform3f(r.c_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
        glUniform1f(r.c_ambient,  g_ui.ambientStrength);
        glUniform1f(r.c_specular, g_ui.specularStrength);
        glUniform1f(r.c_shiny,    g_ui.shininess);

        glBindVertexArray(r.cylVAO);

        for (const auto& bond : g_app.molecule.bonds)
        {
            const glm::vec3 a = g_app.molecule.atoms[bond.a].position;
            const glm::vec3 b = g_app.molecule.atoms[bond.b].position;

            const bool touched = scene::isSelected(bond.a) || scene::isSelected(bond.b);
            const glm::vec3 bc = touched
                                 ? glm::mix(BOND_COLOR, HIGHLIGHT_COLOR, 0.45f)
                                 : BOND_COLOR;
            glUniform3f(r.c_objColor, bc.r, bc.g, bc.b);

            glm::mat4 model = scene::makeBondModel(a, b);
            model = glm::scale(model, glm::vec3(BOND_RADIUS, 1.0f, BOND_RADIUS));
            model = g_spinMatrix * model;

            const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

            glUniformMatrix4fv(r.c_model, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix3fv(r.c_normalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));

            glDrawElements(GL_TRIANGLES, r.cylIndexCount, GL_UNSIGNED_INT, 0);
        }
    }
}

// ============================================================
//  透明阶段：轨道形状
//
//  半透明渲染有三个必须同时满足的约束，缺一条就会"前后乱穿"：
//    1. 画在不透明物体**之后**。否则轨道被原子遮住的部分已经写进了颜色缓冲，
//       之后原子再画一遍反而会把轨道盖掉。
//    2. 从远到近。alpha 混合不可交换：A 叠 B 和 B 叠 A 的结果不同。
//    3. 关掉深度写入（glDepthMask(GL_FALSE)）。深度**测试**要留着
//       （这样被原子挡住的部分仍然不画），但深度值不更新，
//       否则先画的瓣会把后画的瓣整块剔除掉。
//
//  每一瓣内部再分两次画（先背面后正面），半透明的球才有"能看进内部"的层次感；
//  只画正面会变成一个扁平的色块。
// ============================================================
void drawOrbitals(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& lightPos)
{
    Resources& r = gpu();
    const int  kind = static_cast<int>(g_orbital.kind);

    if (r.orbitalShader == nullptr || r.orbLobeCenter[kind].empty())
        return;

    // 轨道尺寸跟着分子走：换分子时视觉比例不变。
    const float extent = std::max(g_app.molR, 0.35f) * ORBITAL_EXTENT_FACTOR;

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(extent));
    model = g_spinMatrix * model;      // 跟着自动旋转一起转，否则会"漂"在分子外面

    // 瓣心（单位尺度）变换到世界坐标，按到相机的距离从远到近排序。
    // 瓣数最多 8 个（d_z2 是两极 + 腰环），冒泡足够 ——
    // 而且渲染循环里不许动态分配，所以用固定长度数组而不是 std::vector。
    struct LobeSort
    {
        float dist;
        int   index;
    };
    LobeSort lobes[8];
    int      count = 0;

    const std::vector<float>& centers = r.orbLobeCenter[kind];
    for (std::size_t i = 0; i + 2 < centers.size() && count < 8; i += 3)
    {
        const glm::vec4 w = model * glm::vec4(centers[i], centers[i + 1], centers[i + 2], 1.0f);
        lobes[count].dist  = glm::length(glm::vec3(w) - g_cameraPos);
        lobes[count].index = static_cast<int>(i / 3);
        ++count;
    }

    for (int i = 0; i < count; ++i)
        for (int j = i + 1; j < count; ++j)
            if (lobes[j].dist > lobes[i].dist)
                std::swap(lobes[i], lobes[j]);

    const orbital::Rgb rgb = orbital::shapeColor(g_orbital.kind);
    const glm::mat3    normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

    r.orbitalShader->use();
    glUniformMatrix4fv(r.o_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(r.o_proj, 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(r.o_model, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(r.o_normalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniform3f(r.o_color, rgb.r, rgb.g, rgb.b);
    glUniform1f(r.o_alpha, g_orbital.alpha);
    glUniform1f(r.o_rim, 0.55f);       // 轨道外壳要一圈亮边，瓣的轮廓才清楚
    glUniform3f(r.o_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
    glUniform3f(r.o_lightPos, lightPos.x, lightPos.y, lightPos.z);

    glBindVertexArray(r.orbVAO[kind]);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (int i = 0; i < count; ++i)
    {
        // 每瓣的索引在 EBO 里是连续一段，起点和长度都在建网格时记好了
        const int   lobe   = lobes[i].index;
        const void* offset = reinterpret_cast<const void*>(
            static_cast<std::size_t>(r.orbLobeFirst[kind][lobe]) * sizeof(unsigned int));
        const GLsizei lobeIndexCount = static_cast<GLsizei>(r.orbLobeSize[kind][lobe]);

        // 远的那半张球面先落缓冲：剔除正面，只留背面
        glCullFace(GL_FRONT);
        glDrawElements(GL_TRIANGLES, lobeIndexCount, GL_UNSIGNED_INT, offset);

        // 再画朝着相机的正面
        glCullFace(GL_BACK);
        glDrawElements(GL_TRIANGLES, lobeIndexCount, GL_UNSIGNED_INT, offset);
    }

    // 状态必须还原。忘了 glDepthMask(GL_TRUE) 的后果特别隐蔽：
    // 下一帧的原子写不进深度缓冲，整个场景的遮挡关系会时好时坏。
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glCullFace(GL_BACK);
    glBindVertexArray(0);
}

// ============================================================
//  电子云点云
//
//  和最上面那段三角形渲染的差别，全在「没有三角形」这件事上：
//
//  1. 一个点就是一个像素方块（gl_PointSize 可以改大），片段着色器里
//     用 gl_PointCoord 把它裁成圆盘。没有顶点、没有绕序、没有背面。
//  2. 点的**数量密度**就是概率密度，所以每个点的 alpha 是常数。
//     再按 ρ 调亮度等于把密度平方一次，中心会糊成死白（见 cloud.cpp 开头）。
//  3. 几十万个点没法排序（半透明排序那一套在这里失效），
//     所以只做「深度测试 + 不写深度」：被原子挡住的不画，
//     点与点之间按到达顺序混合。因为单点 alpha 很低、点又小，
//     顺序差异肉眼看不出来 —— 这是点云和三角面片在混合策略上的根本区别。
//  4. 尺寸按 r98 归一：不同 n 的真实半径差好几倍（1s ≈ 3 a₀、4s ≈ 30 a₀），
//     统一缩放到分子尺度，比的才是「形状」而不是「大小」。真实半径写在面板上。
// ============================================================
void drawCloud(const glm::mat4& view, const glm::mat4& projection)
{
    Resources& r = gpu();

    if (r.cloudShader == nullptr || r.cloudPointCount <= 0 || r.cloudStats.r98 <= 0.0f)
        return;

    const float radiusWorld = std::max(g_app.molR, 0.35f) * CLOUD_RADIUS_FACTOR;
    const float scale       = radiusWorld / r.cloudStats.r98;

    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(scale));
    model = g_spinMatrix * model;      // 和轨道形状一样跟着自动旋转，否则会"漂"在外面

    // 点的世界直径 = 云半径 × 面板上的百分比
    const float pointSizeWorld = radiusWorld * g_cloud.pointSize * 0.01f;

    // 世界尺寸 → 像素：距离 d 处，1 个世界单位占 (视口高/2)/(tan(fov/2)·d) 个像素。
    // 视口高要用**帧缓冲**高度而不是窗口高度：HiDPI 屏上两者差一倍，
    // 用窗口高度会让 Retina 上点小一半。
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(g_app.window, &fbW, &fbH);
    const float sizeScale =
        (fbH > 0) ? (0.5f * static_cast<float>(fbH)) /
                    std::tan(glm::radians(FOV_DEG) * 0.5f)
                  : 600.0f;

    const orbital::Rgb positive = orbital::phaseColor(+1.0f);
    const orbital::Rgb negative = orbital::phaseColor(-1.0f);

    r.cloudShader->use();
    glUniformMatrix4fv(r.cl_model, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(r.cl_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(r.cl_proj, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3f(r.cl_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
    glUniform1f(r.cl_sizeWorld, pointSizeWorld);
    glUniform1f(r.cl_sizeScale, sizeScale);
    glUniform3f(r.cl_colorPos, positive.r, positive.g, positive.b);
    glUniform3f(r.cl_colorNeg, negative.r, negative.g, negative.b);
    glUniform1f(r.cl_opacity, g_cloud.opacity);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);             // 测试留着、写入关掉：点云不能互相遮挡

    glBindVertexArray(r.cloudVAO);
    glDrawArrays(GL_POINTS, 0, r.cloudPointCount);
    glBindVertexArray(0);

    // 还原因透明阶段借用过的状态（漏掉 glDepthMask 的后果见 drawOrbitals 末尾）
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ============================================================
//  第 24 天：原子模型 · 不透明批次（核子 + 电子）
//
//  一次 glDrawElementsInstanced 画完 56 个核子 + 26 个电子：
//    - 顶点数据是共用的球网格（sphereVBO），
//    - 每个实例从 atomInstanceVBO 里取「球心 + 半径 + 颜色」。
//
//  为什么不排序：这些都是不透明的，深度测试会给出正确遮挡，
//  而且核子彼此紧密堆在一起，排序反而会在等高面上出现闪动的边界。
// ============================================================
// ============================================================
//  实例化球的一次批量绘制（原子模型与离子晶体共用）
//
//  第 25 天抽出来：两个场景的差别只有「哪个 VAO、多少个实例」，
//  光照参数一模一样。复制一份意味着以后调光照要改两处。
// ============================================================
void drawInstanceBatch(unsigned int vao, GLsizei count,
                       const glm::mat4& view, const glm::mat4& projection,
                       const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                       const glm::vec3& fillColor)
{
    Resources& r = gpu();
    if (r.atomShader == nullptr || count <= 0) return;

    // 和轨道/点云同一个自动旋转矩阵：转分子时核也跟着转，不会「漂」在原地。
    const glm::mat4 model        = g_spinMatrix;
    const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

    r.atomShader->use();
    glUniformMatrix4fv(r.a_model,  1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(r.a_view,   1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(r.a_proj,   1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix3fv(r.a_normalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    glUniform3f(r.a_lightColor, 1.0f, 1.0f, 1.0f);
    glUniform3f(r.a_lightPos, lightPos.x, lightPos.y, lightPos.z);
    glUniform3f(r.a_fillColor, fillColor.r, fillColor.g, fillColor.b);
    glUniform3f(r.a_fillPos, fillLightPos.x, fillLightPos.y, fillLightPos.z);
    glUniform3f(r.a_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
    glUniform1f(r.a_ambient,  g_ui.ambientStrength);
    glUniform1f(r.a_specular, g_ui.specularStrength);
    glUniform1f(r.a_shiny,    g_ui.shininess);

    glBindVertexArray(vao);
    glDrawElementsInstanced(GL_TRIANGLES, r.sphereIndexCount, GL_UNSIGNED_INT,
                            0, count);
    glBindVertexArray(0);
}

void drawAtomSceneSolid(const glm::mat4& view, const glm::mat4& projection,
                        const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                        const glm::vec3& fillColor)
{
    drawInstanceBatch(gpu().atomVAO, gpu().atomInstanceCount,
                      view, projection, lightPos, fillLightPos, fillColor);
}

// ============================================================
//  第 25 天：离子晶体 · 一次 draw call
//
//  和原子模型完全同构，只是实例缓冲来自 scene::IonicScene。
//  离子都是不透明的，深度测试给出正确遮挡，不需要排序。
//  晶体还会在边界上重复（2×2×2 里相邻胞共享顶点上的离子），
//  但那只是「同一个位置画了两颗完全相同的球」，视觉上无差别 ——
//  真正要做周期去重的是 D28 的晶体库，不是今天。
// ============================================================
void drawIonicSolid(const glm::mat4& view, const glm::mat4& projection,
                    const glm::vec3& lightPos, const glm::vec3& fillLightPos,
                    const glm::vec3& fillColor)
{
    drawInstanceBatch(gpu().ionVAO, gpu().ionInstanceCount,
                      view, projection, lightPos, fillLightPos, fillColor);
}

// ============================================================
//  第 24 天：原子模型 · 透明批次（电子壳层）
//
//  三个约束和轨道外壳完全一样（不写深度、从远到近、开混合），
//  但**排序方式不同**：壳层是同心的球面，没有「瓣心」可比，
//  正确的远→近顺序是「外层背面 → 内层背面 → 内层正面 → 外层正面」。
//  所以分两趟：
//      第 1 趟（剔除正面 = 只画背面）：从外到内
//      第 2 趟（剔除背面 = 只画正面）：从内到外
//  atom_scene 里的 shells 已经按半径从大到小排好，这里直接顺着/倒着走两遍。
//
//  如果偷懒「每层背面+正面连着一趟画完」，外层正面会先落进颜色缓冲，
//  内层再画时又被压一层 —— 结果是最外层看起来最不透明，层次是反的。
// ============================================================
void drawAtomSceneShells(const glm::mat4& view, const glm::mat4& projection,
                         const glm::vec3& lightPos)
{
    Resources& r = gpu();
    const int count = static_cast<int>(r.atomScene.shells.size());
    if (r.orbitalShader == nullptr || count <= 0) return;

    // 复用轨道外壳的着色器：它本来就是「半透明球壳 + Fresnel 边缘提亮」，
    // 只是把 shapeColor 当成壳层颜色、baseAlpha 当成壳层透明度。
    //
    // 数值为什么不是计划里写的 0.12：
    //   壳层是**同心**的，屏幕上任意一点最多被 4 层 × 2 个面 = 8 个面片盖住。
    //   0.12 累积起来是 1-(1-0.12)^8 ≈ 0.64，整颗原子变成一颗灰球，
    //   核和电子全糊在雾里（第一版截图就是这个效果）。
    //   降到 0.04 后累积约 0.28，同时把 Fresnel 边抬到 0.45，
    //   于是「每一层的轮廓看得见、层内是透的」——这才是壳层该有的样子。
    constexpr float kShellAlpha = 0.04f;

    r.orbitalShader->use();
    glUniformMatrix4fv(r.o_view, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(r.o_proj, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3f(r.o_viewPos, g_cameraPos.x, g_cameraPos.y, g_cameraPos.z);
    glUniform3f(r.o_lightPos, lightPos.x, lightPos.y, lightPos.z);

    glBindVertexArray(r.sphereVAO);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // 第 26 天：回落时「电子落进的那一层」闪一下。
    // 现在只有这一个壳层需要单独的 alpha / rim，所以把它们从循环外挪进了
    // setupShell —— 每层都 glUniform1f 两次，代价可以忽略，换来的是
    // 「闪哪层由 g_excitation 决定」只写在一处。
    const bool flashOn = app::excitationOn(g_atom.z, g_atom.charge) &&
                         g_excitation.phase == app::TransitionPhase::Emit &&
                         g_excitation.flash > 0.0f;

    // 设置某一层的 model 矩阵与颜色。球网格半径是 1，所以缩放就是壳半径。
    const auto setupShell = [&](int i)
    {
        const scene::ShellInstance& shell = r.atomScene.shells[static_cast<std::size_t>(i)];

        float alpha        = kShellAlpha;
        float rim          = 0.45f;   // 同心壳层：边上再亮就成了摞起来的实心圆盘
        glm::vec3 color    = shell.color;

        if (flashOn)
        {
            // shells 从外到内排列：下标 i 对应 n = shellCount - i
            const int shellN = r.atomScene.shellCount - i;
            if (shellN == g_excitation.fromN)
            {
                const float f = g_excitation.flash;
                const std::array<float, 3> rgb =
                    chemistry::wavelengthToRgb(g_excitation.wavelengthNm);
                color = glm::mix(color, glm::vec3(rgb[0], rgb[1], rgb[2]), 0.65f * f);
                alpha = kShellAlpha + 0.09f * f;
                rim   = 0.45f + 0.45f * f;
            }
        }

        glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(shell.radius));
        model = g_spinMatrix * model;

        const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));

        glUniformMatrix4fv(r.o_model, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix3fv(r.o_normalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));
        glUniform3f(r.o_color, color.r, color.g, color.b);
        glUniform1f(r.o_alpha, alpha);
        glUniform1f(r.o_rim, rim);
    };

    glCullFace(GL_FRONT);                       // 只画背面：从外到内
    for (int i = 0; i < count; ++i)
    {
        setupShell(i);
        glDrawElements(GL_TRIANGLES, r.sphereIndexCount, GL_UNSIGNED_INT, 0);
    }

    glCullFace(GL_BACK);                        // 只画正面：从内到外
    for (int i = count - 1; i >= 0; --i)
    {
        setupShell(i);
        glDrawElements(GL_TRIANGLES, r.sphereIndexCount, GL_UNSIGNED_INT, 0);
    }

    // 状态还原（和 drawOrbitals 末尾同一个理由：漏了 glDepthMask 会时好时坏）
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glCullFace(GL_BACK);
    glBindVertexArray(0);
}

// ============================================================
//  第 27 天：上下文信息与整帧绘制编排（从 main.cpp 搬出，顺序不变）
// ============================================================

#ifndef APP_VERSION
#  define APP_VERSION "0.3.0-dev"
#endif

void printContextInfo()
{
#ifdef __EMSCRIPTEN__
    std::cout << "Molecule Viewer v" << APP_VERSION << " (WebAssembly)" << std::endl;
    std::cout << "OpenGL ES: " << glGetString(GL_VERSION) << std::endl;
#else
    std::cout << "Molecule Viewer v" << APP_VERSION << std::endl;
    std::cout << "OpenGL: " << glGetString(GL_VERSION)
              << " | " << glGetString(GL_RENDERER) << std::endl;
#endif
}

namespace {

// drawScene / drawView 共用的三阶段绘制（不透明 → 点云 → 半透明）；清屏与视口由调用方负责。
void drawScenePasses(const glm::mat4& view, const glm::mat4& projection)
{
    // 光照随分子尺度缩放：分子大时灯也要拉远，否则大分子只有近处被照亮。
    const float     lightScale = std::max(1.0f, g_app.molR);
    const glm::vec3 lightPos     = g_cameraPos + KEY_LIGHT_OFFSET  * lightScale;
    const glm::vec3 fillLightPos = g_cameraPos + FILL_LIGHT_OFFSET * lightScale;
    const glm::vec3 fillColor    = FILL_LIGHT_BASE * g_ui.fillStrength;

    // 分子被隐藏时（轨道/云/原子模型/晶体），它的不透明批次和标签都不该出现。
    // 判断仍然只在 scene::moleculeHidden() 一处（拾取、标签、渲染共用）。
    const bool moleculeVisible = !scene::moleculeHidden();
    const bool atomModel       = g_atom.atomModelActive();
    const bool ionic           = ionicActive();

    // 分三个阶段：先不透明（原子、键），再点云，最后半透明外壳。
    // 顺序不能颠倒 —— 透明物体必须最后画，否则会被先画的原子盖掉。
    // 点云排在轨道形状之前：外壳是「包在外面的壳」，让壳压在云上面更符合直觉。
    if (moleculeVisible)
        drawMoleculeOpaque(view, projection, lightPos, fillLightPos, fillColor);

    // 第 24 天的原子模型也分两批：核子/电子不透明（跟原子同一阶段），
    // 壳层透明（跟轨道外壳同一阶段，排在它后面）。
    if (atomModel)
        drawAtomSceneSolid(view, projection, lightPos, fillLightPos, fillColor);

    // 第 25 天的离子晶体：全不透明，一批画完（一次 draw call）。
    if (ionic)
        drawIonicSolid(view, projection, lightPos, fillLightPos, fillColor);

    if (g_cloud.visible)
        drawCloud(view, projection);

    // 第 41 天：选到 f 亚层时还没有形状网格（shapeSupported() == false），不画。
    if (g_orbital.visible && g_orbital.shapeSupported())
        drawOrbitals(view, projection, lightPos);

    if (atomModel)
        drawAtomSceneShells(view, projection, lightPos);
}

} // namespace

void drawScene(const glm::mat4& view, const glm::mat4& projection)
{
    glClearColor(g_ui.bgColor[0], g_ui.bgColor[1], g_ui.bgColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawScenePasses(view, projection);
}

void clearFrame(int fbW, int fbH, float r, float g, float b)
{
    if (fbW <= 0 || fbH <= 0) return;

    GLint prevViewport[4];
    glGetIntegerv(GL_VIEWPORT, prevViewport);
    const GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4];
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);

    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, fbW, fbH);
    glDepthMask(GL_TRUE);
    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    if (prevScissor) glEnable(GL_SCISSOR_TEST);
    else glDisable(GL_SCISSOR_TEST);
}

void drawView(int x, int y, int w, int h, int fbW, int fbH,
              const glm::mat4& view, const glm::mat4& projection)
{
    if (fbW <= 0 || fbH <= 0) return;
    const int cx = std::clamp(x, 0, fbW);
    const int cy = std::clamp(y, 0, fbH);
    const int cw = std::clamp(w, 0, fbW - cx);
    const int ch = std::clamp(h, 0, fbH - cy);

    // 保存状态：viewport / scissor / depth mask / blend / cull / depth test，结束时成对恢复。
    // 这样随后 ImGui 的 RenderDrawData 仍按整窗状态绘制（W0 验收项 4）。
    GLint prevViewport[4];
    glGetIntegerv(GL_VIEWPORT, prevViewport);
    const GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4];
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
    const GLboolean prevBlend = glIsEnabled(GL_BLEND);
    const GLboolean prevCull  = glIsEnabled(GL_CULL_FACE);
    const GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);

    glEnable(GL_SCISSOR_TEST);
    glScissor(cx, cy, cw, ch);
    glViewport(cx, cy, cw, ch);
    if (cw > 0 && ch > 0)
    {
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glClearColor(g_ui.bgColor[0], g_ui.bgColor[1], g_ui.bgColor[2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawScenePasses(view, projection);
    }

    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    if (prevScissor) glEnable(GL_SCISSOR_TEST);
    else glDisable(GL_SCISSOR_TEST);
    glDepthMask(prevDepthMask);
    if (prevBlend) glEnable(GL_BLEND);
    else glDisable(GL_BLEND);
    if (prevCull) glEnable(GL_CULL_FACE);
    else glDisable(GL_CULL_FACE);
    if (prevDepth) glEnable(GL_DEPTH_TEST);
    else glDisable(GL_DEPTH_TEST);
}

}   // namespace render
