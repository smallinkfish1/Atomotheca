// src/data/crystal_loader.h
// 第 25 天：晶体数据文件（assets/data/crystals/*.json）的读取与校验。
//
// 第 25 天是**最小版**：只读正交晶格（三个轴两两垂直），只校验
// 「能不能安全地拿去算距离」，不做对称性检查、不做原子占位冲突检查。
// 第 28 天在同一个文件上加角度字段（α/β/γ）与归一化，不重写。
//
// 为什么数据库要读一份 index.json，而不是扫目录：
//   1. 顺序确定 —— 面板下拉框的顺序、`--dump-crystal` 的默认值都不该取决于
//      文件系统的遍历顺序；
//   2. Web（Emscripten 的 MEMFS）上 directory_iterator 的行为不如桌面可靠，
//      而这一层将来要被同一份 wasm 复用；
//   3. 加一个晶体 = 加一行，比「把文件塞进目录就生效」更容易看出改了什么。
//
// 本层不 include orbital（data → 无），所以「元素符号是否存在」不在这里校验 ——
// 那需要元素数据库，归 scene/ionic_scene.cpp。

#pragma once

#include "data/crystal.h"

#include <cstddef>
#include <string>
#include <vector>

namespace data
{

// 解析单个晶体文件。失败时 *out 不被修改（先解析到临时对象，成功才赋值）。
// 错误信息带下标，例如：sites[3] 的 frac 必须在 [0, 1] 内（现在是 1.2）
bool loadCrystalFile(const std::string& path, Crystal* out, std::string* error);

class CrystalDatabase
{
public:
    // 读 index.json，再按里面的清单逐个加载（清单里的路径相对于 index.json 所在目录）。
    bool loadFromIndex(const std::string& indexPath, std::string* error);

    void clear();

    // 按短名查（忽略大小写：命令行写 NaCl / nacl 都行）。
    const Crystal* find(const std::string& name) const;

    const std::vector<Crystal>& crystals() const { return crystals_; }
    std::size_t                 size()     const { return crystals_.size(); }
    bool                        empty()    const { return crystals_.empty(); }

private:
    std::vector<Crystal> crystals_;
};

} // namespace data
