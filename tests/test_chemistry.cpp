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
//   - elements.json（schema v2，D32 起完整 118 条）可加载；字段值正确（O / He 缺失值）
//   - 输入解析 "O" / "o" / "8" -> 8；未知输入 -> 0
//   - exceptions 补丁可读（Cr / Cu）
//   - categoryOf 复现旧 schema 的分类字符串
//   - 坏数据被拒，报错定位到 elements[i].字段 / exceptions[Z][k].字段，且失败不破坏原数据

#include "check.h"

#include "chemistry/aufbau_order.h"
#include "chemistry/electron_config.h"
#include "chemistry/element_database.h"
#include "ui/periodic_table_layout.h"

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

    const std::string validPath = sourceAsset("assets/data/elements.json");

    // ============================================================
    //  1. 正常加载（完整 118 个元素，D32 数据）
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
    CHECK_EQ(static_cast<int>(db.size()), 118);
    CHECK(!db.empty());

    // 按 Z 升序保存：H(1) 在最前，Og(118) 在最后
    CHECK_EQ(db.elements().front().symbol, std::string("H"));
    CHECK_EQ(db.elements().back().symbol, std::string("Og"));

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
    CHECK(db.findByZ(9) != nullptr);
    CHECK_EQ(db.findByZ(9)->symbol, std::string("F"));
    CHECK(db.findByZ(119) == nullptr);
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
    CHECK_EQ(db.parseInput("9"), 9);      // D32 起完整 1..118，9 号是 F
    CHECK_EQ(db.parseInput("118"), 118);
    CHECK_EQ(db.parseInput("119"), 0);
    CHECK_EQ(db.parseInput("Og"), 118);
    CHECK_EQ(db.parseInput("og"), 118);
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
        CHECK_EQ(static_cast<int>(target.size()), 118);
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
    // 2.9 例外键越界（119 不在 1..118 内）
    {
        nlohmann::json doc = base;
        doc["exceptions"]["119"] = nlohmann::json::array();
        expectReject(doc, "exceptions[119]", "out of range");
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
        CHECK_EQ(static_cast<int>(target.size()), 118);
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

    // ============================================================
    //  4. 电子排布：填充 + 例外补丁 + 壳层汇总（第 30 天）
    // ============================================================
    {
        const chemistry::ElectronConfigEngine engine(db);

        // 辅助：按 (n,l) 找亚层电子数，找不到返回 -1
        const auto electronsOf = [](const chemistry::ElectronConfigResult& r, int n, int l) -> int
        {
            for (const chemistry::SubshellResult& item : r.subshells)
            {
                if (item.key.n == n && item.key.l == l) return item.electrons;
            }
            return -1;
        };
        const auto shellVector = [](const chemistry::ElectronConfigResult& r) -> std::vector<int>
        {
            std::vector<int> out;
            for (int n = 1; n <= 7; ++n)
                out.push_back(r.shellElectrons[static_cast<std::size_t>(n)]);
            return out;
        };
        const auto ranksAscending = [](const chemistry::ElectronConfigResult& r) -> bool
        {
            for (std::size_t i = 1; i < r.subshells.size(); ++i)
                if (r.subshells[i - 1].key.rank >= r.subshells[i].key.rank) return false;
            return true;
        };

        // ---- O / 8 / "o" 走同一个结果 ----
        const chemistry::ElectronConfigResult oxygenResult = engine.compute("O");
        CHECK(oxygenResult.valid);
        CHECK_EQ(oxygenResult.totalElectrons, 8);
        CHECK_EQ(oxygenResult.meta.Z, 8);
        CHECK_EQ(oxygenResult.meta.symbol, std::string("O"));
        CHECK(shellVector(oxygenResult) == std::vector<int>({ 2, 6, 0, 0, 0, 0, 0 }));
        CHECK_EQ(static_cast<int>(oxygenResult.subshells.size()), 3);
        CHECK_EQ(electronsOf(oxygenResult, 1, 0), 2);
        CHECK_EQ(electronsOf(oxygenResult, 2, 0), 2);
        CHECK_EQ(electronsOf(oxygenResult, 2, 1), 4);
        CHECK(ranksAscending(oxygenResult));
        for (const chemistry::SubshellResult& item : oxygenResult.subshells)
        {
            CHECK(item.electrons > 0);
            CHECK(item.key.capacity() >= item.electrons);
        }
        {
            const chemistry::ElectronConfigResult byZ = engine.compute("8");
            const chemistry::ElectronConfigResult lower = engine.compute("o");
            CHECK(byZ.valid && lower.valid);
            CHECK_EQ(byZ.totalElectrons, 8);
            CHECK(shellVector(lower) == shellVector(oxygenResult));
        }

        // ---- Fe：无例外，全按 Aufbau ----
        const chemistry::ElectronConfigResult iron = engine.compute("Fe");
        CHECK(iron.valid);
        CHECK_EQ(iron.totalElectrons, 26);
        CHECK(shellVector(iron) == std::vector<int>({ 2, 8, 14, 2, 0, 0, 0 }));
        CHECK_EQ(static_cast<int>(iron.subshells.size()), 7);
        CHECK_EQ(electronsOf(iron, 3, 2), 6);
        CHECK_EQ(electronsOf(iron, 4, 0), 2);
        CHECK(ranksAscending(iron));
        // 4s 的 rank 小于 3d：subshells 列表里 4s 排在 3d 前面
        {
            int rankOf4s = -1;
            int rankOf3d = -1;
            for (std::size_t i = 0; i < iron.subshells.size(); ++i)
            {
                if (iron.subshells[i].key.n == 4 && iron.subshells[i].key.l == 0)
                    rankOf4s = static_cast<int>(i);
                if (iron.subshells[i].key.n == 3 && iron.subshells[i].key.l == 2)
                    rankOf3d = static_cast<int>(i);
            }
            CHECK(rankOf4s >= 0 && rankOf3d >= 0);
            CHECK(rankOf4s < rankOf3d);
        }

        // ---- Cr：例外补丁 3d5 4s1 ----
        const chemistry::ElectronConfigResult chromium = engine.compute("Cr");
        CHECK(chromium.valid);
        CHECK_EQ(chromium.totalElectrons, 24);
        CHECK(shellVector(chromium) == std::vector<int>({ 2, 8, 13, 1, 0, 0, 0 }));
        CHECK_EQ(electronsOf(chromium, 3, 2), 5);
        CHECK_EQ(electronsOf(chromium, 4, 0), 1);

        // ---- Cu：例外补丁 3d10 4s1 ----
        const chemistry::ElectronConfigResult copper = engine.compute("Cu");
        CHECK(copper.valid);
        CHECK_EQ(copper.totalElectrons, 29);
        CHECK(shellVector(copper) == std::vector<int>({ 2, 8, 18, 1, 0, 0, 0 }));
        CHECK_EQ(electronsOf(copper, 3, 2), 10);
        CHECK_EQ(electronsOf(copper, 4, 0), 1);

        // ---- 其余代表元素（无例外）----
        CHECK(shellVector(engine.compute("He")) == std::vector<int>({ 2, 0, 0, 0, 0, 0, 0 }));
        CHECK(shellVector(engine.compute("C")) == std::vector<int>({ 2, 4, 0, 0, 0, 0, 0 }));
        CHECK(shellVector(engine.compute("N")) == std::vector<int>({ 2, 5, 0, 0, 0, 0, 0 }));
        CHECK(shellVector(engine.compute("Na")) == std::vector<int>({ 2, 8, 1, 0, 0, 0, 0 }));
        CHECK(shellVector(engine.compute("Cl")) == std::vector<int>({ 2, 8, 7, 0, 0, 0, 0 }));

        // ---- 未知元素 / 越界 Z：invalid 且不崩 ----
        {
            const chemistry::ElectronConfigResult unknown = engine.compute("Xx");
            CHECK(!unknown.valid);
            CHECK_CONTAINS(unknown.error, "unknown element: Xx");
            CHECK(!unknown.subshells.size());

            const chemistry::ElectronConfigResult missing = engine.compute("119");
            CHECK(!missing.valid);
            CHECK_CONTAINS(missing.error, "unknown element: 119");

            const chemistry::ElectronConfigResult emptyInput = engine.compute("");
            CHECK(!emptyInput.valid);
            CHECK(!emptyInput.error.empty());

            const chemistry::ElectronConfigResult badZ = engine.computeByZ(0);
            CHECK(!badZ.valid);
            CHECK_CONTAINS(badZ.error, "unknown element: 0");
            const chemistry::ElectronConfigResult hugeZ = engine.computeByZ(999);
            CHECK(!hugeZ.valid);
            CHECK_CONTAINS(hugeZ.error, "unknown element: 999");
        }

        // ---- computeElectronConfig：依赖 activeDatabase() ----
        {
            const chemistry::ElectronConfigResult noActive = chemistry::computeElectronConfig("O");
            CHECK(!noActive.valid);
            CHECK_CONTAINS(noActive.error, "no active element database");

            chemistry::setActiveDatabase(&db);
            const chemistry::ElectronConfigResult activeO = chemistry::computeElectronConfig("O");
            chemistry::setActiveDatabase(nullptr);
            CHECK(activeO.valid);
            CHECK_EQ(activeO.totalElectrons, 8);
        }

        // ---- 数据错误可复现：Cr 的 3d 写成 6（总数 25）----
        const fs::path errDir  = fs::temp_directory_path() / "mv-chemistry-test-d30";
        const fs::path errFile = errDir / "bad-exception.json";
        fs::create_directories(errDir);
        {
            nlohmann::json doc = base;
            doc["exceptions"]["24"][0]["electrons"] = 6;
            {
                std::ofstream out(errFile);
                out << doc.dump(2);
            }
            chemistry::ElementDatabase mutated;
            std::string loadError;
            CHECK(mutated.loadFromFile(errFile.string(), &loadError));
            const chemistry::ElectronConfigResult bad = chemistry::ElectronConfigEngine(mutated).compute("Cr");
            CHECK(!bad.valid);
            CHECK_CONTAINS(bad.error, "total 25 != 24");
        }
        // 补丁指向不存在的 Aufbau 亚层（7f 不在 19 个亚层里）
        {
            nlohmann::json doc = base;
            doc["exceptions"]["24"].push_back({ { "n", 7 }, { "l", 3 }, { "electrons", 0 } });
            {
                std::ofstream out(errFile);
                out << doc.dump(2);
            }
            chemistry::ElementDatabase mutated;
            std::string loadError;
            CHECK(mutated.loadFromFile(errFile.string(), &loadError));
            const chemistry::ElectronConfigResult bad = chemistry::ElectronConfigEngine(mutated).compute("Cr");
            CHECK(!bad.valid);
            CHECK_CONTAINS(bad.error, "exception patch 7f matches no Aufbau subshell");
        }
        fs::remove_all(errDir);
    }

    // ============================================================
    //  5. 轨道展开（泡利 + 洪特）与 ASCII 排布式（第 31 天）
    // ============================================================
    {
        const chemistry::ElectronConfigEngine engine(db);

        const auto arrowsOf = [](const chemistry::SubshellResult& item) -> std::string
        {
            std::string out;
            for (std::size_t k = 0; k < item.orbitals.size(); ++k)
            {
                if (k > 0) out.push_back(' ');
                const chemistry::OrbitalState& o = item.orbitals[k];
                if (o.spinUp && o.spinDown) out += "ud";
                else if (o.spinUp) out += "u";
                else if (o.spinDown) out += "d";
                else out += "--";
            }
            return out;
        };
        const auto subshellOf = [](const chemistry::ElectronConfigResult& r, int n, int l) -> const chemistry::SubshellResult*
        {
            for (const chemistry::SubshellResult& item : r.subshells)
                if (item.key.n == n && item.key.l == l) return &item;
            return nullptr;
        };

        // ---- O：1s2 2s2 2p4；2p 三个轨道依次 ud、u、u ----
        const chemistry::ElectronConfigResult oxygen = engine.compute("O");
        CHECK(oxygen.valid);
        CHECK_EQ(oxygen.configText, std::string("1s2 2s2 2p4"));
        CHECK_EQ(oxygen.configAscii, oxygen.configText);
        if (const chemistry::SubshellResult* p = subshellOf(oxygen, 2, 1))
        {
            CHECK_EQ(static_cast<int>(p->orbitals.size()), 3);
            CHECK_EQ(arrowsOf(*p), std::string("ud u u"));
            CHECK_EQ(p->orbitals[0].ml, -1);
            CHECK_EQ(p->orbitals[1].ml, 0);
            CHECK_EQ(p->orbitals[2].ml, 1);
        }
        else
        {
            CHECK(false);
        }

        // ---- Fe：1s2 2s2 2p6 3s2 3p6 3d6 4s2；3d 为 ud u u u u，4s 为 ud ----
        const chemistry::ElectronConfigResult iron = engine.compute("Fe");
        CHECK(iron.valid);
        CHECK_EQ(iron.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6 4s2"));
        CHECK_EQ(iron.configAscii, iron.configText);
        if (const chemistry::SubshellResult* d = subshellOf(iron, 3, 2))
        {
            CHECK_EQ(static_cast<int>(d->orbitals.size()), 5);
            CHECK_EQ(arrowsOf(*d), std::string("ud u u u u"));
            CHECK_EQ(d->orbitals.front().ml, -2);
            CHECK_EQ(d->orbitals.back().ml, 2);
        }
        else
        {
            CHECK(false);
        }
        if (const chemistry::SubshellResult* s = subshellOf(iron, 4, 0))
            CHECK_EQ(arrowsOf(*s), std::string("ud"));
        else
            CHECK(false);
        // 字符串按 n 排（3d 在 4s 前），subshells 按 rank 排（4s 在 3d 前）
        {
            const std::size_t pos3d = iron.configText.find("3d6");
            const std::size_t pos4s = iron.configText.find("4s2");
            CHECK(pos3d != std::string::npos);
            CHECK(pos4s != std::string::npos);
            CHECK(pos3d < pos4s);
            int rankOf4s = -1;
            int rankOf3d = -1;
            for (std::size_t i = 0; i < iron.subshells.size(); ++i)
            {
                if (iron.subshells[i].key.n == 4 && iron.subshells[i].key.l == 0) rankOf4s = static_cast<int>(i);
                if (iron.subshells[i].key.n == 3 && iron.subshells[i].key.l == 2) rankOf3d = static_cast<int>(i);
            }
            CHECK(rankOf4s >= 0 && rankOf3d >= 0 && rankOf4s < rankOf3d);
        }

        // ---- Cr：…3d5 4s1；3d 五个全 u，4s 一个 u ----
        const chemistry::ElectronConfigResult chromium = engine.compute("Cr");
        CHECK(chromium.valid);
        CHECK_EQ(chromium.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d5 4s1"));
        if (const chemistry::SubshellResult* d = subshellOf(chromium, 3, 2))
            CHECK_EQ(arrowsOf(*d), std::string("u u u u u"));
        else
            CHECK(false);
        if (const chemistry::SubshellResult* s = subshellOf(chromium, 4, 0))
            CHECK_EQ(arrowsOf(*s), std::string("u"));
        else
            CHECK(false);

        // ---- Cu：…3d10 4s1；3d 五对全 ud，4s 一个 u ----
        const chemistry::ElectronConfigResult copper = engine.compute("Cu");
        CHECK(copper.valid);
        CHECK_EQ(copper.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d10 4s1"));
        if (const chemistry::SubshellResult* d = subshellOf(copper, 3, 2))
            CHECK_EQ(arrowsOf(*d), std::string("ud ud ud ud ud"));
        else
            CHECK(false);
        if (const chemistry::SubshellResult* s = subshellOf(copper, 4, 0))
            CHECK_EQ(arrowsOf(*s), std::string("u"));
        else
            CHECK(false);

        // ---- N：2p3 三个单占全 u；He：1s ud；Na / Cl ----
        const chemistry::ElectronConfigResult nitrogen = engine.compute("N");
        CHECK_EQ(nitrogen.configText, std::string("1s2 2s2 2p3"));
        if (const chemistry::SubshellResult* p = subshellOf(nitrogen, 2, 1))
            CHECK_EQ(arrowsOf(*p), std::string("u u u"));
        else
            CHECK(false);
        CHECK_EQ(engine.compute("He").configText, std::string("1s2"));
        if (const chemistry::SubshellResult* s = subshellOf(engine.compute("He"), 1, 0))
            CHECK_EQ(arrowsOf(*s), std::string("ud"));
        else
            CHECK(false);
        CHECK_EQ(engine.compute("Na").configText, std::string("1s2 2s2 2p6 3s1"));
        CHECK_EQ(engine.compute("Cl").configText, std::string("1s2 2s2 2p6 3s2 3p5"));

        // ---- 全局断言：对已加载的每个元素检查轨道结构 ----
        for (const chemistry::ElementMeta& meta : db.elements())
        {
            const chemistry::ElectronConfigResult r = engine.computeByZ(meta.Z);
            CHECK(r.valid);
            CHECK_EQ(r.totalElectrons, meta.Z);
            CHECK(!r.configText.empty());
            CHECK_EQ(r.configAscii, r.configText);
            for (char ch : r.configText)
                CHECK(static_cast<unsigned char>(ch) < 128);
            if (r.configText.front() == ' ' || r.configText.back() == ' ')
                CHECK(false);

            int shellSum = 0;
            for (int n = 1; n <= 7; ++n)
                shellSum += r.shellElectrons[static_cast<std::size_t>(n)];
            CHECK_EQ(shellSum, meta.Z);

            int electronSum = 0;
            for (const chemistry::SubshellResult& item : r.subshells)
            {
                CHECK_EQ(static_cast<int>(item.orbitals.size()), 2 * item.key.l + 1);
                CHECK(item.electrons > 0);
                int upCount = 0;
                int downCount = 0;
                for (std::size_t k = 0; k < item.orbitals.size(); ++k)
                {
                    const chemistry::OrbitalState& o = item.orbitals[k];
                    // 只填 down 不填 up 是非法的
                    CHECK(o.spinUp || !o.spinDown);
                    // ml 从 -l 递增到 +l
                    CHECK_EQ(o.ml, static_cast<int>(k) - item.key.l);
                    if (o.spinUp) ++upCount;
                    if (o.spinDown) ++downCount;
                }
                CHECK_EQ(upCount + downCount, item.electrons);
                electronSum += item.electrons;
            }
            CHECK_EQ(electronSum, meta.Z);
        }

        // 无效输入不产生半截字符串
        {
            const chemistry::ElectronConfigResult bad = engine.compute("Xx");
            CHECK(!bad.valid);
            CHECK(bad.configText.empty());
            CHECK(bad.configAscii.empty());
        }
    }

    // ============================================================
    //  6. 118 个元素数据与 20 条例外（第 32 天）
    // ============================================================
    {
        CHECK_EQ(static_cast<int>(db.size()), 118);
        // Z 连续覆盖 1..118 且升序
        for (int z = 1; z <= 118; ++z)
        {
            const chemistry::ElementMeta* meta = db.findByZ(z);
            CHECK(meta != nullptr);
            if (meta == nullptr) continue;
            CHECK_EQ(meta->Z, z);
            CHECK(meta->symbol.size() >= 1 && meta->symbol.size() <= 2);
            CHECK(meta->period >= 1 && meta->period <= 7);
            CHECK(meta->group >= 1 && meta->group <= 18);
            CHECK(meta->block == 's' || meta->block == 'p' || meta->block == 'd' || meta->block == 'f');
            for (const int ox : meta->commonOxidationStates)
            {
                CHECK(ox >= -8 && ox <= 8);
                CHECK(ox != 0);
            }
        }

        // 周期 / 族 / 区抽查（布局依据）
        const struct { int z; int period; int group; char block; } kPlacement[] = {
            { 1, 1, 1, 's' }, { 2, 1, 18, 's' },
            { 5, 2, 13, 'p' }, { 10, 2, 18, 'p' },
            { 21, 4, 3, 'd' }, { 26, 4, 8, 'd' }, { 30, 4, 12, 'd' }, { 36, 4, 18, 'p' },
            { 37, 5, 1, 's' }, { 54, 5, 18, 'p' },
            { 55, 6, 1, 's' }, { 56, 6, 2, 's' }, { 57, 6, 3, 'f' }, { 64, 6, 3, 'f' },
            { 71, 6, 3, 'f' }, { 72, 6, 4, 'd' }, { 80, 6, 12, 'd' }, { 81, 6, 13, 'p' },
            { 86, 6, 18, 'p' },
            { 87, 7, 1, 's' }, { 88, 7, 2, 's' }, { 89, 7, 3, 'f' }, { 103, 7, 3, 'f' },
            { 104, 7, 4, 'd' }, { 112, 7, 12, 'd' }, { 113, 7, 13, 'p' }, { 118, 7, 18, 'p' },
        };
        for (const auto& item : kPlacement)
        {
            const chemistry::ElementMeta* meta = db.findByZ(item.z);
            CHECK(meta != nullptr);
            if (meta == nullptr) continue;
            CHECK_EQ(meta->period, item.period);
            CHECK_EQ(meta->group, item.group);
            CHECK_EQ(meta->block, item.block);
        }

        // 旧字段保留：1..36 来自旧 elements.json（抽查 Na / Fe / Kr）
        if (const chemistry::ElementMeta* na = db.findBySymbol("Na"))
        {
            CHECK_EQ(static_cast<int>(na->commonIons.size()), 1);
            CHECK_NEAR(na->atomicMass, 22.99, 1e-6);
            CHECK_EQ(na->neutronCount, 12);
        }
        else
        {
            CHECK(false);
        }
        if (const chemistry::ElementMeta* kr = db.findBySymbol("Kr"))
        {
            CHECK_NEAR(kr->atomicMass, 83.798, 1e-6);
            CHECK_EQ(kr->neutronCount, 48);
            CHECK(static_cast<int>(kr->cpkColor.size()) == 3);
        }
        else
        {
            CHECK(false);
        }

        // JSON 中不含旧 schema / 被禁止的字段名
        for (const nlohmann::json& item : base["elements"])
        {
            CHECK(!item.contains("electronConfiguration"));
            CHECK(!item.contains("subshells"));
            CHECK(!item.contains("ions"));
            CHECK(!item.contains("category"));
            CHECK(!item.contains("ground_state_override"));
            CHECK(item.contains("atomic_mass"));
            CHECK(item.contains("neutron_count"));
            CHECK(item.contains("cpk_color"));
            CHECK(item.contains("common_ions"));
            CHECK(item.contains("common_oxidation_states"));
        }

        const chemistry::ElectronConfigEngine engine(db);
        const auto subshellElectrons = [](const chemistry::ElectronConfigResult& r, int n, int l) -> int
        {
            for (const chemistry::SubshellResult& item : r.subshells)
                if (item.key.n == n && item.key.l == l) return item.electrons;
            return -1;
        };

        // ---- 验收指定的排布 ----
        // Au：...4f14 5d10 6s1
        const chemistry::ElectronConfigResult gold = engine.compute("Au");
        CHECK(gold.valid);
        CHECK_EQ(gold.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6 4d10 4f14 5s2 5p6 5d10 6s1"));
        CHECK(gold.configText.find("5d10 6s1") != std::string::npos);
        CHECK_EQ(subshellElectrons(gold, 5, 2), 10);
        CHECK_EQ(subshellElectrons(gold, 6, 0), 1);
        CHECK_EQ(subshellElectrons(gold, 4, 3), 14);

        // Pd：4d10（5s 为空，不出现在 subshells / 排布式里）
        const chemistry::ElectronConfigResult palladium = engine.compute("Pd");
        CHECK(palladium.valid);
        CHECK_EQ(palladium.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6 4d10"));
        CHECK(palladium.configText.find("5s") == std::string::npos);
        CHECK_EQ(subshellElectrons(palladium, 4, 2), 10);
        CHECK_EQ(subshellElectrons(palladium, 5, 0), -1);

        // La：5d1 6s2，4f 不出现
        const chemistry::ElectronConfigResult lanthanum = engine.compute("La");
        CHECK(lanthanum.valid);
        CHECK(lanthanum.configText.find("5d1 6s2") != std::string::npos);
        CHECK(lanthanum.configText.find("4f") == std::string::npos);
        CHECK_EQ(subshellElectrons(lanthanum, 5, 2), 1);
        CHECK_EQ(subshellElectrons(lanthanum, 6, 0), 2);

        // Gd：4f7 5d1 6s2
        const chemistry::ElectronConfigResult gadolinium = engine.compute("Gd");
        CHECK(gadolinium.valid);
        // 字符串按 n 排序：…4d10 4f7 5s2 5p6 5d1 6s2
        CHECK(gadolinium.configText.find("4f7 5s2 5p6 5d1 6s2") != std::string::npos);
        CHECK_EQ(subshellElectrons(gadolinium, 4, 3), 7);
        CHECK_EQ(subshellElectrons(gadolinium, 5, 2), 1);
        CHECK_EQ(subshellElectrons(gadolinium, 6, 0), 2);

        // ---- 20 条例外：逐条核对关键亚层 ----
        const int kExceptionZ[20] = { 24, 29, 41, 42, 44, 45, 46, 47, 57, 58,
                                      64, 78, 79, 89, 90, 91, 92, 93, 96, 103 };
        int exceptionCount = 0;
        for (int z = 1; z <= 118; ++z)
        {
            bool listed = false;
            for (const int ex : kExceptionZ)
                if (ex == z) listed = true;
            if (listed)
                CHECK(!db.exceptionsFor(z).empty());
            else
                CHECK(db.exceptionsFor(z).empty());
            if (!db.exceptionsFor(z).empty()) ++exceptionCount;
        }
        CHECK_EQ(exceptionCount, 20);

        const struct { int z; int n; int l; int e; } kExpected[][3] = {
            { { 24, 3, 2, 5 }, { 24, 4, 0, 1 }, { 0, 0, 0, 0 } },
            { { 29, 3, 2, 10 }, { 29, 4, 0, 1 }, { 0, 0, 0, 0 } },
            { { 41, 4, 2, 4 }, { 41, 5, 0, 1 }, { 0, 0, 0, 0 } },
            { { 42, 4, 2, 5 }, { 42, 5, 0, 1 }, { 0, 0, 0, 0 } },
            { { 44, 4, 2, 7 }, { 44, 5, 0, 1 }, { 0, 0, 0, 0 } },
            { { 45, 4, 2, 8 }, { 45, 5, 0, 1 }, { 0, 0, 0, 0 } },
            { { 46, 4, 2, 10 }, { 46, 5, 0, -1 }, { 0, 0, 0, 0 } },   // 5s 空
            { { 47, 4, 2, 10 }, { 47, 5, 0, 1 }, { 0, 0, 0, 0 } },
            { { 57, 4, 3, -1 }, { 57, 5, 2, 1 }, { 57, 6, 0, 2 } },    // 4f 空
            { { 58, 4, 3, 1 }, { 58, 5, 2, 1 }, { 58, 6, 0, 2 } },
            { { 64, 4, 3, 7 }, { 64, 5, 2, 1 }, { 64, 6, 0, 2 } },
            { { 78, 5, 2, 9 }, { 78, 6, 0, 1 }, { 78, 4, 3, 14 } },
            { { 79, 5, 2, 10 }, { 79, 6, 0, 1 }, { 79, 4, 3, 14 } },
            { { 89, 5, 3, -1 }, { 89, 6, 2, 1 }, { 89, 7, 0, 2 } },    // 5f 空
            { { 90, 5, 3, -1 }, { 90, 6, 2, 2 }, { 90, 7, 0, 2 } },    // 5f 空
            { { 91, 5, 3, 2 }, { 91, 6, 2, 1 }, { 91, 7, 0, 2 } },
            { { 92, 5, 3, 3 }, { 92, 6, 2, 1 }, { 92, 7, 0, 2 } },
            { { 93, 5, 3, 4 }, { 93, 6, 2, 1 }, { 93, 7, 0, 2 } },
            { { 96, 5, 3, 7 }, { 96, 6, 2, 1 }, { 96, 7, 0, 2 } },
            { { 103, 5, 3, 14 }, { 103, 6, 2, 1 }, { 103, 7, 0, 2 } },
        };
        for (const auto& row : kExpected)
        {
            for (const auto& cell : row)
            {
                if (cell.z == 0) continue;
                const chemistry::ElectronConfigResult r = engine.computeByZ(cell.z);
                CHECK(r.valid);
                if (cell.e < 0)
                {
                    // 期望该亚层不存在（0 个电子）
                    CHECK_EQ(subshellElectrons(r, cell.n, cell.l), -1);
                }
                else
                {
                    CHECK_EQ(subshellElectrons(r, cell.n, cell.l), cell.e);
                }
            }
        }

        // U 的验收排布：…5f3 6d1 7s2
        const chemistry::ElectronConfigResult uranium = engine.compute("U");
        CHECK(uranium.configText.find("5f3 6s2 6p6 6d1 7s2") != std::string::npos);
        CHECK_EQ(uranium.shellElectrons[5], 21);
        CHECK_EQ(uranium.shellElectrons[6], 9);
        CHECK_EQ(uranium.shellElectrons[7], 2);

        // Lr 单独一条：带 note 标注争议
        const std::vector<chemistry::ExceptionPatch>& lrPatches = db.exceptionsFor(103);
        CHECK(!lrPatches.empty());
        bool hasNote = false;
        for (const chemistry::ExceptionPatch& p : lrPatches)
            if (!p.note.empty()) hasNote = true;
        CHECK(hasNote);
        const chemistry::ElectronConfigResult lawrencium = engine.compute("Lr");
        CHECK(lawrencium.valid);
        CHECK(lawrencium.configText.find("5f14 6s2 6p6 6d1 7s2") != std::string::npos);

        // 全部 118 个元素：引擎均有效，电子数 == Z，壳层和 == Z，排布式纯 ASCII
        for (int z = 1; z <= 118; ++z)
        {
            const chemistry::ElectronConfigResult r = engine.computeByZ(z);
            CHECK(r.valid);
            CHECK_EQ(r.totalElectrons, z);
            int shellSum = 0;
            for (int n = 1; n <= 7; ++n)
                shellSum += r.shellElectrons[static_cast<std::size_t>(n)];
            CHECK_EQ(shellSum, z);
            CHECK(!r.configText.empty());
            for (char ch : r.configText)
                CHECK(static_cast<unsigned char>(ch) < 128);
        }
    }

    // ============================================================
    //  7. 周期表布局（第 34 天）：118 格全部有唯一位置，f 区两行从第 3 列起
    // ============================================================
    {
        bool seen[ui::kTableRows + 1][ui::kTableGroups + 1] = {};
        int  placed = 0;
        int  mainCount = 0;
        int  fCount = 0;
        for (const chemistry::ElementMeta& e : db.elements())
        {
            const ui::TableSlot slot = ui::tableSlotOf(e);
            CHECK(slot.row >= 1 && slot.row <= ui::kTableRows);
            CHECK(slot.col >= 1 && slot.col <= ui::kTableGroups);
            if (slot.row < 1 || slot.row > ui::kTableRows ||
                slot.col < 1 || slot.col > ui::kTableGroups)
                continue;
            CHECK(!seen[slot.row][slot.col]);   // 没有两个元素重叠在一个格子
            seen[slot.row][slot.col] = true;
            ++placed;

            if (e.block == 'f')
            {
                ++fCount;
                CHECK(ui::isFBlockRow(slot.row));
                CHECK(slot.col >= ui::kFBlockFirstCol &&
                      slot.col < ui::kFBlockFirstCol + 15);
                const int firstZ = ui::fBlockFirstZForRow(slot.row);
                CHECK_EQ(slot.col, ui::kFBlockFirstCol + (e.Z - firstZ));
                CHECK_EQ(e.Z, slot.row == 8 ? (57 + (slot.col - 3)) : (89 + (slot.col - 3)));
            }
            else
            {
                ++mainCount;
                CHECK(ui::isMainRow(slot.row));
                CHECK_EQ(slot.row, e.period);
                CHECK_EQ(slot.col, e.group);
                CHECK(ui::mainCellExists(slot.row, slot.col));
            }
        }
        CHECK_EQ(placed, 118);
        CHECK_EQ(mainCount, 118 - 30);
        CHECK_EQ(fCount, 30);

        // 主表 (6,3)/(7,3) 是 f 区占位格，不放元素
        CHECK(ui::isFBlockPlaceholder(6, 3));
        CHECK(ui::isFBlockPlaceholder(7, 3));
        CHECK(!ui::isFBlockPlaceholder(4, 3));
        CHECK_EQ(ui::fBlockPlaceholderFirstZ(6, 3), 57);
        CHECK_EQ(ui::fBlockPlaceholderFirstZ(7, 3), 89);
        CHECK(ui::tableElementAt(db, 6, 3) == nullptr);
        CHECK(ui::tableElementAt(db, 7, 3) == nullptr);

        // 镧系 / 锕系两行的端点元素位置
        const chemistry::ElementMeta* la = ui::tableElementAt(db, 8, 3);
        const chemistry::ElementMeta* lu = ui::tableElementAt(db, 8, 17);
        const chemistry::ElementMeta* ac = ui::tableElementAt(db, 9, 3);
        const chemistry::ElementMeta* lr = ui::tableElementAt(db, 9, 17);
        CHECK(la != nullptr && la->Z == 57);
        CHECK(lu != nullptr && lu->Z == 71);
        CHECK(ac != nullptr && ac->Z == 89);
        CHECK(lr != nullptr && lr->Z == 103);
        CHECK(ui::tableElementAt(db, 8, 18) == nullptr);   // 第 18 列留空
        CHECK(ui::tableElementAt(db, 9, 1) == nullptr);    // 前两列留空
        CHECK(ui::tableElementAt(db, 9, 2) == nullptr);

        // 主表其他格子仍按 (period, group)
        const chemistry::ElementMeta* h = ui::tableElementAt(db, 1, 1);
        const chemistry::ElementMeta* og = ui::tableElementAt(db, 7, 18);
        CHECK(h != nullptr && h->Z == 1);
        CHECK(og != nullptr && og->Z == 118);

        // 逻辑上不存在的格子与「存在但缺数据」的区分
        CHECK(!ui::mainCellExists(2, 5));
        CHECK(ui::mainCellExists(4, 10));
        CHECK(ui::mainCellExists(6, 3));

        // 自适应格子尺寸：1280/800 满 32 px，640 仍 >= 20 px 显示 Z，480 >= 14 px
        CHECK_NEAR(ui::cellWidthForDisplay(1280.0f), 32.0f, 1e-4);
        CHECK_NEAR(ui::cellWidthForDisplay(800.0f), 32.0f, 1e-4);
        CHECK(ui::cellWidthForDisplay(640.0f) >= 20.0f);
        CHECK(ui::cellWidthForDisplay(480.0f) >= ui::kCellMinWidth);
        CHECK(ui::cellWidthForDisplay(640.0f) <= ui::kCellMaxWidth);
        // 默认窗口宽度不越出 640 / 480 的屏幕
        CHECK(ui::tableWindowWidth(ui::cellWidthForDisplay(640.0f)) <= 640.0f);
        CHECK(ui::tableWindowWidth(ui::cellWidthForDisplay(480.0f)) <= 480.0f);
    }

    // ============================================================
    //  8. 离子排布并入引擎（第 36 天）：compute / computeByZ 的 charge
    // ============================================================
    {
        const chemistry::ElectronConfigEngine engine(db);
        const auto subshellOf = [](const chemistry::ElectronConfigResult& r, int n, int l)
            -> const chemistry::SubshellResult*
        {
            for (const chemistry::SubshellResult& item : r.subshells)
                if (item.key.n == n && item.key.l == l) return &item;
            return nullptr;
        };
        const auto shellVector = [](const chemistry::ElectronConfigResult& r) -> std::vector<int>
        {
            std::vector<int> v;
            for (int n = 1; n <= 7; ++n)
                v.push_back(r.shellElectrons[static_cast<std::size_t>(n)]);
            return v;
        };

        // Fe2+：…3d6，24 电子；4s 被剥空但保留在 subshells 里（能级图要画 0/2）
        const chemistry::ElectronConfigResult fe2 = engine.computeByZ(26, 2);
        CHECK(fe2.valid);
        CHECK_EQ(fe2.charge, 2);
        CHECK_EQ(fe2.meta.Z, 26);
        CHECK_EQ(fe2.totalElectrons, 24);
        CHECK_EQ(fe2.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6"));
        CHECK(shellVector(fe2) == std::vector<int>({ 2, 8, 14, 0, 0, 0, 0 }));
        const chemistry::SubshellResult* fe2_4s = subshellOf(fe2, 4, 0);
        CHECK(fe2_4s != nullptr);
        if (fe2_4s)
        {
            CHECK_EQ(fe2_4s->electrons, 0);
            CHECK_EQ(static_cast<int>(fe2_4s->orbitals.size()), 1);
        }
        const chemistry::SubshellResult* fe2_3d = subshellOf(fe2, 3, 2);
        CHECK(fe2_3d != nullptr);
        if (fe2_3d)
        {
            CHECK_EQ(fe2_3d->electrons, 6);
            CHECK_EQ(static_cast<int>(fe2_3d->orbitals.size()), 5);
            int up = 0, down = 0;
            for (const chemistry::OrbitalState& o : fe2_3d->orbitals)
            {
                if (o.spinUp) ++up;
                if (o.spinDown) ++down;
            }
            CHECK_EQ(up, 5);
            CHECK_EQ(down, 1);
        }

        // Fe3+：外层失完后动内层 3d（…3d5，23 电子）
        const chemistry::ElectronConfigResult fe3 = engine.computeByZ(26, 3);
        CHECK(fe3.valid);
        CHECK_EQ(fe3.charge, 3);
        CHECK_EQ(fe3.totalElectrons, 23);
        CHECK_EQ(fe3.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d5"));
        CHECK(shellVector(fe3) == std::vector<int>({ 2, 8, 13, 0, 0, 0, 0 }));
        const chemistry::SubshellResult* fe3_3d = subshellOf(fe3, 3, 2);
        CHECK(fe3_3d != nullptr);
        if (fe3_3d) CHECK_EQ(fe3_3d->electrons, 5);

        // Cu2+：3d10 4s1 先失 4s1，再从 3d 失 1 → 3d9
        const chemistry::ElectronConfigResult cu2 = engine.computeByZ(29, 2);
        CHECK(cu2.valid);
        CHECK_EQ(cu2.totalElectrons, 27);
        CHECK_EQ(cu2.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d9"));

        // Cr3+：3d5 4s1 失 4s1 + 3d 2 个 → 3d3
        const chemistry::ElectronConfigResult cr3 = engine.computeByZ(24, 3);
        CHECK(cr3.valid);
        CHECK_EQ(cr3.totalElectrons, 21);
        CHECK_EQ(cr3.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d3"));

        // O2-：按 Aufbau 续填到 2p6，10 电子；meta 保留元素静态数据
        const chemistry::ElectronConfigResult o2m = engine.computeByZ(8, -2);
        CHECK(o2m.valid);
        CHECK_EQ(o2m.charge, -2);
        CHECK_EQ(o2m.meta.Z, 8);
        CHECK_EQ(o2m.meta.symbol, std::string("O"));
        CHECK_EQ(o2m.totalElectrons, 10);
        CHECK_EQ(o2m.configText, std::string("1s2 2s2 2p6"));
        CHECK(shellVector(o2m) == std::vector<int>({ 2, 8, 0, 0, 0, 0, 0 }));

        // 阴离子续填到第一个未满亚层：F- 得 1 个进 2p；Na- 得 1 个进 3s
        const chemistry::ElectronConfigResult fMinus = engine.compute("F", -1);
        CHECK(fMinus.valid);
        CHECK_EQ(fMinus.configText, std::string("1s2 2s2 2p6"));
        const chemistry::ElectronConfigResult naMinus = engine.compute("Na", -1);
        CHECK(naMinus.valid);
        CHECK_EQ(naMinus.configText, std::string("1s2 2s2 2p6 3s2"));

        // 电荷为 0 与旧中性结果一致；compute(symbol, charge) 与 computeByZ 等价
        const chemistry::ElectronConfigResult fe0 = engine.compute("Fe");
        CHECK(fe0.valid);
        CHECK_EQ(fe0.charge, 0);
        CHECK_EQ(fe0.totalElectrons, 26);
        CHECK_EQ(fe0.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6 4s2"));
        CHECK_EQ(engine.compute("Fe", 2).configText, fe2.configText);
        CHECK_EQ(engine.compute("26", 2).configText, fe2.configText);

        // 边界：|charge| == 8 合法（Fe8+ 剩 18 电子，3d / 4s 剥空）
        const chemistry::ElectronConfigResult fe8 = engine.computeByZ(26, 8);
        CHECK(fe8.valid);
        CHECK_EQ(fe8.totalElectrons, 18);
        CHECK_EQ(fe8.configText, std::string("1s2 2s2 2p6 3s2 3p6"));
        const chemistry::SubshellResult* fe8_3d = subshellOf(fe8, 3, 2);
        CHECK(fe8_3d != nullptr);
        if (fe8_3d) CHECK_EQ(fe8_3d->electrons, 0);
        // |charge| == 9 一律 invalid；结果仍带 meta / charge 与英文 error
        const chemistry::ElectronConfigResult fe9 = engine.computeByZ(26, 9);
        CHECK(!fe9.valid);
        CHECK_EQ(fe9.charge, 9);
        CHECK_EQ(fe9.meta.Z, 26);
        CHECK_EQ(fe9.totalElectrons, 0);
        CHECK(!fe9.error.empty());
        CHECK_CONTAINS(fe9.error, "range");
        const chemistry::ElectronConfigResult feNeg9 = engine.computeByZ(26, -9);
        CHECK(!feNeg9.valid);
        CHECK_EQ(feNeg9.totalElectrons, 0);

        // 正电荷超过总电子数：H 只有 1 个电子，charge 5 在 ±8 内但剥不出来
        const chemistry::ElectronConfigResult h5 = engine.compute("H", 5);
        CHECK(!h5.valid);
        CHECK_EQ(h5.totalElectrons, 0);
        CHECK_CONTAINS(h5.error, "cannot remove");
        // H+ 是合法离子：0 电子，排布式 "(empty)"
        const chemistry::ElectronConfigResult hPlus = engine.compute("H", 1);
        CHECK(hPlus.valid);
        CHECK_EQ(hPlus.totalElectrons, 0);
        CHECK_EQ(hPlus.configText, std::string("(empty)"));

        // 查不到元素时即便 charge 合法也 invalid
        const chemistry::ElectronConfigResult unknownIon = engine.compute("Xx", 2);
        CHECK(!unknownIon.valid);
        CHECK_EQ(unknownIon.totalElectrons, 0);
    }

    // ============================================================
    //  9. 配置缓存（第 37 天）：只缓存中性结果、指针稳定、命中统计
    // ============================================================
    {
        // 新引擎初始没有缓存：首次查询 miss，再次查询 hit 且返回同一地址
        chemistry::ElectronConfigEngine cacheEngine(db);
        const chemistry::ElectronConfigCacheStats s0 = cacheEngine.cacheStats();
        CHECK_EQ(s0.hits, 0LL);
        CHECK_EQ(s0.misses, 0LL);

        const chemistry::ElectronConfigResult* iron = cacheEngine.getCachedByZ(26);
        CHECK(iron != nullptr);
        if (iron)
        {
            CHECK(iron->valid);
            CHECK_EQ(iron->charge, 0);
            CHECK_EQ(iron->meta.Z, 26);
            CHECK_EQ(iron->totalElectrons, 26);
            CHECK_EQ(iron->configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6 4s2"));
        }
        const chemistry::ElectronConfigCacheStats s1 = cacheEngine.cacheStats();
        CHECK_EQ(s1.misses, 1LL);
        CHECK_EQ(s1.hits, 0LL);

        const chemistry::ElectronConfigResult* ironAgain = cacheEngine.getCachedByZ(26);
        CHECK(ironAgain == iron);
        const chemistry::ElectronConfigCacheStats s2 = cacheEngine.cacheStats();
        CHECK_EQ(s2.hits, 1LL);
        CHECK_EQ(s2.misses, 1LL);

        // 越界 / 数据库里不存在的 Z 返回 nullptr，且不占缓存、不计入统计
        CHECK(cacheEngine.getCachedByZ(0) == nullptr);
        CHECK(cacheEngine.getCachedByZ(119) == nullptr);
        CHECK(cacheEngine.getCachedByZ(-3) == nullptr);
        const chemistry::ElectronConfigCacheStats s3 = cacheEngine.cacheStats();
        CHECK_EQ(s3.hits, 1LL);
        CHECK_EQ(s3.misses, 1LL);

        // 离子现算不缓存：hits / misses 不变
        const chemistry::ElectronConfigResult ion2 = cacheEngine.computeByZ(26, 2);
        const chemistry::ElectronConfigResult ion3 = cacheEngine.compute("Fe", 3);
        CHECK(ion2.valid && ion3.valid);
        CHECK_EQ(ion2.totalElectrons, 24);
        CHECK_EQ(ion3.totalElectrons, 23);
        const chemistry::ElectronConfigCacheStats s4 = cacheEngine.cacheStats();
        CHECK_EQ(s4.hits, 1LL);
        CHECK_EQ(s4.misses, 1LL);

        // charge == 0 的 compute / computeByZ 也走缓存（返回值做一次拷贝）
        const chemistry::ElectronConfigResult neutralCopy = cacheEngine.computeByZ(26, 0);
        CHECK_EQ(neutralCopy.configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6 4s2"));
        const chemistry::ElectronConfigCacheStats s5 = cacheEngine.cacheStats();
        CHECK_EQ(s5.hits, 2LL);
        CHECK_EQ(s5.misses, 1LL);

        // 未知元素（含带电荷）不进入缓存、不计数
        const chemistry::ElectronConfigResult unknown = cacheEngine.compute("Xx");
        CHECK(!unknown.valid);
        const chemistry::ElectronConfigCacheStats s6 = cacheEngine.cacheStats();
        CHECK_EQ(s6.hits, 2LL);
        CHECK_EQ(s6.misses, 1LL);

        // 验收：新引擎连续 100 遍遍历 118 个元素 → misses == 118、hits == 100*118 - 118
        chemistry::ElectronConfigEngine hot(db);
        std::vector<const chemistry::ElectronConfigResult*> firstPtrs(119, nullptr);
        bool stable = true;
        bool allValid = true;
        for (int pass = 0; pass < 100; ++pass)
        {
            for (const chemistry::ElementMeta& e : db.elements())
            {
                const chemistry::ElectronConfigResult* p = hot.getCachedByZ(e.Z);
                if (p == nullptr || !p->valid || p->charge != 0 || p->meta.Z != e.Z)
                {
                    allValid = false;
                    continue;
                }
                if (firstPtrs[static_cast<std::size_t>(e.Z)] == nullptr)
                    firstPtrs[static_cast<std::size_t>(e.Z)] = p;
                else if (firstPtrs[static_cast<std::size_t>(e.Z)] != p)
                    stable = false;
            }
        }
        CHECK(stable);
        CHECK(allValid);
        const chemistry::ElectronConfigCacheStats hotStats = hot.cacheStats();
        CHECK_EQ(hotStats.misses, 118LL);
        CHECK_EQ(hotStats.hits, 100LL * 118LL - 118LL);
        // 第二遍遍历时所有元素指针都已与首遍相同（抽查 1 / 26 / 118）
        const chemistry::ElectronConfigResult* h1 = hot.getCachedByZ(1);
        const chemistry::ElectronConfigResult* h26 = hot.getCachedByZ(26);
        const chemistry::ElectronConfigResult* h118 = hot.getCachedByZ(118);
        CHECK(h1 == firstPtrs[1]);
        CHECK(h26 == firstPtrs[26]);
        CHECK(h118 == firstPtrs[118]);
        CHECK_EQ(h26->configText, std::string("1s2 2s2 2p6 3s2 3p6 3d6 4s2"));
        CHECK_EQ(h1->configText, std::string("1s1"));
        CHECK_EQ(h118->configText, std::string("1s2 2s2 2p6 3s2 3p6 3d10 4s2 4p6 4d10 4f14 5s2 5p6 5d10 5f14 6s2 6p6 6d10 7s2 7p6"));
    }

    TEST_MAIN_END();
}
