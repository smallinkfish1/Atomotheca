#version 330 core

// ============================================================
// 第 24 天：原子核 / 电子球用的**实例化**球体顶点着色器
//
// 和 sphere.vert 的区别只有一个：球心、半径、颜色不是 uniform，
// 而是每实例一份的顶点属性。
//
// 为什么要实例化：
//   Fe 的核是 56 个球、Kr 是 84 + 36 个电子。每个球一次
//   glUniform + glDrawElements 就是一百多次 draw call，
//   而且每次都要重算 model / normalMatrix 矩阵。
//   实例化之后这些球是**一次** glDrawElementsInstanced：
//   顶点属性 0/1（位置、法线）来自共用的球网格，
//   属性 2/3（球心+半径、颜色）每个实例前进一格（divisor = 1）。
//
//   这样「换个元素」只要重传一份实例缓冲（几 KB），
//   球网格一个字节都不用动。
// ============================================================

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

// 每实例数据（divisor = 1）：xyz = 球心，w = 半径
layout (location = 2) in vec4 iCenterRadius;
layout (location = 3) in vec3 iColor;

uniform mat4 model;          // 只有自动旋转矩阵：核与壳层跟着分子一起转
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

out vec3 FragPos;
out vec3 Normal;
out vec3 ObjectColor;

void main()
{
    // 单位球网格 → 放大到该实例的半径、平移到球心
    vec3 local = iCenterRadius.xyz + aPos * iCenterRadius.w;
    vec4 world = model * vec4(local, 1.0);

    gl_Position = projection * view * world;

    FragPos     = vec3(world);
    Normal      = normalize(normalMatrix * aNormal);
    ObjectColor = iColor;
}
