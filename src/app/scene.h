// src/app/scene.h
// 第 21 天：「当前展示的是什么东西」这一层。
//
// 原则：这里全部是**应用层**逻辑 —— 加载哪个文件、选中哪个原子、
// 原子画多大、键朝哪个方向摆。不碰 OpenGL，也不碰 ImGui。
// 于是渲染层和 UI 层都能调它，而它们互相不知道对方存在。

#pragma once

#include "molecule.h"
#include "chemistry/element_database.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace scene {

// ---------- Element database（assets/data/elements.json）----------
// 路径走三级回退（CWD → exe 目录 → exe 上级），和分子文件、着色器用同一套解析。
bool loadElementDatabase(std::string* error);

// 按符号查元素，容错「大小写写错」（fe → Fe）。
// 不做完整的忽略大小写比较：元素符号只有 1–2 个字母，首字母大写 + 其余小写就够了。
const chemistry::ElementMeta* findElementLoose(const std::string& symbol);

// ---------- Crystal database（assets/data/crystals/index.json）----------
// 第 25 天：只读清单里列出的晶体，不扫目录（顺序确定，Web 上也不依赖 fs 遍历）。
bool loadCrystalDatabase(std::string* error);

// ---------- Transition database（assets/data/transitions.json）----------
// 第 26 天：多电子原子的示意跃迁表。类氢体系走 Rydberg，不查这份表。
bool loadTransitionDatabase(std::string* error);

// ---------- 分子 ----------
// 解析失败时不会破坏当前正在显示的分子的任何状态（先解析到临时对象）。
bool loadMoleculeFile(const std::string& path);

// 第 27 天：启动时打印分子的规模摘要（Loaded / atoms / bonds / elements / radius）。
// 从 main.cpp 搬出，格式逐字不变；窗口模式与后续 `--dump` 的终端输出一致可对照。
void printMoleculeSummary();

// 面板上的一行反馈。错误停留久一点，方便看清原因。
void setStatus(const std::string& msg, bool isError);

// 只取路径里的文件名部分（面板显示用）
std::string baseName(const std::string& path);

// 扩展名判断不区分大小写（Windows 上可能是 .MOL）
bool hasMoleculeExtension(const std::string& path);

// ---------- 几何 ----------
// 原子按当前渲染模式应该画多大（球棍 / 空间填充）
float displayRadius(const Atom& atom);

// 原子的世界坐标：模型坐标乘自动旋转矩阵
glm::vec3 atomWorldPos(const Atom& atom);

bool isSelected(int idx);

// 分子现在被四处「看别的物体」的功能临时隐藏：
//   轨道形状外壳 / 电子云 / 第 24 天的 3D 原子模型 / 第 25 天的离子晶体。
// 判断条件必须只有一份：拾取、标签、不透明渲染三处各写一遍，
// 早晚会出现「画面上没有原子、却能选中它」这种前后不一致的状态。
bool moleculeHidden();

// 把沿 +y 的圆柱摆到 a→b 方向（键的模型矩阵）
glm::mat4 makeBondModel(const glm::vec3& a, const glm::vec3& b);

std::vector<int> neighborsOf(const Molecule& mol, int index);
float            bondAngle(const Molecule& mol, int a, int mid, int b);

}   // namespace scene
