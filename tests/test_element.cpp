// tests/test_element.cpp
// 第 27 天：元素与跃迁数据层的单测（把 D22 / D26 的验收项固化成回归测试）。
//
// 只依赖 orbital/element.* 与 app/atom_state.h（纯数据，无 GL、无 GLFW、无 ImGui），
// 所以能在没有窗口、没有显卡的环境（CI、沙箱）里跑：
//
//   cmake --build build
//   ctest --test-dir build --output-on-failure
//
// 覆盖的验收项（plan2 D27）：
//   - Σ subshell.e = Z（36 元素全过）
//   - neutronCount >= 0
//   - makeIon(Fe, +2) 电子数 24；越界电荷由 app::AtomState 夹紧 / CLI 拒绝
//   - D26 的 Rydberg 波长（Hα 656.4 nm）、色带（656 nm 红）、
//     excitationTargets（H: 2s/2p/3s；Na+: 3s 仍是目标）、transitions.json 加载与坏数据拒绝
//
// 不测什么：cli.cpp 的报错文案（依赖完整 app 层 + 窗口）、GL / ImGui 行为。
// 那些只能靠 `--dump*` 输出比对与真机查看，见使用说明的「验证清单」。

#include "check.h"

#include "app/atom_state.h"
#include "orbital/element.h"

#include <array>
#include <cmath>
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

bool fileExists(const std::string& path)
{
    return std::filesystem::exists(std::filesystem::path(path));
}

} // namespace

int main()
{
    // ============================================================
    //  1. 元素数据库（D22 补全后的 36 个元素）
    // ============================================================
    orbital::ElementDatabase db;
    std::string error;
    const bool loaded = db.loadFromFile(sourceAsset("assets/data/elements.json"), &error);
    CHECK(loaded);
    if (!loaded)
    {
        std::cerr << "load error: " << error << "\n";
        TEST_MAIN_END();
    }
    CHECK_EQ(static_cast<int>(db.size()), 36);

    for (const orbital::Element& e : db.elements())
    {
        int sum = 0;
        for (const orbital::Subshell& s : e.subshells)
        {
            sum += s.electrons;
            CHECK(s.electrons >= 0);
            CHECK(s.electrons <= orbital::subshellCapacity(s.l));
            CHECK(s.l < s.n);
        }
        // Σ subshell.e = Z —— 36 个元素逐个过
        CHECK_EQ(sum, e.atomicNumber);
        CHECK_EQ(e.electronCount(), e.atomicNumber);
        CHECK(!e.subshells.empty());
        // D22 新增字段：中子数非负，质量数 = Z + N
        CHECK(e.neutronCount >= 0);
        CHECK_EQ(e.massNumber(), e.atomicNumber + e.neutronCount);
        // 能级排序只是换顺序，不能丢电子
        CHECK_EQ(static_cast<int>(e.energyOrderedSubshells().size()),
                 static_cast<int>(e.subshells.size()));
    }

    // ============================================================
    //  2. 离子推算（makeIon）与电荷范围
    // ============================================================
    const orbital::Element* fe = db.find("Fe");
    CHECK(fe != nullptr);
    if (fe != nullptr)
    {
        const orbital::Ion fe2 = fe->makeIon(2);
        CHECK_EQ(fe2.electronCount(), 24);                 // makeIon(Fe, +2) = 24 电子
        CHECK_EQ(fe2.configString(), std::string("1s2 2s2 2p6 3s2 3p6 3d6"));
        CHECK_EQ(fe->makeIon(3).electronCount(), 23);
        CHECK_EQ(fe->makeIon(26).electronCount(), 0);      // 裸核
        CHECK_EQ(fe->makeIon(27).electronCount(), 0);      // 数据层剥光即停，不会负电子

        // 「越界电荷返回错误」在 D23 之后由 app::AtomState 的夹紧与 CLI 的
        // charge > Z || charge < MIN_CHARGE 负责（makeIon 是纯推算，没有 error 参数）。
        app::AtomState atom;
        atom.z      = 26;
        atom.charge = 0;
        atom.addCharge(8);
        CHECK_EQ(atom.charge, 8);
        CHECK_EQ(atom.electronCount(), 18);
        atom.addCharge(100);
        CHECK_EQ(atom.charge, 26);                          // 上限 = Z
        atom.addCharge(-100);
        CHECK_EQ(atom.charge, app::MIN_CHARGE);             // 下限 = -4
        CHECK_EQ(atom.electronCount(), 26 - app::MIN_CHARGE);
    }

    // ============================================================
    //  3. 跃迁模型（D26）：类氢 Rydberg / 色带 / 目标亚层
    // ============================================================
    const orbital::Element* h  = db.find("H");
    const orbital::Element* he = db.find("He");
    const orbital::Element* li = db.find("Li");
    const orbital::Element* na = db.find("Na");
    CHECK(h != nullptr);
    CHECK(he != nullptr);
    CHECK(li != nullptr);
    CHECK(na != nullptr);

    if (h != nullptr && he != nullptr && li != nullptr && na != nullptr)
    {
        // 类氢体系：净电子数 == 1
        CHECK(orbital::isHydrogenLike(*h, 0));
        CHECK(orbital::isHydrogenLike(*he, 1));             // He+
        CHECK(orbital::isHydrogenLike(*li, 2));             // Li2+
        CHECK(!orbital::isHydrogenLike(*h, 1));             // H+ 没有电子
        CHECK(!orbital::isHydrogenLike(*he, 0));

        // Hα：H 2p -> 3s，13.6 * (1/4 - 1/9) = 1.889 eV -> 656.4 nm
        const double hAlpha = orbital::hydrogenWavelengthNm(1, 2, 3);
        CHECK_NEAR(hAlpha, 656.4, 0.15);
        CHECK_NEAR(orbital::hydrogenWavelengthNm(1, 1, 2), 121.6, 0.2);   // Lyman-alpha
        CHECK_EQ(orbital::hydrogenWavelengthNm(1, 3, 2), 0.0);            // 反向无效
        CHECK_EQ(orbital::hydrogenWavelengthNm(1, 2, 2), 0.0);            // 同层无效

        // 波长 -> 色带：656 nm 必须落在纯红段、标记 red；121.6 nm 是不可见紫外
        const std::array<float, 3> red = orbital::wavelengthToRgb(hAlpha);
        CHECK(red[0] > red[1]);
        CHECK(red[0] > red[2]);
        // 645–780 是红色段：656.4 在纯红(1,0,0)与深红(0.70,0,0)之间
        CHECK_NEAR(red[0], 0.975, 0.05);
        CHECK(red[1] < 0.02f);
        CHECK(red[2] < 0.02f);
        CHECK(orbital::isVisibleWavelength(hAlpha));
        CHECK(!orbital::isVisibleWavelength(121.6));
        CHECK_EQ(std::string(orbital::wavelengthBandName(hAlpha)), std::string("red"));
        CHECK_EQ(std::string(orbital::wavelengthBandName(121.6)), std::string("ultraviolet"));
        CHECK_EQ(std::string(orbital::wavelengthBandName(0.0)), std::string("n/a"));

        // 不可见返回白色（不是某种光谱色）
        const std::array<float, 3> uv = orbital::wavelengthToRgb(121.6);
        CHECK_NEAR(uv[0], 1.0, 1e-6);
        CHECK_NEAR(uv[1], 1.0, 1e-6);
        CHECK_NEAR(uv[2], 1.0, 1e-6);

        // 能级图可激发目标：HOMO 之上按 Madelung 取前 3 个空亚层
        const orbital::Ion hAtom = h->makeIon(0);
        orbital::Subshell homo;
        CHECK(orbital::highestOccupied(hAtom, &homo));
        CHECK_EQ(homo.n, 1);
        CHECK_EQ(homo.l, 0);

        const std::vector<orbital::Subshell> targets = orbital::excitationTargets(hAtom, 3);
        CHECK_EQ(static_cast<int>(targets.size()), 3);
        if (targets.size() == 3)
        {
            CHECK_EQ(targets[0].n, 2); CHECK_EQ(targets[0].l, 0);   // 2s
            CHECK_EQ(targets[1].n, 2); CHECK_EQ(targets[1].l, 1);   // 2p
            CHECK_EQ(targets[2].n, 3); CHECK_EQ(targets[2].l, 0);   // 3s
        }

        // H+ 没有电子：没有 HOMO，也没有目标
        CHECK(!orbital::highestOccupied(h->makeIon(1), &homo));
        CHECK(orbital::excitationTargets(h->makeIon(1), 3).empty());

        // Fe 的 HOMO 是 3d（4s 在书写顺序末尾，但能量上低于 3d）
        CHECK(orbital::highestOccupied(fe != nullptr ? fe->makeIon(0) : hAtom, &homo));
        if (fe != nullptr)
        {
            CHECK_EQ(homo.n, 3);
            CHECK_EQ(homo.l, 2);
        }

        // Na+：3s 行存在但 0 电子，仍是 HOMO（2p）之上的第一个可激发目标
        const orbital::Ion naPlus = na->makeIon(1);
        CHECK(orbital::highestOccupied(naPlus, &homo));
        CHECK_EQ(homo.n, 2);
        CHECK_EQ(homo.l, 1);
        const std::vector<orbital::Subshell> naTargets = orbital::excitationTargets(naPlus, 3);
        CHECK(!naTargets.empty());
        if (!naTargets.empty())
        {
            CHECK_EQ(naTargets[0].n, 3);
            CHECK_EQ(naTargets[0].l, 0);
        }
    }

    // ============================================================
    //  4. transitions.json 加载、查表与坏数据拒绝
    // ============================================================
    orbital::TransitionDatabase transitions;
    std::string transitionError;
    const bool transitionLoaded =
        transitions.loadFromFile(sourceAsset("assets/data/transitions.json"), &transitionError);
    CHECK(transitionLoaded);
    if (!transitionLoaded)
    {
        std::cerr << "transition load error: " << transitionError << "\n";
        TEST_MAIN_END();
    }
    CHECK_EQ(static_cast<int>(transitions.size()), 7);

    if (h != nullptr && na != nullptr)
    {
        // 类氢走 Rydberg，不查表
        CHECK_NEAR(orbital::transitionWavelengthNm(*h, 0, 2, 1, 3, 0, transitions), 656.4, 0.15);

        // 非类氢查表：Na 3s -> 3p = 589.3 nm（钠 D 线）
        CHECK_NEAR(orbital::transitionWavelengthNm(*na, 0, 3, 0, 3, 1, transitions), 589.3, 1e-6);
        const orbital::Transition* naLine = transitions.find(11, 3, 0, 3, 1);
        CHECK(naLine != nullptr);
        if (naLine != nullptr)
        {
            CHECK(!naLine->note.empty());                  // note 是必填字段
        }
        // 只存吸收方向：反向查不到
        CHECK(transitions.find(11, 3, 1, 3, 0) == nullptr);
        // 表里没有的组合返回 0（界面据此报「没有参考波长」）
        CHECK_EQ(orbital::transitionWavelengthNm(*na, 0, 3, 0, 4, 0, transitions), 0.0);
    }

    // 坏数据：反向 from/to 必须被拒，error 要能定位到 transitions[k]
    {
        const std::filesystem::path bad =
            std::filesystem::temp_directory_path() / "mv_test_transitions_reversed.json";
        {
            std::ofstream out(bad, std::ios::binary | std::ios::trunc);
            out << R"({"transitions":[{"z":11,"from":{"n":3,"l":1},"to":{"n":3,"l":0},)"
                   R"("wavelengthNm":589.3,"note":"reversed"}]})";
        }
        orbital::TransitionDatabase badDb;
        std::string badError;
        const bool ok = badDb.loadFromFile(bad.string(), &badError);
        CHECK(!ok);
        CHECK_CONTAINS(badError, "transitions[0]");
        CHECK_CONTAINS(badError, "from must be lower in energy than to");
        CHECK_EQ(static_cast<int>(badDb.size()), 0);       // 失败不改动已有内容
        std::error_code ignored;
        std::filesystem::remove(bad, ignored);
    }

    // 坏数据：缺 note 同样被拒（note 是示意数据的出处说明，不许省）
    {
        const std::filesystem::path bad =
            std::filesystem::temp_directory_path() / "mv_test_transitions_nonote.json";
        {
            std::ofstream out(bad, std::ios::binary | std::ios::trunc);
            out << R"({"transitions":[{"z":11,"from":{"n":3,"l":0},"to":{"n":3,"l":1},)"
                   R"("wavelengthNm":589.3}]})";
        }
        orbital::TransitionDatabase badDb;
        std::string badError;
        const bool ok = badDb.loadFromFile(bad.string(), &badError);
        CHECK(!ok);
        CHECK_CONTAINS(badError, "transitions[0]");
        CHECK_CONTAINS(badError, "note");
        std::error_code ignored;
        std::filesystem::remove(bad, ignored);
    }

    (void)fileExists;
    TEST_MAIN_END();
}
