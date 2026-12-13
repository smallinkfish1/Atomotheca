#version 330 core

// ============================================================
// 第 24 天：原子核 / 电子球的片段着色器
//
// 光照模型和 sphere.frag 逐行一致（环境 + 主光漫反射 + 补光 + Blinn-Phong 高光），
// 唯一的差别是基色来自顶点属性 ObjectColor 而不是 uniform：
// 一个 draw call 里既有红质子、灰中子，又有蓝/黄电子，
// 颜色必须跟着实例走。
//
// 为什么不把 sphere.frag 改成两者共用：
//   分子球那边没有顶点色属性，硬塞一个 uniform 分支只会让两边都别扭。
//   这两个着色器将来会分头演进（核要加发光、分子球不会），
//   现在共用反而会互相牵制。
// ============================================================

in vec3 FragPos;
in vec3 Normal;
in vec3 ObjectColor;

out vec4 FragColor;

// ---------- 主光 / 补光 / 相机（与 sphere.frag 同名同义）----------
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 fillLightPos;
uniform vec3 fillLightColor;
uniform vec3 viewPos;

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

void main()
{
    vec3 norm = normalize(Normal);

    vec3 ambient = ambientStrength * lightColor;

    vec3  lightDir = normalize(lightPos - FragPos);
    float diff     = max(dot(norm, lightDir), 0.0);
    vec3  diffuse  = diff * lightColor;

    vec3  fillDir     = normalize(fillLightPos - FragPos);
    float fillDiff    = max(dot(norm, fillDir), 0.0);
    vec3  fillDiffuse = fillDiff * fillLightColor;

    vec3  viewDir    = normalize(viewPos - FragPos);
    vec3  halfwayDir = normalize(lightDir + viewDir);
    float spec       = pow(max(dot(norm, halfwayDir), 0.0), shininess);
    vec3  specular   = specularStrength * spec * lightColor;

    vec3 result = (ambient + diffuse + fillDiffuse) * ObjectColor + specular;

    FragColor = vec4(result, 1.0);
}
