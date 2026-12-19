// src/chemistry/aufbau_order.cpp
// 第 29 天：Aufbau 顺序由规则生成（枚举 (n,l) 后按 (n+l, n, l) 排序，取满 118 电子）。
//
// 为什么不是手写 19 项表：
//   - 手写表每加一项都要人对，规则生成的顺序可以由单测反证；
//   - 例外（Cr 3d5 4s1 这类）是「排序之后」的补丁（exceptions[Z]），不能反过来污染顺序。
//
// 分层：chemistry/ 不 include glad / GLFW / ImGui / glm。

#include "chemistry/aufbau_order.h"

#include <algorithm>

namespace chemistry
{

namespace
{

// 一次构建：枚举 n=1..7、l=0..n-1，按 (n+l, n, l) 升序，取到累计容量 = 118 为止。
std::vector<Subshell> buildAufbauOrder()
{
    struct Candidate
    {
        int n = 0;
        int l = 0;
    };

    std::vector<Candidate> candidates;
    for (int n = 1; n <= 7; ++n)
    {
        for (int l = 0; l < n; ++l)
            candidates.push_back(Candidate{ n, l });
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b)
              {
                  const int sumA = a.n + a.l;
                  const int sumB = b.n + b.l;
                  if (sumA != sumB) return sumA < sumB;   // 先 n+l 小
                  if (a.n != b.n)   return a.n < b.n;     // 再 n 小
                  return a.l < b.l;                       // 最后 l 小
              });

    // 第一周期只有 1s；最后第 7 周期填到 7p 正好累计 118 个电子。
    std::vector<Subshell> order;
    order.reserve(19);
    int cumulative = 0;
    for (const Candidate& c : candidates)
    {
        if (cumulative >= 118) break;
        Subshell s;
        s.n    = c.n;
        s.l    = c.l;
        s.rank = static_cast<int>(order.size());
        cumulative += s.capacity();
        order.push_back(s);
    }
    return order;
}

} // namespace

const std::vector<Subshell>& aufbauSubshells()
{
    // 函数内静态常量：C++11 起局部静态初始化是线程安全的，只执行一次。
    // 返回 const 引用，调用方拿到的永远是同一块内存（不每帧拷贝/分配）。
    static const std::vector<Subshell> order = buildAufbauOrder();
    return order;
}

int capacityOfL(int l)
{
    if (l < 0) return 0;
    return 2 * (2 * l + 1);
}

int shellCapacity(int n)
{
    if (n < 1) return 0;
    return 2 * n * n;
}

char subshellLetter(int l)
{
    switch (l)
    {
    case 0: return 's';
    case 1: return 'p';
    case 2: return 'd';
    case 3: return 'f';
    default: return '?';
    }
}

std::string subshellName(int n, int l)
{
    return std::to_string(n) + std::string(1, subshellLetter(l));
}

std::string subshellName(const Subshell& s)
{
    return subshellName(s.n, s.l);
}

bool parseSubshell(const std::string& text, Subshell* out)
{
    if (out == nullptr || text.size() < 2 || text.size() > 3) return false;

    int l = -1;
    switch (text.back())
    {
    case 's': l = 0; break;
    case 'p': l = 1; break;
    case 'd': l = 2; break;
    case 'f': l = 3; break;
    default:  return false;
    }

    // 最后一位已是字母，前面必须全是数字（1..7 由下面的范围检查兜底）
    int n = 0;
    for (std::size_t i = 0; i + 1 < text.size(); ++i)
    {
        const char c = text[i];
        if (c < '0' || c > '9') return false;
        n = n * 10 + (c - '0');
    }
    if (n < 1 || n > 7 || l >= n) return false;

    Subshell parsed;
    parsed.n    = n;
    parsed.l    = l;
    parsed.rank = 0;
    for (const Subshell& s : aufbauSubshells())
    {
        if (s.n == n && s.l == l)
        {
            parsed.rank = s.rank;
            break;
        }
    }

    *out = parsed;
    return true;
}

} // namespace chemistry
