// src/ui/command_line.cpp
// 阶段 E（D45）：Command 模式输入处理 + 补全弹窗绘制。
//
// 不画 Command 行的底色 / 提示（那是 shell 的事），只画冒号、输入文本、光标与候选列表，
// 这样 shell 仍保留「状态消息优先占命令行行」的单一判断。

#include "ui/command_line.h"

#include "app/command.h"
#include "ui/theme.h"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace ui
{
namespace
{

constexpr std::size_t kMaxHistory = 100;

void clearCompletion(CommandLineState& st)
{
    st.candidates.clear();
    st.candidateIndex = -1;
    st.candidateStart = 0;
}

void applyCandidate(CommandLineState& st)
{
    if (st.candidates.empty() || st.candidateIndex < 0 ||
        st.candidateIndex >= static_cast<int>(st.candidates.size()))
        return;
    if (st.candidateStart > st.buffer.size())
        return;

    st.buffer.erase(st.candidateStart);
    st.buffer += st.candidates[static_cast<std::size_t>(st.candidateIndex)];
    st.buffer += ' ';
}

bool startCompletion(CommandLineState& st)
{
    std::vector<std::string> cands = app::CommandRegistry::complete(st.buffer);
    if (cands.empty())
        return false;

    std::size_t start = st.buffer.find_first_not_of(" \t");
    if (start == std::string::npos)
        start = 0;

    st.candidateStart = start;
    st.candidates = std::move(cands);
    st.candidateIndex = 0;
    applyCandidate(st);

    // 唯一候选直接填入并关闭弹窗；多个候选才显示列表并继续用 Tab 循环
    if (st.candidates.size() == 1)
        clearCompletion(st);
    return true;
}

void cycleCompletion(CommandLineState& st, bool backward)
{
    const int n = static_cast<int>(st.candidates.size());
    if (n <= 0)
        return;
    const int delta = backward ? -1 : 1;
    st.candidateIndex = (st.candidateIndex + delta + n) % n;
    applyCandidate(st);
}

}   // namespace

void resetCommandLine(CommandLineState& st)
{
    st.buffer.clear();
    st.historyPos = -1;
    st.draft.clear();
    clearCompletion(st);
}

void pushCommandHistory(CommandLineState& st, const std::string& line)
{
    if (line.empty())
        return;
    if (!st.history.empty() && st.history.back() == line)
        return;
    st.history.push_back(line);
    if (st.history.size() > kMaxHistory)
        st.history.erase(st.history.begin(),
                         st.history.begin() + static_cast<std::ptrdiff_t>(st.history.size() - kMaxHistory));
}

CommandLineEvent handleCommandLineInput(CommandLineState& st, bool* editedOut)
{
    ImGuiIO& io = ImGui::GetIO();
    bool edited = false;

    auto markEdited = [&]() { edited = true; };

    // Esc：先关补全弹窗；没有弹窗才取消整条命令
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        if (!st.candidates.empty())
        {
            clearCompletion(st);
        }
        else
        {
            if (editedOut != nullptr) *editedOut = false;
            io.InputQueueCharacters.resize(0);
            return CommandLineEvent::Cancel;
        }
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
        ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false))
    {
        if (editedOut != nullptr) *editedOut = true;
        io.InputQueueCharacters.resize(0);
        return CommandLineEvent::Submit;
    }

    // Tab / Shift+Tab：补全命令名并循环候选
    if (ImGui::IsKeyPressed(ImGuiKey_Tab, false))
    {
        if (st.candidates.empty())
        {
            if (startCompletion(st))
                markEdited();
        }
        else
        {
            cycleCompletion(st, io.KeyShift);
            markEdited();
        }
    }

    // Up / Down：命令行历史
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false))
    {
        if (!st.history.empty())
        {
            if (st.historyPos == -1)
            {
                st.draft = st.buffer;
                st.historyPos = static_cast<int>(st.history.size()) - 1;
            }
            else if (st.historyPos > 0)
            {
                --st.historyPos;
            }
            st.buffer = st.history[static_cast<std::size_t>(st.historyPos)];
            clearCompletion(st);
            markEdited();
        }
    }
    else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false))
    {
        if (st.historyPos != -1)
        {
            if (st.historyPos + 1 < static_cast<int>(st.history.size()))
            {
                ++st.historyPos;
                st.buffer = st.history[static_cast<std::size_t>(st.historyPos)];
            }
            else
            {
                st.historyPos = -1;
                st.buffer = st.draft;
            }
            clearCompletion(st);
            markEdited();
        }
    }

    // Ctrl+U 清空整行；Ctrl+W 删掉前一个词
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_U, false))
    {
        if (!st.buffer.empty())
        {
            st.buffer.clear();
            markEdited();
        }
        clearCompletion(st);
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_W, false))
    {
        std::size_t cut = st.buffer.size();
        while (cut > 0 && std::isspace(static_cast<unsigned char>(st.buffer[cut - 1]))) --cut;
        while (cut > 0 && !std::isspace(static_cast<unsigned char>(st.buffer[cut - 1]))) --cut;
        if (cut < st.buffer.size())
        {
            st.buffer.erase(cut);
            markEdited();
        }
        clearCompletion(st);
    }

    // Backspace（支持按住连删）
    if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true))
    {
        if (!st.buffer.empty())
        {
            st.buffer.pop_back();
            markEdited();
        }
        clearCompletion(st);
    }

    // 可打印字符：从 ImGui 的字符队列取（GLFW 字符回调已灌进来）
    if (io.InputQueueCharacters.Size > 0)
    {
        for (int i = 0; i < io.InputQueueCharacters.Size; ++i)
        {
            const unsigned int c = static_cast<unsigned int>(io.InputQueueCharacters[i]);
            if (c >= 32 && c <= 126)
            {
                st.buffer.push_back(static_cast<char>(c));
                markEdited();
            }
        }
        io.InputQueueCharacters.resize(0);
        clearCompletion(st);
        st.historyPos = -1;
    }

    if (editedOut != nullptr)
        *editedOut = edited;
    return CommandLineEvent::None;
}

void drawCommandInput(ImDrawList* dl, float width, float height, float textH,
                      const CommandLineState& st)
{
    if (dl == nullptr)
        return;

    const float y0 = height - theme::kCommandLineH;
    const float ty = y0 + (theme::kCommandLineH - textH) * 0.5f;
    const float colonX = theme::kPadX;
    dl->AddText(ImVec2(colonX, ty), theme::kAccentAmber, ":");

    const float textX = colonX + ImGui::CalcTextSize(":").x + 4.0f;
    const float maxX = width - theme::kPadX;
    const float availW = std::max(0.0f, maxX - textX);

    // 太长时只显示尾部（输入仍在缓冲里完整保留）
    std::string shown = st.buffer;
    float skip = 0.0f;
    float shownW = ImGui::CalcTextSize(shown.c_str()).x;
    while (shownW > availW && !shown.empty())
    {
        skip += ImGui::CalcTextSize(shown.c_str(), shown.c_str() + 1).x;
        shown.erase(0, 1);
        shownW = ImGui::CalcTextSize(shown.c_str()).x;
    }

    dl->PushClipRect(ImVec2(textX, y0 + 1.0f), ImVec2(maxX, height - 1.0f), true);
    dl->AddText(ImVec2(textX - skip, ty), theme::kText, shown.c_str());

    const bool blinkOn = std::fmod(static_cast<float>(ImGui::GetTime()), 1.0f) < 0.65f;
    if (blinkOn)
    {
        const float caretX = std::min(textX + shownW, maxX - 6.0f);
        dl->AddRectFilled(ImVec2(caretX, ty), ImVec2(caretX + 6.0f, ty + textH), theme::kText);
    }
    dl->PopClipRect();

    // ---------- 补全弹窗（命令行上方，最多 8 行）----------
    if (st.candidates.size() < 2 || st.candidateIndex < 0)
        return;

    const int total = static_cast<int>(st.candidates.size());
    const int maxRows = 8;
    const int rows = std::min(total, maxRows);
    int first = 0;
    if (st.candidateIndex >= rows)
        first = st.candidateIndex - rows + 1;
    if (first + rows > total)
        first = total - rows;
    first = std::max(0, first);

    const float rowH = textH + 6.0f;
    float popupW = 160.0f;
    for (const std::string& c : st.candidates)
        popupW = std::max(popupW, ImGui::CalcTextSize(c.c_str()).x + 26.0f);
    popupW = std::min(popupW, std::max(120.0f, width - 2.0f * theme::kPadX));

    const float x = theme::kPadX;
    const float bottom = y0 - 4.0f;
    const float top = bottom - rowH * static_cast<float>(rows);

    dl->AddRectFilled(ImVec2(x, top), ImVec2(x + popupW, bottom), theme::kPanelBg);
    dl->AddRect(ImVec2(x, top), ImVec2(x + popupW, bottom), theme::kBorder, 0.0f, 0, 1.0f);

    for (int row = 0; row < rows; ++row)
    {
        const int idx = first + row;
        const float ry = top + static_cast<float>(row) * rowH;
        const bool selected = (idx == st.candidateIndex);

        if (selected)
        {
            dl->AddRectFilled(ImVec2(x + 1.0f, ry + 1.0f),
                              ImVec2(x + popupW - 1.0f, ry + rowH - 1.0f),
                              theme::kSelectedBg);
            dl->AddRectFilled(ImVec2(x + 1.0f, ry + 1.0f),
                              ImVec2(x + 3.0f, ry + rowH - 1.0f),
                              theme::kAccentCyan);
        }

        dl->AddText(ImVec2(x + 12.0f, ry + (rowH - textH) * 0.5f),
                    selected ? theme::kAccentCyan : theme::kSubText,
                    st.candidates[static_cast<std::size_t>(idx)].c_str());
    }
}

}   // namespace ui
