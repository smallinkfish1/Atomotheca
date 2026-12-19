// tests/test_chemistry.cpp
// 第 28 天：chemistry 数据层单测（schema v2 加载 / 校验 / 查询 / 分类推导）。
//
// 只依赖 src/chemistry/element_database.* 与 nlohmann/json；不链 glad / GLFW / ImGui，
// 无窗口、无显卡也能跑：
//
//   cmake --build build
//   ctest --test-dir build --output-on-failure
//
// 覆盖：
//   - elements.v2.json（D28 过渡版 10 条）可加载；字段值正确（O / He 缺失值）
//   - 输入解析 "O" / "o" / "8" -> 8；未知输入 -> 0
//   - exceptions 补丁可读（Cr / Cu）
//   - categoryOf 复现旧 schema 的分类字符串
//   - 坏数据被拒，报错定位到 elements[i].字段 / exceptions[Z][k].字段，且失败不破坏原数据

#include "check.h"

#include "chemistry/aufbau_order.h"
#include "chemistry/element_database.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{

std::string sourceAsset(const std::string& relative)
{
    return std::string(MV_SOURCE_DIR) + "/" + relative;
}

chemistry::ElementMeta syntheticMeta(int z, int period, int group, char block)
{
    chemistry::ElementMeta m;
    m.Z      = z;
    m.symbol = "Xx";
    m.period = period;
    m.group  = group;
    m.block  = block;
    return m;
}

} // namespace

int main()
{
    namespace fs = std::filesystem;

    const std::string validPath = sourceAsset("assets/data/elements.v2.json");

    // ============================================================
    //  1. 正常加载（D28 过渡数据：10 条）
    // ============================================================
    chemistry::ElementDatabase db;
    std::string error;
    const bool loaded = db.loadFromFile(validPath, &error);
    CHECK(loaded);
    if (!loaded)
    {
        std::cerr << "load error: " << error << "\n";
        TEST_MAIN_END();
    }
    CHECK_EQ(static_cast<int>(db.size()), 10);
    CHECK(!db.empty());

    // 按 Z 升序保存：H(1) 在最前，Cu(29) 在最后
    CHECK_EQ(db.elements().front().symbol, std::string("H"));
    CHECK_EQ(db.elements().back().symbol, std::string("Cu"));

    // ---- O：全部新字段 ----
    const chemistry::ElementMeta* oxygen = db.findBySymbol("O");
    CHECK(oxygen != nullptr);
    if (oxygen != nullptr)
    {
        CHECK_EQ(oxygen->Z, 8);
        CHECK_EQ(oxygen->nameEn, std::string("Oxygen"));
        CHECK(!oxygen->nameCn.empty());
        CHECK_EQ(oxygen->nameCn.size(), static_cast<std::size_t>(3));   // UTF-8 的单个汉字
        CHECK_EQ(oxygen->period, 2);
        CHECK_EQ(oxygen->group, 16);
        CHECK_EQ(oxygen->block, 'p');
        CHECK_EQ(oxygen->neutronCount, 8);
        CHECK_EQ(oxygen->massNumber(), 16);
        CHECK_NEAR(oxygen->atomicMass, 15.999, 1e-6);
        CHECK(oxygen->electronegativity.has_value());
        CHECK_NEAR(*oxygen->electronegativity, 3.44, 1e-4);
        CHECK(oxygen->covalentRadius.has_value());
        CHECK_NEAR(*oxygen->covalentRadius, 0.66, 1e-4);
        CHECK(oxygen->vdwRadius.has_value());
        CHECK_NEAR(*oxygen->vdwRadius, 1.52, 1e-4);
        CHECK(oxygen->commonOxidationStates == std::vector<int>({ -2, -1 }));
        CHECK_EQ(static_cast<int>(oxygen->commonIons.size()), 1);
        if (!oxygen->commonIons.empty())
        {
            CHECK_EQ(oxygen->commonIons[0].charge, -2);
            CHECK_NEAR(oxygen->commonIons[0].radiusPm, 140.0, 1e-9);
        }
    }

    // ---- He：电负性缺失解析为 nullopt，不是 0 ----
    const chemistry::ElementMeta* helium = db.findBySymbol("He");
    CHECK(helium != nullptr);
    if (helium != nullptr)
    {
        CHECK(!helium->electronegativity.has_value());
        CHECK(helium->covalentRadius.has_value());
        CHECK(helium->vdwRadius.has_value());
        CHECK(helium->commonOxidationStates.empty());
        CHECK(helium->commonIons.empty());
        CHECK_EQ(helium->group, 18);
        CHECK_EQ(helium->block, 's');
    }

    // ---- 查询接口 ----
    CHECK(db.findByZ(8) != nullptr);
    CHECK_EQ(db.findByZ(8)->symbol, std::string("O"));
    CHECK(db.findByZ(9) == nullptr);
    CHECK(db.findBySymbol("o") != nullptr);
    CHECK(db.findBySymbol("FE") != nullptr);
    CHECK(db.findBySymbol("fE") != nullptr);
    CHECK_EQ(db.findBySymbol("fe")->Z, 26);
    CHECK(db.findBySymbol("Xx") == nullptr);
    CHECK(db.findBySymbol("") == nullptr);

    // ---- parseInput：符号 / 小写 / 数字 ----
    CHECK_EQ(db.parseInput("O"), 8);
    CHECK_EQ(db.parseInput("o"), 8);
    CHECK_EQ(db.parseInput("8"), 8);
    CHECK_EQ(db.parseInput("Fe"), 26);
    CHECK_EQ(db.parseInput("fe"), 26);
    CHECK_EQ(db.parseInput("26"), 26);
    CHECK_EQ(db.parseInput("Xx"), 0);
    CHECK_EQ(db.parseInput("9"), 0);      // 9 号元素 F 不在 D28 的 10 条里
    CHECK_EQ(db.parseInput(""), 0);
    CHECK_EQ(db.parseInput("0"), 0);
    CHECK_EQ(db.parseInput("O8"), 0);

    // ---- 例外补丁 ----
    const std::vector<chemistry::ExceptionPatch>& crEx = db.exceptionsFor(24);
    CHECK_EQ(static_cast<int>(crEx.size()), 2);
    if (crEx.size() == 2)
    {
        CHECK_EQ(crEx[0].n, 3);
        CHECK_EQ(crEx[0].l, 2);
        CHECK_EQ(crEx[0].electrons, 5);
        CHECK_EQ(crEx[1].n, 4);
        CHECK_EQ(crEx[1].l, 0);
        CHECK_EQ(crEx[1].electrons, 1);
    }
    const std::vector<chemistry::ExceptionPatch>& cuEx = db.exceptionsFor(29);
    CHECK_EQ(static_cast<int>(cuEx.size()), 2);
    if (cuEx.size() == 2)
    {
        CHECK_EQ(cuEx[0].n, 3);
        CHECK_EQ(cuEx[0].l, 2);
        CHECK_EQ(cuEx[0].electrons, 10);
        CHECK_EQ(cuEx[1].n, 4);
        CHECK_EQ(cuEx[1].l, 0);
        CHECK_EQ(cuEx[1].electrons, 1);
    }
    CHECK(db.exceptionsFor(26).empty());   // Fe 无例外
    CHECK(db.exceptionsFor(0).empty());
    CHECK(db.exceptionsFor(999).empty());

    // ---- categoryOf：与旧 schema 的分类字符串一致 ----
    CHECK_EQ(db.categoryOf(*db.findBySymbol("H")), std::string("nonmetal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("He")), std::string("noble-gas"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("C")), std::string("nonmetal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("N")), std::string("nonmetal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("O")), std::string("nonmetal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("Na")), std::string("alkali-metal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("Cl")), std::string("halogen"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("Cr")), std::string("transition-metal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("Fe")), std::string("transition-metal"));
    CHECK_EQ(db.categoryOf(*db.findBySymbol("Cu")), std::string("transition-metal"));

    // 其它分类分支（合成元数据，不依赖数据文件里有没有该元素）
    CHECK_EQ(db.categoryOf(syntheticMeta(2, 1, 18, 's')), std::string("noble-gas"));
    CHECK_EQ(db.categoryOf(syntheticMeta(12, 3, 2, 's')), std::string("alkaline-earth-metal"));
    CHECK_EQ(db.categoryOf(syntheticMeta(13, 3, 13, 'p')), std::string("post-transition-metal"));
    CHECK_EQ(db.categoryOf(syntheticMeta(5, 2, 13, 'p')), std::string("metalloid"));
    CHECK_EQ(db.categoryOf(syntheticMeta(14, 3, 14, 'p')), std::string("metalloid"));
    CHECK_EQ(db.categoryOf(syntheticMeta(34, 4, 16, 'p')), std::string("nonmetal"));
    CHECK_EQ(db.categoryOf(syntheticMeta(53, 5, 17, 'p')), std::string("halogen"));
    CHECK_EQ(db.categoryOf(syntheticMeta(58, 6, 3, 'f')), std::string("lanthanide"));
    CHECK_EQ(db.categoryOf(syntheticMeta(92, 7, 3, 'f')), std::string("actinide"));

    // ============================================================
    //  2. 坏数据：拒绝并定位字段 / 下标；失败不破坏已有数据
    // ============================================================
    nlohmann::json base;
    {
        std::ifstream in(validPath);
        in >> base;
    }

    const fs::path tempDir  = fs::temp_directory_path() / "mv-chemistry-test";
    const fs::path tempFile = tempDir / "bad.json";
    fs::create_directories(tempDir);

    const auto expectReject = [&](const nlohmann::json& doc,
                                  const std::string& needle,
                                  const char* label)
    {
        {
            std::ofstream out(tempFile);
            out << doc.dump(2);
        }
        chemistry::ElementDatabase target;
        std::string seedError;
        const bool seeded = target.loadFromFile(validPath, &seedError);
        CHECK(seeded);
        std::string err;
        const bool ok = target.loadFromFile(tempFile.string(), &err);
        CHECK(!ok);
        CHECK_CONTAINS(err, needle);
        // 失败时数据库保持加载前的 10 条，不能被写坏一半
        CHECK_EQ(static_cast<int>(target.size()), 10);
        if (ok) std::cerr << label << ": bad data was accepted\n";
    };

    // 2.1 重复 Z（复制 H 这一条覆盖 He；placement 自身合法，才会走到重复检查）
    {
        nlohmann::json doc = base;
        doc["elements"][1] = doc["elements"][0];
        expectReject(doc, "elements[1].Z", "duplicate Z");
    }
    // 2.2 group = 19
    {
        nlohmann::json doc = base;
        doc["elements"][4]["group"] = 19;
        expectReject(doc, "elements[4].group", "group 19");
    }
    // 2.3 electronegativity 写成字符串
    {
        nlohmann::json doc = base;
        doc["elements"][4]["electronegativity"] = "3.44";
        expectReject(doc, "elements[4].electronegativity", "string electronegativity");
    }
    // 2.4 缺 schemaVersion
    {
        nlohmann::json doc = base;
        doc.erase("schemaVersion");
        expectReject(doc, "schemaVersion", "missing schemaVersion");
    }
    // 2.5 schemaVersion 不是 2
    {
        nlohmann::json doc = base;
        doc["schemaVersion"] = 1;
        expectReject(doc, "schemaVersion", "wrong schemaVersion");
    }
    // 2.6 block 与 group 矛盾
    {
        nlohmann::json doc = base;
        doc["elements"][4]["block"] = "d";
        expectReject(doc, "elements[4].block", "block/group conflict");
    }
    // 2.7 缺 neutron_count（不能悄悄当 0）
    {
        nlohmann::json doc = base;
        doc["elements"][0].erase("neutron_count");
        expectReject(doc, "elements[0].neutron_count", "missing neutron_count");
    }
    // 2.8 例外电子数超过容量（3d 容量 10）
    {
        nlohmann::json doc = base;
        doc["exceptions"]["24"][0]["electrons"] = 99;
        expectReject(doc, "exceptions[24][0].electrons", "exception electrons over capacity");
    }
    // 2.9 例外指向不存在的元素
    {
        nlohmann::json doc = base;
        doc["exceptions"]["25"] = nlohmann::json::array();
        expectReject(doc, "exceptions[25]", "exception for missing element");
    }
    // 2.10 氧化态不递增（重复值）
    {
        nlohmann::json doc = base;
        doc["elements"][0]["common_oxidation_states"] = nlohmann::json::array({ 1, 1 });
        expectReject(doc, "elements[0].common_oxidation_states", "non-increasing oxidation states");
    }
    // 2.11 缺 cpk_color
    {
        nlohmann::json doc = base;
        doc["elements"][0].erase("cpk_color");
        expectReject(doc, "elements[0].cpk_color", "missing cpk_color");
    }
    // 2.12 重复 symbol
    {
        nlohmann::json doc = base;
        doc["elements"][1]["symbol"] = "H";
        expectReject(doc, "elements[1].symbol", "duplicate symbol");
    }

    // 2.13 不存在的文件：加载失败，错误包含路径
    {
        chemistry::ElementDatabase target;
        std::string err;
        CHECK(!target.loadFromFile((tempDir / "no-such-file.json").string(), &err));
        CHECK_CONTAINS(err, "no-such-file.json");
        CHECK(target.empty());
    }

    // 2.14 错误可传 nullptr
    {
        chemistry::ElementDatabase target;
        CHECK(target.loadFromFile(validPath, nullptr));
        CHECK_EQ(static_cast<int>(target.size()), 10);
    }

    fs::remove_all(tempDir);

    // ============================================================
    //  3. Aufbau 顺序（第 29 天）：顺序由规则生成，不手写
    // ============================================================
    {
        const std::vector<chemistry::Subshell>& order = chemistry::aufbauSubshells();
        CHECK_EQ(static_cast<int>(order.size()), 19);

        // 前 10 项固定为 1s 2s 2p 3s 3p 4s 3d 4p 5s 4d
        const int expectedN[10] = { 1, 2, 2, 3, 3, 4, 3, 4, 5, 4 };
        const int expectedL[10] = { 0, 0, 1, 0, 1, 0, 2, 1, 0, 2 };
        for (int i = 0; i < 10; ++i)
        {
            CHECK_EQ(order[i].n, expectedN[i]);
            CHECK_EQ(order[i].l, expectedL[i]);
        }

        int sumCapacity = 0;
        for (int i = 0; i < 19; ++i)
        {
            CHECK_EQ(order[i].rank, i);
            CHECK_EQ(order[i].capacity(), chemistry::capacityOfL(order[i].l));
            sumCapacity += order[i].capacity();
            if (i > 0)
            {
                const chemistry::Subshell& a = order[i - 1];
                const chemistry::Subshell& b = order[i];
                const bool sorted = (a.n + a.l < b.n + b.l) ||
                                    (a.n + a.l == b.n + b.l &&
                                     (a.n < b.n || (a.n == b.n && a.l < b.l)));
                CHECK(sorted);
            }
        }
        CHECK_EQ(sumCapacity, 118);

        int rank4s = -1;
        int rank3d = -1;
        for (const chemistry::Subshell& s : order)
        {
            if (s.n == 4 && s.l == 0) rank4s = s.rank;
            if (s.n == 3 && s.l == 2) rank3d = s.rank;
        }
        CHECK(rank4s >= 0);
        CHECK(rank3d >= 0);
        CHECK(rank4s < rank3d);

        // 末项 7p，容量 6 正好收满 118
        CHECK_EQ(order.back().n, 7);
        CHECK_EQ(order.back().l, 1);

        // 连续 1000 次调用返回同一地址（函数内静态缓存，不重新分配）
        const chemistry::Subshell* addr = order.data();
        bool sameAddress = true;
        for (int i = 0; i < 1000; ++i)
        {
            if (chemistry::aufbauSubshells().data() != addr)
            {
                sameAddress = false;
                break;
            }
        }
        CHECK(sameAddress);
        CHECK(&chemistry::aufbauSubshells() == &chemistry::aufbauSubshells());

        // 容量辅助函数
        CHECK_EQ(chemistry::capacityOfL(0), 2);
        CHECK_EQ(chemistry::capacityOfL(1), 6);
        CHECK_EQ(chemistry::capacityOfL(2), 10);
        CHECK_EQ(chemistry::capacityOfL(3), 14);
        CHECK_EQ(chemistry::capacityOfL(-1), 0);
        CHECK_EQ(chemistry::shellCapacity(1), 2);
        CHECK_EQ(chemistry::shellCapacity(2), 8);
        CHECK_EQ(chemistry::shellCapacity(3), 18);
        CHECK_EQ(chemistry::shellCapacity(7), 98);
        CHECK_EQ(chemistry::shellCapacity(0), 0);
    }

    TEST_MAIN_END();
}
