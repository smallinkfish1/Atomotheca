// tests/test_crystal.cpp
// 第 27 天：晶体数据层（data/crystal.* + crystal_loader.*）的单测。
//
// 只依赖 data/ 层的纯数学与 JSON 解析 —— 不链 glad / glfw / imgui，
// 也不依赖元素数据库（「元素符号是否存在」由 scene/ionic_scene 校验，不在这里测）。
//
// 覆盖的验收项（plan2 D27）：
//   - NaCl 位点数 8（4 个 Na+ + 4 个 Cl-）
//   - Na–Cl 最近距离 282 pm、周期边界下配位数 6
//   - replicate：1 次 = 8，2 次 = 64（2×2×2）
//   - 立方（正交）loader 拒绝 frac = 1.2，报错定位到 sites[k]

#include "check.h"

#include "data/crystal.h"
#include "data/crystal_loader.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{

std::string sourceAsset(const std::string& relative)
{
    return std::string(MV_SOURCE_DIR) + "/" + relative;
}

std::string readTextFile(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

} // namespace

int main()
{
    // ============================================================
    //  1. index.json -> NaCl
    // ============================================================
    data::CrystalDatabase db;
    std::string error;
    const bool loaded = db.loadFromIndex(sourceAsset("assets/data/crystals/index.json"), &error);
    CHECK(loaded);
    if (!loaded)
    {
        std::cerr << "load error: " << error << "\n";
        TEST_MAIN_END();
    }
    CHECK_EQ(static_cast<int>(db.size()), 1);

    const data::Crystal* nacl = db.find("nacl");
    CHECK(nacl != nullptr);
    if (nacl != nullptr)
    {
        // NaCl 位点数 8：4 个 Na+ + 4 个 Cl-
        CHECK_EQ(static_cast<int>(nacl->sites.size()), 8);
        int naCount = 0;
        int clCount = 0;
        for (const data::CrystalSite& site : nacl->sites)
        {
            if (site.element == "Na" && site.charge == 1)  ++naCount;
            if (site.element == "Cl" && site.charge == -1) ++clCount;
            // 分数坐标必须在 [0, 1]
            CHECK(site.frac.x >= 0.0 && site.frac.x <= 1.0);
            CHECK(site.frac.y >= 0.0 && site.frac.y <= 1.0);
            CHECK(site.frac.z >= 0.0 && site.frac.z <= 1.0);
        }
        CHECK_EQ(naCount, 4);
        CHECK_EQ(clCount, 4);

        // 立方（正交）晶格
        CHECK(data::isOrthogonal(*nacl));

        // 周期边界近邻：Na–Cl 最近距离 282 pm（a/2），配位数 6
        const std::vector<data::NeighborShell> shells = data::neighborShells(*nacl, 0, 3);
        CHECK(shells.size() == 3);
        if (!shells.empty())
        {
            CHECK_NEAR(shells[0].distancePm, 282.0, 0.5);
            CHECK_EQ(shells[0].count, 6);
            // 第一壳层只有 Cl-（Na+ 在原点，最近的是 6 个面心 Cl-）
            CHECK_EQ(static_cast<int>(shells[0].kinds.size()), 1);
            if (!shells[0].kinds.empty())
            {
                CHECK_EQ(shells[0].kinds[0].element, std::string("Cl"));
                CHECK_EQ(shells[0].kinds[0].charge, -1);
                CHECK_EQ(shells[0].kinds[0].count, 6);
            }
        }
        // 第二壳层：12 个同名的 Na+（a/√2 ≈ 398.8 pm）
        if (shells.size() >= 2)
        {
            CHECK_NEAR(shells[1].distancePm, 564.0 / std::sqrt(2.0), 0.5);
            CHECK_EQ(shells[1].count, 12);
        }

        // replicate：1 次 = 8 个位点；2×2×2 = 64 个（D25 的 64 球）
        CHECK_EQ(static_cast<int>(data::replicate(*nacl, 1).size()), 8);
        CHECK_EQ(static_cast<int>(data::replicate(*nacl, 2).size()), 64);
    }

    // ============================================================
    //  2. 坏数据：frac = 1.2 必须被拒（误差要定位到 sites[k]）
    // ============================================================
    {
        std::string text = readTextFile(sourceAsset("assets/data/crystals/nacl.json"));
        const std::string marker = "\"frac\": [0.0, 0.0, 0.0]";
        const std::size_t pos = text.find(marker);
        CHECK(pos != std::string::npos);
        if (pos != std::string::npos)
        {
            text.replace(pos, marker.size(), "\"frac\": [1.2, 0.0, 0.0]");

            const std::filesystem::path bad =
                std::filesystem::temp_directory_path() / "mv_test_nacl_bad_frac.json";
            {
                std::ofstream out(bad, std::ios::binary | std::ios::trunc);
                out << text;
            }

            data::Crystal parsed;
            std::string badError;
            const bool ok = data::loadCrystalFile(bad.string(), &parsed, &badError);
            CHECK(!ok);
            CHECK_CONTAINS(badError, "sites[");
            CHECK_CONTAINS(badError, "frac");
            CHECK_CONTAINS(badError, "1.2");
            // 失败时不改动输出参数
            CHECK(parsed.sites.empty());

            std::error_code ignored;
            std::filesystem::remove(bad, ignored);
        }
    }

    TEST_MAIN_END();
}
