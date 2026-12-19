// tests/check.h
// 第 27 天：极简断言宏 —— 不引入第三方测试框架。
//
// 每个测试文件是一个独立可执行文件（main 里最后调 TEST_MAIN_END()）：
//   全部通过 exit 0；任一失败在 stderr 打出 文件:行号 与原因，exit 1。
// CTest 只看退出码，所以这两个测试在 CI 上不需要额外解析输出。
//
// 为什么手写而不是拉 Catch2 / GoogleTest：
//   整个项目只有两个数据层测试、几十条断言；外部框架给构建增加一个
//   下载/依赖步骤，收益只是更好看的输出。

#pragma once

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace test
{

inline int checks   = 0;
inline int failures = 0;

inline void reportFailure(const char* file, int line, const std::string& message)
{
    ++failures;
    std::cerr << file << ":" << line << ": FAIL: " << message << "\n";
}

} // namespace test

// 布尔条件
#define CHECK(cond)                                                          \
    do {                                                                     \
        ++test::checks;                                                      \
        if (!(cond)) test::reportFailure(__FILE__, __LINE__, #cond);         \
    } while (0)

// 相等比较（两边都要能用 operator<< 打印）
#define CHECK_EQ(actual, expected)                                           \
    do {                                                                     \
        ++test::checks;                                                      \
        const auto& a_ = (actual);                                           \
        const auto& e_ = (expected);                                         \
        if (!(a_ == e_))                                                     \
        {                                                                    \
            std::ostringstream os_;                                          \
            os_ << #actual << " == " << #expected                            \
                << "   (got " << a_ << ", expected " << e_ << ")";           \
            test::reportFailure(__FILE__, __LINE__, os_.str());              \
        }                                                                    \
    } while (0)

// 浮点近似比较
#define CHECK_NEAR(actual, expected, eps)                                    \
    do {                                                                     \
        ++test::checks;                                                      \
        const double a_ = static_cast<double>(actual);                       \
        const double e_ = static_cast<double>(expected);                     \
        if (std::fabs(a_ - e_) > static_cast<double>(eps))                   \
        {                                                                    \
            std::ostringstream os_;                                          \
            os_ << #actual << " ~= " << #expected                            \
                << "   (got " << a_ << ", expected " << e_                  \
                << " +- " << (eps) << ")";                                   \
            test::reportFailure(__FILE__, __LINE__, os_.str());              \
        }                                                                    \
    } while (0)

// 字符串包含（报错信息定位用：loader 的报错必须带字段/下标）
#define CHECK_CONTAINS(text, needle)                                         \
    do {                                                                     \
        ++test::checks;                                                      \
        const std::string t_ = (text);                                       \
        if (t_.find(needle) == std::string::npos)                            \
        {                                                                    \
            test::reportFailure(__FILE__, __LINE__,                          \
                                std::string("expected to contain: ") +       \
                                std::string(needle) + "\n       in: " + t_); \
        }                                                                    \
    } while (0)

// main() 最后一行：打印汇总并以退出码告诉 CTest 成败
#define TEST_MAIN_END()                                                      \
    std::cout << (test::failures == 0 ? "OK" : "FAILED")                     \
              << "   (" << test::checks << " checks, "                       \
              << test::failures << " failures)\n";                           \
    return test::failures == 0 ? 0 : 1
