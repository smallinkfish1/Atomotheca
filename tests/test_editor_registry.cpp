// tests/test_editor_registry.cpp
// W1-03：ui/editor_registry 元数据表与 ui/theme_min 常量的无窗口单测（CTest 组 editor_registry）。
// 只链 src/ui/editor_registry.cpp，不链 ImGui / GLFW / glad / GL。
#include "ui/editor_registry.h"
#include "ui/theme_min.h"
#include "check.h"

#include <string>

namespace
{

using app::EditorType;

bool isAsciiPrintable(char c)
{
    const unsigned char u = static_cast<unsigned char>(c);
    return u >= 0x20 && u <= 0x7E;
}

void testTable()
{
    CHECK_EQ(ui::kEditorKindCount, 10);
    const ui::EditorMeta* table = ui::editorTable();
    CHECK(table != nullptr);

    // 固定 10 项：类型互不相同、非 Empty / None，名字非空 ASCII、图标可打印且互不重复。
    for (int i = 0; i < ui::kEditorKindCount; ++i)
    {
        const ui::EditorMeta& m = table[i];
        CHECK(m.type != EditorType::Empty);
        CHECK(m.type != EditorType::None);
        CHECK(m.name != nullptr && m.name[0] != '\0');
        for (const char* p = m.name; *p; ++p)
            CHECK(isAsciiPrintable(*p));
        CHECK(isAsciiPrintable(m.icon));
        for (int j = i + 1; j < ui::kEditorKindCount; ++j)
        {
            CHECK(m.type != table[j].type);
            CHECK(m.icon != table[j].icon);
        }
    }

    // 查表：返回的指针就是表内项；名字 / 图标 / 可用性 / 多实例 / 绘制入口一致。
    for (int i = 0; i < ui::kEditorKindCount; ++i)
    {
        const ui::EditorMeta& m = table[i];
        const ui::EditorMeta* hit = ui::editorMeta(m.type);
        CHECK(hit == &m);
        if (hit)
        {
            CHECK(std::string(ui::editorDisplayName(m.type)) == m.name);
            CHECK(ui::editorIcon(m.type) == m.icon);
            CHECK(ui::editorAvailable(m.type) == m.available);
            CHECK(ui::editorAllowsMultiInstance(m.type) == m.multiInstance);
            CHECK(ui::editorDrawFn(m.type) == m.draw);
        }
    }
}

void testAvailability()
{
    // 9 个可用编辑器 + Edit 预留不可用。
    int availableCount = 0;
    for (int i = 0; i < ui::kEditorKindCount; ++i)
    {
        if (ui::editorTable()[i].available) ++availableCount;
    }
    CHECK_EQ(availableCount, 9);
    CHECK(!ui::editorAvailable(EditorType::Edit));
    for (EditorType t : {EditorType::View3D, EditorType::Outliner, EditorType::Properties,
                         EditorType::Periodic, EditorType::Energy, EditorType::Schematic2D,
                         EditorType::Library, EditorType::Output, EditorType::Preferences})
        CHECK(ui::editorAvailable(t));

    // Q8：View3D 单实例；其余可用编辑器多实例；Edit 预留 false。
    CHECK(!ui::editorAllowsMultiInstance(EditorType::View3D));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Outliner));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Properties));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Periodic));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Energy));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Schematic2D));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Library));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Output));
    CHECK(ui::editorAllowsMultiInstance(EditorType::Preferences));
    CHECK(!ui::editorAllowsMultiInstance(EditorType::Edit));
}

// 测试用假绘制入口（只验证 setEditorDrawFn 能改表项并被 editorDrawFn / editorTable 看到）。
void dummyDraw(const app::Rect&, ui::EditorInstanceState&, const ui::EditorDrawEnv&) {}

void testSetDrawFn()
{
    // 初态：未绑定（迁移动画前全 nullptr；此处断言与表项一致，不写死 nullptr）。
    const ui::EditorMeta* before = ui::editorMeta(EditorType::Periodic);
    CHECK(before != nullptr);
    CHECK(ui::editorDrawFn(EditorType::Periodic) == before->draw);

    ui::setEditorDrawFn(EditorType::Periodic, &dummyDraw);
    CHECK(ui::editorDrawFn(EditorType::Periodic) == &dummyDraw);
    CHECK(ui::editorMeta(EditorType::Periodic)->draw == &dummyDraw);
    // 仅目标项变化，其他项不受影响。
    CHECK(ui::editorDrawFn(EditorType::View3D) == ui::editorMeta(EditorType::View3D)->draw);
    CHECK(ui::editorDrawFn(EditorType::Energy) == ui::editorMeta(EditorType::Energy)->draw);

    // 未知类型：不崩、无效果。
    ui::setEditorDrawFn(EditorType::Empty, &dummyDraw);
    CHECK(ui::editorMeta(EditorType::Empty) == nullptr);
    CHECK(ui::editorDrawFn(EditorType::Empty) == nullptr);

    // 还原，避免影响同进程其他断言。
    ui::setEditorDrawFn(EditorType::Periodic, before->draw);
    CHECK(ui::editorDrawFn(EditorType::Periodic) == before->draw);
}

void testUnknownAndTheme()
{
    // 未收录类型：不崩，有安全默认。
    CHECK(ui::editorMeta(EditorType::Empty) == nullptr);
    CHECK(ui::editorMeta(EditorType::None) == nullptr);
    CHECK(std::string(ui::editorDisplayName(EditorType::Empty)) == "Unknown");
    CHECK(ui::editorIcon(EditorType::None) == '?');
    CHECK(!ui::editorAvailable(EditorType::Empty));
    CHECK(!ui::editorAllowsMultiInstance(EditorType::Empty));
    CHECK(ui::editorDrawFn(EditorType::Empty) == nullptr);

    // 最小主题：6 个颜色分量都在 [0,1]，且 6 色两两不同。
    const ui::ThemeColor colors[6] = {
        ui::kThemeMin.background, ui::kThemeMin.panel, ui::kThemeMin.text,
        ui::kThemeMin.textMuted, ui::kThemeMin.selected, ui::kThemeMin.error,
    };
    for (const ui::ThemeColor& c : colors)
    {
        CHECK(c.r >= 0.0f && c.r <= 1.0f);
        CHECK(c.g >= 0.0f && c.g <= 1.0f);
        CHECK(c.b >= 0.0f && c.b <= 1.0f);
    }
    for (int i = 0; i < 6; ++i)
    {
        for (int j = i + 1; j < 6; ++j)
        {
            const bool same = (colors[i].r == colors[j].r) &&
                              (colors[i].g == colors[j].g) &&
                              (colors[i].b == colors[j].b);
            CHECK(!same);
        }
    }
}

} // namespace

int main()
{
    testTable();
    testAvailability();
    testSetDrawFn();
    testUnknownAndTheme();
    TEST_MAIN_END();
}
