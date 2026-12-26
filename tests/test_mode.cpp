// tests/test_mode.cpp
// 阶段 E（D45）：模式枚举与 Esc 优先级（app/mode.*）。
//
// 只链 app/mode.cpp —— 没有窗口 / ImGui / GL。
// 覆盖 Vim UI 计划 §4.5 的 7 条优先级，尤其是：
//   - Command 下的补全弹窗先于取消整行
//   - 浮层 / 面板先于原子选中
//   - 选中先于 Edit → Normal
//   - Normal 无浮层无选中 → 打开选择器（不再退出程序）
//   - Startup → 无操作

#include "check.h"

#include "app/mode.h"

namespace
{

app::EscContext makeCtx(app::Mode mode)
{
    app::EscContext ctx;
    ctx.mode = mode;
    return ctx;
}

}   // namespace

int main()
{
    using app::EscAction;
    using app::Mode;

    // 1. Command：补全弹窗先关，其次取消输入
    {
        app::EscContext ctx = makeCtx(Mode::Command);
        CHECK(app::decideEsc(ctx) == EscAction::CancelCommand);
        ctx.completionOpen = true;
        CHECK(app::decideEsc(ctx) == EscAction::CloseCompletion);
        // Command 里即使还有面板 / 选中，也先处理命令输入（优先级 1）
        ctx.panelOpen = true;
        ctx.hasSelection = true;
        CHECK(app::decideEsc(ctx) == EscAction::CloseCompletion);
    }

    // 2. 浮层（Output / 选择器）高于面板与选中
    {
        app::EscContext ctx = makeCtx(Mode::Normal);
        ctx.overlayOpen = true;
        ctx.panelOpen = true;
        ctx.hasSelection = true;
        CHECK(app::decideEsc(ctx) == EscAction::CloseOverlay);
    }

    // 3. 面板高于选中
    {
        app::EscContext ctx = makeCtx(Mode::Normal);
        ctx.panelOpen = true;
        ctx.hasSelection = true;
        CHECK(app::decideEsc(ctx) == EscAction::ClosePanel);
    }

    // 4. 选中（保留旧行为）高于 Edit → Normal 与 Normal 选择器
    {
        app::EscContext ctx = makeCtx(Mode::Normal);
        ctx.hasSelection = true;
        CHECK(app::decideEsc(ctx) == EscAction::ClearSelection);

        app::EscContext edit = makeCtx(Mode::Edit);
        edit.hasSelection = true;
        CHECK(app::decideEsc(edit) == EscAction::ClearSelection);
    }

    // 5. Edit 无选中无浮层 → 回 Normal
    {
        app::EscContext ctx = makeCtx(Mode::Edit);
        CHECK(app::decideEsc(ctx) == EscAction::ExitEdit);
    }

    // 6. Normal 无浮层无选中 → 打开 Panels & Views 选择器
    {
        app::EscContext ctx = makeCtx(Mode::Normal);
        CHECK(app::decideEsc(ctx) == EscAction::OpenSwitcher);
    }

    // 7. Startup → 无操作
    {
        app::EscContext ctx = makeCtx(Mode::Startup);
        CHECK(app::decideEsc(ctx) == EscAction::None);
    }

    // 模式名（状态 / 调试输出用）
    CHECK_EQ(std::string(app::modeName(Mode::Startup)), std::string("Startup"));
    CHECK_EQ(std::string(app::modeName(Mode::Normal)),  std::string("Normal"));
    CHECK_EQ(std::string(app::modeName(Mode::Command)), std::string("Command"));
    CHECK_EQ(std::string(app::modeName(Mode::Edit)),    std::string("Edit"));

    // 枚举值保持 D43–D44 的整数顺序（ShellMode 别名兼容旧状态）
    CHECK_EQ(static_cast<int>(Mode::Startup), 0);
    CHECK_EQ(static_cast<int>(Mode::Normal),  1);
    CHECK_EQ(static_cast<int>(Mode::Command), 2);
    CHECK_EQ(static_cast<int>(Mode::Edit),    3);

    TEST_MAIN_END();
}
