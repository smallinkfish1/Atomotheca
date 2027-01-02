// src/app/camera.h
// 第 21 天：相机从 main.cpp 抽出来，专门解决「同一套公式写两遍」。
//
// 以前球坐标 → 视点位置的换算在 renderFrame() 和 mouse_button_callback()
// 里各写了一遍（拾取时要用同一台相机）。两处只要有一处改了 FOV 或角度约定，
// 就会出现「看到的位置和点中的位置对不上」——这种 bug 眼睛很难查。
// 现在只有这一份实现，两个调用方都读同一个 g_cameraPos。

#pragma once

#include "app/app_state.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace camera {

// 球坐标 → 世界坐标视点。yaw 绕 y 轴转、pitch 抬降，原点始终是分子中心。
inline glm::vec3 position()
{
    const float x = g_radius * std::cos(g_pitch) * std::sin(g_yaw);
    const float y = g_radius * std::sin(g_pitch);
    const float z = g_radius * std::cos(g_pitch) * std::cos(g_yaw);
    return glm::vec3(x, y, z);
}

// 每帧开头调用一次：把球坐标写进 g_cameraPos。
// 渲染、拾取、光源位置都读 g_cameraPos，所以它只能有一处写。
inline void update()
{
    g_cameraPos = position();
}

// 指定视点的视图矩阵。拾取要用「此刻」的球坐标，而不是上一帧缓存的
// g_cameraPos —— 否则拖拽刚转完就点，会按旧视角命中旁边的原子。
inline glm::mat4 viewAt(const glm::vec3& eye)
{
    return glm::lookAt(eye,
                       glm::vec3(0.0f, 0.0f, 0.0f),
                       glm::vec3(0.0f, 1.0f, 0.0f));
}

inline glm::mat4 view()
{
    return viewAt(g_cameraPos);
}

// W0 T2-03：按给定宽高比算投影（非全屏 3D 视口用视口矩形的 w/h）。
inline glm::mat4 projection(float aspect)
{
    if (aspect <= 0.0f) aspect = 1.0f;
    return glm::perspective(glm::radians(FOV_DEG), aspect, 0.1f, 500.0f);
}

inline glm::mat4 projection()
{
    // 宽高比用逻辑像素：投影要跟着窗口走，而不是跟着帧缓冲走。
    // （点云的点径才需要用帧缓冲高度 —— HiDPI 下点要按物理像素算，见 renderer.cpp）
    const float aspect = (g_winH > 0)
                             ? static_cast<float>(g_winW) / static_cast<float>(g_winH)
                             : 1.0f;

    return projection(aspect);
}

// 换分子后按分子半径重设缩放范围。
// 放在这里而不是 scene.cpp：半径的上下限是相机的事，和「怎么解析文件」无关。
inline void fitToRadius(float molR)
{
    const float dist = molR / std::tan(glm::radians(FOV_DEG) * 0.5f) * 1.55f;

    g_radiusMin = dist * 0.12f;
    g_radiusMax = dist * 5.0f;
    g_radius    = dist;
}

}   // namespace camera
