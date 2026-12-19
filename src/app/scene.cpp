// src/app/scene.cpp
// 第 21 天：从 main.cpp 原样搬过来的应用层逻辑，行为一行没改。

#include "app/scene.h"

#include "app/app_state.h"
#include "app/camera.h"
#include "molfile.h"
#include "path_utils.h"

// GLFW_INCLUDE_NONE：这个文件不碰 OpenGL，禁止 glfw3.h 顺手把 GL 头拉进来
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <map>

namespace scene {

bool loadElementDatabase(std::string* error)
{
    const std::string path = pathutil::resolveResource("assets/data/elements.json");
    if (path.empty())
    {
        *error = "cannot find assets/data/elements.json "
                 "(tried: working directory / executable directory / parent of executable directory)";
        return false;
    }
    return g_elements.loadFromFile(path, error);
}

bool loadCrystalDatabase(std::string* error)
{
    const std::string path =
        pathutil::resolveResource("assets/data/crystals/index.json");
    if (path.empty())
    {
        *error = "cannot find assets/data/crystals/index.json "
                 "(tried: working directory / executable directory / parent of executable directory)";
        return false;
    }
    return g_crystals.loadFromIndex(path, error);
}

bool loadTransitionDatabase(std::string* error)
{
    const std::string path = pathutil::resolveResource("assets/data/transitions.json");
    if (path.empty())
    {
        *error = "cannot find assets/data/transitions.json "
                 "(tried: working directory / executable directory / parent of executable directory)";
        return false;
    }
    return g_transitions.loadFromFile(path, error);
}

const orbital::Element* findElementLoose(const std::string& symbol)
{
    const orbital::Element* element = g_elements.find(symbol);
    if (element != nullptr) return element;

    std::string fixed = symbol;
    if (!fixed.empty())
    {
        for (char& c : fixed)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        fixed[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(fixed[0])));
    }
    return g_elements.find(fixed);
}

void setStatus(const std::string& msg, bool isError)
{
    g_app.statusMsg     = msg;
    g_app.statusIsError = isError;
    g_app.statusTime    = glfwGetTime() + (isError ? 12.0 : 5.0);
}

// 第 27 天：从 main.cpp 搬出的启动摘要，输出逐字不变。
void printMoleculeSummary()
{
    std::cout << "Loaded: " << g_app.fileName << std::endl;
    std::cout << "  atoms: " << g_app.molecule.atoms.size()
              << ", bonds: " << g_app.molecule.bonds.size() << std::endl;
    std::cout << "  elements: ";
    for (const auto& el : g_app.elements) std::cout << el << " ";
    std::cout << std::endl;
    std::cout << "  molecule radius: " << g_app.molR
              << ", camera distance: " << g_radius << std::endl;
}

std::string baseName(const std::string& path)
{
    const std::size_t slash = path.find_last_of("/\\");
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

bool loadMoleculeFile(const std::string& path)
{
    // 先解析到临时对象：失败时不会破坏当前正在显示的分子的任何状态
    Molecule m;
    if (!molfile::loadMolecule(path, m) || m.atoms.empty())
    {
        // 面板上的提示一律英文：ImGui 默认字体只有 ASCII，中文会渲染成「????」
        // （第 23 天在有显卡的机器上第一次真机截图时才发现）。
        // 中文留给终端输出与注释 —— 那两处不受字体限制。
        setStatus("Cannot load " + baseName(path) + " (unsupported format or corrupt file)", true);
        std::cerr << "[error] load failed: " << path << std::endl;
        return false;
    }

    g_app.molecule = std::move(m);
    g_app.filePath = path;

    // 只保留文件名，用于面板显示
    g_app.fileName = baseName(path);

    // 统计元素
    g_app.elements.clear();
    {
        std::map<std::string, int> counts;
        for (const auto& a : g_app.molecule.atoms)
            counts[a.element]++;
        for (const auto& kv : counts)
            g_app.elements.push_back(kv.first);
    }

    // 自动相机距离
    g_app.molR = molfile::moleculeRadius(g_app.molecule);
    if (g_app.molR < 0.1f) g_app.molR = 1.0f;

    camera::fitToRadius(g_app.molR);

    // 选中下标是旧分子的，必须清掉，否则新分子原子更少时会越界
    g_selected.clear();

    setStatus("Loaded " + g_app.fileName + " (" +
              std::to_string(g_app.molecule.atoms.size()) + " atoms, " +
              std::to_string(g_app.molecule.bonds.size()) + " bonds)", false);

    return true;
}

bool hasMoleculeExtension(const std::string& path)
{
    const std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos || dot + 1 >= path.size())
        return false;

    std::string ext = path.substr(dot + 1);
    for (char& c : ext)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    return ext == "mol" || ext == "pdb";
}

float displayRadius(const Atom& atom)
{
    ElementStyle st = getElementStyle(atom.element);
    return (g_ui.renderMode == 0)
               ? st.ballRadius * g_ui.ballScale
               : st.vdwRadius  * g_ui.vdwScale;
}

glm::vec3 atomWorldPos(const Atom& atom)
{
    return glm::vec3(g_spinMatrix * glm::vec4(atom.position, 1.0f));
}

bool isSelected(int idx)
{
    return std::find(g_selected.begin(), g_selected.end(), idx) != g_selected.end();
}

bool moleculeHidden()
{
    // 第 24 天加上第三条：3D 原子模型和分子都摆在原点、尺寸同一量级，
    // 同时画只会看到一堆互相穿插的球。切到原子模型就等于「换了个物体在看」。
    // 第 25 天的离子晶体同理（第四条）。
    return (g_orbital.visible && g_orbital.hideMolecule) ||
           (g_cloud.visible   && g_cloud.hideMolecule) ||
           g_atom.atomModelActive() ||
           ionicActive();
}

glm::mat4 makeBondModel(const glm::vec3& a, const glm::vec3& b)
{
    const glm::vec3 mid = (a + b) * 0.5f;
    const glm::vec3 dir = b - a;
    const float     len = glm::length(dir);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, mid);

    if (len > 1e-6f)
    {
        const glm::vec3 from = glm::vec3(0.0f, 1.0f, 0.0f);
        const glm::vec3 to   = glm::normalize(dir);

        const float     cosAngle = glm::clamp(glm::dot(from, to), -1.0f, 1.0f);
        const float     angle    = std::acos(cosAngle);
        const glm::vec3 axis     = glm::cross(from, to);

        if (glm::length(axis) < 1e-6f)
        {
            // 正好反向：任意一个垂直轴转 180° 即可（这里用 x 轴）
            if (cosAngle <= 0.0f)
                model = glm::rotate(model, 3.14159265f, glm::vec3(1.0f, 0.0f, 0.0f));
        }
        else
        {
            model = glm::rotate(model, angle, glm::normalize(axis));
        }
    }

    model = glm::scale(model, glm::vec3(1.0f, len, 1.0f));
    return model;
}

std::vector<int> neighborsOf(const Molecule& mol, int index)
{
    std::vector<int> result;
    for (const auto& b : mol.bonds)
    {
        if (b.a == index)      result.push_back(b.b);
        else if (b.b == index) result.push_back(b.a);
    }
    return result;
}

float bondAngle(const Molecule& mol, int a, int mid, int b)
{
    const glm::vec3 v1 = mol.atoms[a].position - mol.atoms[mid].position;
    const glm::vec3 v2 = mol.atoms[b].position - mol.atoms[mid].position;

    const float len1 = glm::length(v1);
    const float len2 = glm::length(v2);
    if (len1 < 1e-6f || len2 < 1e-6f) return 0.0f;

    const float c = glm::clamp(glm::dot(v1 / len1, v2 / len2), -1.0f, 1.0f);
    return glm::degrees(std::acos(c));
}

}   // namespace scene
