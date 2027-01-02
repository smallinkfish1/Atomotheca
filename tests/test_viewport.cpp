// tests/test_viewport.cpp
// W0 T2-03/T2-04 纯逻辑单测（CTest 组 viewport）：
// 逻辑矩形→帧缓冲像素换算（含 Y 翻转/HiDPI scale/clamp）、视口局部坐标、拾取往返误差。
// 只含纯头文件（ui/viewport_rect.h、picking.h、glm），不链 ImGui / GLFW / GL / glad。
#include "ui/viewport_rect.h"
#include "picking.h"
#include "check.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace
{

using ui::RectPx;

void testLogicalToFramebuffer()
{
    // scale = 1：整块窗口去掉 28 px 顶栏后的主体区域。
    RectPx r = ui::logicalRectToFramebuffer({0.0f, 28.0f, 800.0f, 572.0f}, 800, 600, 1.0f, 1.0f);
    CHECK_EQ(r.x, 0);
    CHECK_EQ(r.y, 0);
    CHECK_EQ(r.w, 800);
    CHECK_EQ(r.h, 572);

    // HiDPI scale = 2：坐标、尺寸都乘 2，且 Y 轴翻转为左下原点。
    r = ui::logicalRectToFramebuffer({10.0f, 20.0f, 100.0f, 50.0f}, 1600, 1200, 2.0f, 2.0f);
    CHECK_EQ(r.x, 20);
    CHECK_EQ(r.y, 1060);   // 1200 - (20+50)*2
    CHECK_EQ(r.w, 200);
    CHECK_EQ(r.h, 100);

    // 非零偏移 + scale 1：帧缓冲 1100x700，逻辑矩形 (100,100)-(500,400)。
    r = ui::logicalRectToFramebuffer({100.0f, 100.0f, 400.0f, 300.0f}, 1100, 700, 1.0f, 1.0f);
    CHECK_EQ(r.x, 100);
    CHECK_EQ(r.y, 300);    // 700 - (100+300)
    CHECK_EQ(r.w, 400);
    CHECK_EQ(r.h, 300);

    // 非整数 scale（1.5）：lround 取整。
    r = ui::logicalRectToFramebuffer({10.0f, 20.0f, 100.0f, 40.0f}, 1500, 1000, 1.5f, 1.5f);
    CHECK_EQ(r.x, 15);
    CHECK_EQ(r.y, 910);    // 1000 - 90
    CHECK_EQ(r.w, 150);
    CHECK_EQ(r.h, 60);

    // 越界 clamp：负坐标裁到 0，超出右边/下边裁到帧缓冲尺寸。
    r = ui::logicalRectToFramebuffer({-20.0f, -10.0f, 500.0f, 400.0f}, 800, 600, 1.0f, 1.0f);
    CHECK_EQ(r.x, 0);
    CHECK_EQ(r.y, 210);    // 600 - 390
    CHECK_EQ(r.w, 480);
    CHECK_EQ(r.h, 390);
    r = ui::logicalRectToFramebuffer({700.0f, 500.0f, 400.0f, 400.0f}, 800, 600, 1.0f, 1.0f);
    CHECK_EQ(r.x, 700);
    CHECK_EQ(r.y, 0);
    CHECK_EQ(r.w, 100);
    CHECK_EQ(r.h, 100);

    // 完全出界：宽高为 0。
    r = ui::logicalRectToFramebuffer({900.0f, 700.0f, 100.0f, 100.0f}, 800, 600, 1.0f, 1.0f);
    CHECK_EQ(r.w, 0);
    CHECK_EQ(r.h, 0);

    // 非法输入（fb 为 0 / 尺寸为 0 / scale 非正）：输出全 0，不产生负尺寸。
    r = ui::logicalRectToFramebuffer({0.0f, 0.0f, 100.0f, 100.0f}, 0, 600, 1.0f, 1.0f);
    CHECK_EQ(r.w, 0);
    CHECK_EQ(r.h, 0);
    r = ui::logicalRectToFramebuffer({0.0f, 0.0f, 100.0f, 100.0f}, 800, 600, 0.0f, 1.0f);
    CHECK_EQ(r.w, 0);
    CHECK_EQ(r.h, 0);
    r = ui::logicalRectToFramebuffer({10.0f, 10.0f, 0.0f, 50.0f}, 800, 600, 1.0f, 1.0f);
    CHECK(r.w >= 0 && r.h >= 0);
}

void testViewportLocalPoint()
{
    const app::Rect vp{50.0f, 40.0f, 400.0f, 300.0f};
    float lx = -1.0f, ly = -1.0f;
    CHECK(ui::viewportLocalPoint(vp, 50.0f, 40.0f, &lx, &ly));
    CHECK_NEAR(lx, 0.0f, 1e-5);
    CHECK_NEAR(ly, 0.0f, 1e-5);
    CHECK(ui::viewportLocalPoint(vp, 250.0f, 190.0f, &lx, &ly));
    CHECK_NEAR(lx, 200.0f, 1e-5);
    CHECK_NEAR(ly, 150.0f, 1e-5);
    CHECK(ui::viewportLocalPoint(vp, 449.99f, 339.99f, &lx, &ly));
    CHECK(lx > 399.0f && ly > 299.0f);

    // 右/下边界不含；左/上外侧不含。
    CHECK(!ui::viewportLocalPoint(vp, 450.0f, 190.0f, &lx, &ly));
    CHECK(!ui::viewportLocalPoint(vp, 250.0f, 340.0f, &lx, &ly));
    CHECK(!ui::viewportLocalPoint(vp, 49.9f, 100.0f, &lx, &ly));
    CHECK(!ui::viewportLocalPoint(vp, 100.0f, 39.9f, &lx, &ly));
    CHECK(!ui::viewportLocalPoint(vp, -10.0f, -10.0f, &lx, &ly));
    CHECK_NEAR(lx, 399.99f, 1e-4);   // 越界时不写 out，保留上一次值

    // 空视口不命中。
    CHECK(!ui::viewportLocalPoint({10.0f, 10.0f, 0.0f, 100.0f}, 10.0f, 10.0f, &lx, &ly));
    CHECK(!ui::viewportLocalPoint({10.0f, 10.0f, 100.0f, 0.0f}, 10.0f, 10.0f, &lx, &ly));

    // 允许 out 指针为空（只判命中）。
    CHECK(ui::viewportLocalPoint(vp, 100.0f, 100.0f, nullptr, nullptr));
}

// 视口局部坐标下的 worldToScreen → makeRay 往返：射线到目标点的距离 < 1 px 对应的世界长度。
void testPickingRoundtrip()
{
    const float aspect = 400.0f / 300.0f;
    const glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 5.0f),
                                       glm::vec3(0.0f, 0.0f, 0.0f),
                                       glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 500.0f);

    // 屏幕中心应投影到 (200,150)。
    float cx = -1.0f, cy = -1.0f;
    CHECK(picking::worldToScreen(glm::vec3(0.0f), view, proj, 400.0f, 300.0f, cx, cy));
    CHECK_NEAR(cx, 200.0f, 0.01f);
    CHECK_NEAR(cy, 150.0f, 0.01f);

    const glm::vec3 nearPlaneChecks[] = {
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.5f, 0.3f, 0.0f),
        glm::vec3(-0.6f, 0.2f, 0.4f),
        glm::vec3(0.1f, 0.8f, -0.3f),
    };
    for (const glm::vec3& world : nearPlaneChecks)
    {
        float sx = -1.0f, sy = -1.0f;
        CHECK(picking::worldToScreen(world, view, proj, 400.0f, 300.0f, sx, sy));
        const picking::Ray ray = picking::makeRay(sx, sy, 400.0f, 300.0f, view, proj);
        const float t = glm::dot(world - ray.origin, ray.dir);
        const glm::vec3 closest = ray.origin + ray.dir * t;
        const float dist = glm::length(world - closest);
        // 1 px 在 z=5 处约 0.0138 世界单位；要求 < 0.005（约 0.36 px）。
        CHECK(t > 0.0f);
        CHECK(dist < 0.005f);
    }

    // 视口带原点偏移时的局部坐标 → 射线：鼠标在视口 (80,60,400,300) 的中心，等价于局部 (200,150)。
    float lx = -1.0f, ly = -1.0f;
    CHECK(ui::viewportLocalPoint({80.0f, 60.0f, 400.0f, 300.0f}, 280.0f, 210.0f, &lx, &ly));
    const picking::Ray localRay = picking::makeRay(lx, ly, 400.0f, 300.0f, view, proj);
    const float tc = glm::dot(glm::vec3(0.0f) - localRay.origin, localRay.dir);
    CHECK(glm::length(localRay.origin + localRay.dir * tc - glm::vec3(0.0f)) < 0.005f);

    // 相机背后的点不应投影成功。
    float bx = 0.0f, by = 0.0f;
    CHECK(!picking::worldToScreen(glm::vec3(0.0f, 0.0f, 10.0f), view, proj, 400.0f, 300.0f, bx, by));
}

} // namespace

int main()
{
    testLogicalToFramebuffer();
    testViewportLocalPoint();
    testPickingRoundtrip();
    TEST_MAIN_END();
}
