// src/app/mode.cpp
// 阶段 E（D45）：Esc 优先级实现。纯逻辑，无任何外部依赖。

#include "app/mode.h"

namespace app
{

EscAction decideEsc(const EscContext& ctx)
{
    // 1. Command 输入中：补全列表先关，其次取消整行输入
    if (ctx.mode == Mode::Command)
        return ctx.completionOpen ? EscAction::CloseCompletion : EscAction::CancelCommand;

    // 2 + 3. 浮层 / 面板：Esc 永远先关最上层叠层，不穿透到下面的选中 / 视图
    if (ctx.overlayOpen)
        return EscAction::CloseOverlay;
    if (ctx.panelOpen)
        return EscAction::ClosePanel;

    // 4. 有选中先清选中（第 21 天之前的旧行为保留）
    if (ctx.hasSelection)
        return EscAction::ClearSelection;

    // 5. Edit → Normal（阶段 G）：注意 Edit 有自己的优先级，位于选中之后
    if (ctx.mode == Mode::Edit)
        return EscAction::ExitEdit;

    // 6. Normal 无浮层无选中：打开 Panels & Views 选择器。不再退出程序。
    if (ctx.mode == Mode::Normal)
        return EscAction::OpenSwitcher;

    // 7. Startup：无操作（启动页的 Esc 不关窗也不退出）
    return EscAction::None;
}

const char* modeName(Mode mode)
{
    switch (mode)
    {
    case Mode::Startup: return "Startup";
    case Mode::Normal:  return "Normal";
    case Mode::Command: return "Command";
    case Mode::Edit:    return "Edit";
    default:            return "Normal";
    }
}

}   // namespace app
