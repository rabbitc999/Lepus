#include "../source/lepus_i18n.hpp"
#include "../source/lepus_temp.hpp"
/**
 * @file native_development.cpp
 * @brief 原生 LSP、格式化及开发进程服务，复用编译器诊断和宏展开。
 */
#include "native_development.hpp"
#include "../source/console/utf8.hpp"
#include "../source/json/json.hpp"
#include "../source/syntax/source_text.hpp"
#include "../source/lepus_generic.hpp"
#include "../source/macro/signature.hpp"
#include <limits>
#include <cstdlib>
#include "../source/lepus_package.hpp"
#include "../source/lepus_module.hpp"
#include "../source/lepus_diagnostics.hpp"
#include "../source/lepus_aot_llvm.hpp"
#include "../source/lepus_aot_target.hpp"
#include <miniz_tinfl.h>
#include "../source/toml/toml.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <ctime>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <thread>
#include <atomic>
#include <memory>
#include <mutex>
#include <future>
#include "native_lsp_scheduler.hpp"
#include "native_lsp_budget.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#include <winhttp.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

const char *lepus_development_tool(const char *name);
namespace lepus_development
{
namespace
{
namespace fs = std::filesystem;
using J = json::Value;
using A = json::Array;
/**
 * @brief 用键值对构造 JSON 对象。
 * @param values 初始化键值对列表，为空时构造空对象。
 * @return 构造得到的 JSON 对象。
 */
J object(std::initializer_list<std::pair<std::string, J>> values = {})
{
    json::Object o;
    for (auto &p : values)
        o[p.first] = p.second;
    return J(std::move(o));
}
/**
 * @brief 按键名从 JSON 对象读取成员，找不到时返回静态空值。
 * @param v 待查询的 JSON 值。
 * @param key 成员键名。
 * @return 匹配的成员引用，或静态空 JSON 值。
 */
const J &get(const J &v, const char *key)
{
    static const J empty;
    auto p = v.find(key);
    return p ? *p : empty;
}
/**
 * @brief 读取 JSON 字符串内容。
 * @param v 待读取的 JSON 值。
 * @return 字符串内容；非字符串或缺失时返回空串。
 */
std::string str(const J &v)
{
    auto s = v.asString();
    return s ? std::string(*s) : std::string();
}
/**
 * @brief 读取 JSON 对象指定键的字符串内容。
 * @param v 待查询的 JSON 值。
 * @param key 成员键名。
 * @return 字符串内容；键不存在或值非字符串时返回空串。
 */
std::string str(const J &v, const char *key) { return str(get(v, key)); }
/**
 * @brief 取得 JSON 数组内容，非数组时返回静态空数组。
 * @param v 待读取的 JSON 值。
 * @return 数组引用或静态空数组。
 */
const A &array(const J &v)
{
    static const A empty;
    auto p = v.asArray();
    return p ? *p : empty;
}
/**
 * @brief 将 JSON 数值转换为整数。
 * @param v 待读取的 JSON 值。
 * @param fallback 无法取得整数时的默认值。
 * @return 转换后的整数值，失败时返回 fallback。
 */
int integer(const J &v, int fallback = 0) { return int(v.intOr(fallback)); }
/**
 * @brief 去除文本首尾的空格、制表符与换行符。
 * @param s 待处理的文本。
 * @return 去除首尾空白后的文本；全为空白时返回空串。
 */
std::string trim(const std::string &s)
{
    auto a = s.find_first_not_of(" \t\r\n");
    return a == s.npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}
/**
 * @brief 判断文本是否以指定前缀开头。
 * @param s 待检查的文本。
 * @param p 待匹配的前缀。
 * @return 具有该前缀时为 true，否则为 false。
 */
bool starts(const std::string &s, const std::string &p)
{
    return s.compare(0, p.size(), p) == 0;
}
/**
 * @brief 判断文本是否以指定后缀结尾。
 * @param s 待检查的文本。
 * @param p 待匹配的后缀。
 * @return 具有该后缀时为 true，否则为 false。
 */
bool ends(const std::string &s, const std::string &p)
{
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
/**
 * @brief 以二进制方式读取文件全文，并去掉开头的 UTF-8 BOM。
 * @param p 待读取的文件路径。
 * @return 文件文本内容；无法打开时抛出运行时错误。
 */
std::string read(const fs::path &p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in)
        throw std::runtime_error("无法读取：" + p.u8string());
    std::string s((std::istreambuf_iterator<char>(in)), {});
    if (starts(s, "\xef\xbb\xbf"))
        s.erase(0, 3);
    return s;
}
/**
 * @brief 以二进制方式将文本写入文件，失败时抛出运行时错误。
 * @param p 目标文件路径。
 * @param s 待写入的文本。
 */
void write(const fs::path &p, const std::string &s)
{
    std::ofstream out(p, std::ios::binary);
    out << s;
    out.close();
    if (!out)
        throw std::runtime_error("无法写入：" + p.u8string());
}
/**
 * @brief 将 JSON 文本解析为结构化值。
 * @param s 待解析的 JSON 文本。
 * @return 解析得到的 JSON 值；语法无效时抛出运行时错误。
 */
J parse(const std::string &s)
{
    auto p = json::parse(s);
    if (!p.ok())
        throw std::runtime_error("无效 JSON");
    return *p.value;
}
/**
 * @brief 读取并解析 TOML 工程配置清单。
 * @param p 配置文件路径。
 * @return 解析得到的 TOML 值；读取或解析失败时抛出运行时错误。
 */
toml::Value manifest(const fs::path &p)
{
    auto data = toml::parse(read(p));
    if (!data.ok())
        throw std::runtime_error("无效 TOML：" + p.u8string());
    return *data.value;
}
/**
 * @brief 按键名从 TOML 表读取字段，找不到时返回静态空值。
 * @param v 待查询的 TOML 值。
 * @param key 字段名。
 * @return 匹配的字段引用，或静态空 TOML 值。
 */
const toml::Value &field(const toml::Value &v, const char *key)
{
    static const toml::Value empty;
    auto p = v.find(key);
    return p ? *p : empty;
}
/**
 * @brief 读取 TOML 字符串字段的内容。
 * @param v 待读取的 TOML 值。
 * @return 字符串内容；非字符串时返回空串。
 */
std::string text(const toml::Value &v)
{
    auto p = v.asString();
    return p ? std::string(*p) : "";
}
/**
 * @brief 将路径转换为规范化绝对路径；解析失败时退回字典序规范化。
 * @param p 待规范化的路径。
 * @return 规范化后的绝对路径。
 */
fs::path normalizedPath(const fs::path &p)
{
    std::error_code ec;
    auto value = fs::weakly_canonical(p, ec);
    return ec ? fs::absolute(p).lexically_normal() : value;
}
struct Temporary
{
    fs::path path;
    /**
     * @brief 在仓库临时根目录下创建唯一的进程专用临时目录。
     * @note 最多重试一百次，仍失败时抛出运行时错误。
     */
    Temporary()
    {
#ifdef _WIN32
        const auto process = GetCurrentProcessId();
#else
        const auto process = getpid();
#endif
        static std::atomic<std::uint64_t> next{0};
        const auto prefix = "lepus-native-" + std::to_string(process) + "-"
            + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-";
        for (int attempt = 0; attempt < 100; ++attempt)
        {
            path = lepus_temp::root() / (prefix + std::to_string(next.fetch_add(1, std::memory_order_relaxed)));
            if (fs::create_directory(path))
                return;
        }
        throw std::runtime_error("无法创建临时目录");
    }
    /**
     * @brief 递归删除本次创建的临时目录及其内容。
     */
    ~Temporary()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};
struct Execution
{
    int code = 1;
    std::string output, error;
    bool cancelled = false;
};
// 文件管道避免子进程填满 stdout/stderr 管道；超时终止整个进程树。
/**
 * @brief 以文件重定向标准输入输出执行外部命令，超时或取消时终止整个进程树。
 * @param args 命令行参数列表，首项为可执行程序。
 * @param cwd 子进程工作目录，为空时沿用当前目录。
 * @param input 写入子进程标准输入的内容。
 * @param timeout 执行超时秒数。
 * @param cancelled 可选的取消检查回调。
 * @return 包含退出码、标准输出、标准错误及取消标记的执行结果。
 */
Execution execute(const std::vector<std::string> &args, const fs::path &cwd,
                  const std::string &input = "", double timeout = 30,
                  const std::function<bool()> &cancelled = {})
{
    Temporary temp;
    write(temp.path / "in", input);
    Execution result;
#ifdef _WIN32
    SECURITY_ATTRIBUTES security{ sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
    HANDLE hin =
        CreateFileW((temp.path / "in").c_str(), GENERIC_READ, FILE_SHARE_READ,
                    &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE hout =
        CreateFileW((temp.path / "out").c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                    &security, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    HANDLE herr =
        CreateFileW((temp.path / "err").c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                    &security, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hin == INVALID_HANDLE_VALUE || hout == INVALID_HANDLE_VALUE || herr == INVALID_HANDLE_VALUE)
    {
        if (hin != INVALID_HANDLE_VALUE)
            CloseHandle(hin);
        if (hout != INVALID_HANDLE_VALUE)
            CloseHandle(hout);
        if (herr != INVALID_HANDLE_VALUE)
            CloseHandle(herr);
        throw std::runtime_error("无法创建进程输入输出");
    }
    std::wstring command;
    for (auto &arg : args)
    {
        if (!command.empty())
            command += L' ';
        command += tool_console::quoteArgument(fs::u8path(arg).wstring());
    }
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = hin;
    si.hStdOutput = hout;
    si.hStdError = herr;
    PROCESS_INFORMATION pi{};
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job)
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits,
                                sizeof(limits));
    BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr,
                             cwd.empty() ? nullptr : cwd.c_str(), &si, &pi);
    CloseHandle(hin);
    CloseHandle(hout);
    CloseHandle(herr);
    if (!ok)
    {
        if (job)
            CloseHandle(job);
        throw std::runtime_error("无法启动：" + args.front());
    }
    if (job && !AssignProcessToJobObject(job, pi.hProcess))
    {
        CloseHandle(job);
        job = nullptr;
    }
    ResumeThread(pi.hThread);
    const auto began = std::chrono::steady_clock::now();
    DWORD status = WAIT_TIMEOUT;
    while ((status = WaitForSingleObject(pi.hProcess, 20)) == WAIT_TIMEOUT)
    {
        if (cancelled && cancelled())
        {
            result.cancelled = true;
            break;
        }
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count() >= timeout) break;
    }
    if (status == WAIT_TIMEOUT)
    {
        if (job)
            TerminateJobObject(job, 1);
        else
            TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, INFINITE);
        if (!result.cancelled) result.error = "timed out";
    }
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    result.code = int(code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (job)
        CloseHandle(job);
#else
    // fork 后只调用进程操作，避免继承其他 LSP 线程持有的 C++ 分配器锁。
    std::vector<char *> values;
    for (const auto &a : args) values.push_back(const_cast<char *>(a.c_str()));
    values.push_back(nullptr);
    const auto inputPath = (temp.path / "in").string(), outputPath = (temp.path / "out").string(),
               errorPath = (temp.path / "err").string(), workingDirectory = cwd.string();
    pid_t child = fork();
    if (child < 0)
        throw std::runtime_error("无法启动子进程");
    if (!child)
    {
        setpgid(0, 0);
        if (!workingDirectory.empty() && chdir(workingDirectory.c_str()))
            _exit(126);
        int in = open(inputPath.c_str(), O_RDONLY),
            out = open(outputPath.c_str(), O_CREAT | O_WRONLY, 0600),
            err = open(errorPath.c_str(), O_CREAT | O_WRONLY, 0600);
        dup2(in, 0);
        dup2(out, 1);
        dup2(err, 2);
        close(in);
        close(out);
        close(err);
        execvp(values[0], values.data());
        _exit(127);
    }
    setpgid(child, child);
    int status = 0;
    auto begin = std::chrono::steady_clock::now();
    while (waitpid(child, &status, WNOHANG) == 0)
    {
        result.cancelled = cancelled && cancelled();
        if (result.cancelled || std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count() > timeout)
        {
            kill(-child, SIGKILL);
            waitpid(child, &status, 0);
            if (!result.cancelled) result.error = "timed out";
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    result.code = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
    result.output = read(temp.path / "out");
    result.error += read(temp.path / "err");
    return result;
}
/**
 * @brief 将本地路径编码为 file:// 形式的 LSP 文档 URI。
 * @param path 待编码的文件或目录路径。
 * @return 百分号转义后的 file URI。
 */
std::string uri(const fs::path &path)
{
    std::string p = normalizedPath(path).generic_u8string(), out = "file://";
    if (p.empty() || p[0] != '/')
        out += '/';
    const char *hex = "0123456789ABCDEF";
    for (unsigned char c : p)
    {
        if (std::isalnum(c) || c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~')
            out += char(c);
        else
        {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}
/**
 * @brief 将 file:// 形式的文档 URI 解码为本地路径。
 * @param value 待解码的 URI。
 * @return 解码后的本地路径；非 file URI 时返回空路径。
 */
fs::path pathOf(const std::string &value)
{
    if (!starts(value, "file://"))
        return {};
    std::string p = value.substr(7), out;
    for (size_t i = 0; i < p.size(); ++i)
    {
        if (p[i] == '%' && i + 2 < p.size() && std::isxdigit(p[i + 1]) && std::isxdigit(p[i + 2]))
        {
            out += char(std::stoi(p.substr(i + 1, 2), nullptr, 16));
            i += 2;
        }
        else
            out += p[i];
    }
#ifdef _WIN32
    if (out.size() > 2 && out[0] == '/' && out[2] == ':')
        out.erase(0, 1);
    else if (!out.empty() && out[0] != '/')
        out = "//" + out;
#endif
    return fs::u8path(out);
}
/**
 * @brief 根据首字节判断指定位置 UTF-8 字符的字节宽度。
 * @param s UTF-8 文本。
 * @param p 字符首字节的位置。
 * @return 该字符占用的字节数（1 至 4）。
 */
size_t charWidth(const std::string &s, size_t p)
{
    unsigned char c = s[p];
    return c < 0x80 ? 1 : c < 0xe0 ? 2 :
                      c < 0xf0     ? 3 :
                                     4;
}
/**
 * @brief 当前请求的行位置索引，仅保存不可变源码；每个工作线程独立。
 */
struct PositionIndex
{
    const std::string *text = nullptr;
    std::vector<size_t> lines;
    /**
     * @brief 记录源码引用并预存各行起始字节偏移。
     * @param source 被引用的不可变源码。
     */
    explicit PositionIndex(const std::string &source) : text(&source), lines{ 0 }
    {
        for (size_t at = 0; at < source.size(); ++at)
            if (source[at] == '\n') lines.push_back(at + 1);
    }
};
thread_local const PositionIndex *activePositions = nullptr;
/**
 * @brief 将文本字节偏移转换为 LSP 的零基行列位置，列按 UTF-16 代码单元计数。
 * @param s 源码文本。
 * @param offset 字节偏移，超出长度时按末尾处理。
 * @return 包含 line 与 character 字段的位置对象。
 */
J position(const std::string &s, size_t offset)
{
    int line = 0, col = 0;
    size_t begin = 0;
    if (activePositions && activePositions->text == &s)
    {
        const auto it = std::upper_bound(activePositions->lines.begin(), activePositions->lines.end(), std::min(offset, s.size()));
        line = int(it - activePositions->lines.begin()) - 1;
        begin = activePositions->lines[size_t(line)];
    }
    for (size_t p = begin; p < std::min(offset, s.size());)
    {
        if (s[p] == '\n')
        {
            ++line;
            col = 0;
            ++p;
        }
        else
        {
            auto w = charWidth(s, p);
            if (p + w > offset)
                break;
            col += w == 4 ? 2 : 1;
            p += w;
        }
    }
    return object({ { "line", line }, { "character", col } });
}
/**
 * @brief 将 LSP 零基行列位置转换为文本字节偏移，列按 UTF-16 代码单元计数。
 * @param s 源码文本。
 * @param pos 含 line 与 character 字段的位置对象。
 * @return 对应的字节偏移；超出文本范围时停在末尾或行尾。
 */
size_t offsetAt(const std::string &s, const J &pos)
{
    int line = std::max(0, integer(get(pos, "line"))),
        col = std::max(0, integer(get(pos, "character")));
    size_t p = 0;
    while (line && p < s.size())
        if (s[p++] == '\n')
            --line;
    while (col && p < s.size() && s[p] != '\n')
    {
        auto w = charWidth(s, p);
        int units = w == 4 ? 2 : 1;
        if (units > col)
            break;
        col -= units;
        p += w;
    }
    return p;
}
/**
 * @brief 将源码中的起止字节偏移转换为 LSP 范围对象。
 * @param s 源码文本。
 * @param a 起始字节偏移。
 * @param b 结束字节偏移。
 * @return 包含 start 与 end 位置的范围对象。
 */
J range(const std::string &s, size_t a, size_t b)
{
    return object({ { "start", position(s, a) }, { "end", position(s, b) } });
}
const std::set<std::string> keywords = {
    "arc", "atom", "cell", "rwlock", "trait", "weak",
    "defer", "scope", "export",
    "_", "unsafe", "__rawSize", "__rawAlign", "bool", "break", "cast", "char",
    "const", "continue", "copy", "drop", "elif", "else",
    "enum", "false", "float32", "float64", "fn", "for",
    "if", "impl", "import", "in", "inline", "int16", "int32",
    "int64", "int8", "interface", "let", "loop", "match", "module",
    "move", "mut", "new", "null", "opcode", "return", "static", "struct",
    "true", "type", "uint16", "uint32", "uint64", "uint8", "void",
    "while", "yield"
};
const std::set<std::string> primitives = {
    "bool", "char", "float32", "float64", "int8", "int16", "int32",
    "int64", "uint8", "uint16", "uint32", "uint64", "void"
};
// 编译期注解（编译器保留名）：补全来源与文档说明。
struct CompileAnnotation
{
    const char *name;
    const char *detail;
    const char *documentation;
};
const std::vector<CompileAnnotation> compileAnnotations = {
    { "MoveOnly", "@MoveOnly", "opcode 禁止复制：声明体只绑定 new 与 drop，不绑定 copy；实现 Closeable 的结构体自动获得" },
    { "CopyOnly", "@CopyOnly", "形参只能接收复制实参：禁止向它传入 move 实参" },
    { "OperatorDerive", "@OperatorDerive(Add)", "关掉该结构体对应运算符接口的全部自动推导（含交换律换边与对偶/取反）" },
    { "OperatorRight", "@OperatorRight(Add)", "只关掉该结构体运算符接口的右向推导（右操作数当接收者那一条）" },
    { "Borrow", "@Borrow(out, in)", "生命周期契约：out 借用 in；来源可写列表 [in1, in2]，目标写保留名 ret 表示返回值" },
    { "StaticSource", "@StaticSource(a)", "生命周期契约：a 的来源按 'static 处理（全局或形参）" },
    { "Native", "@Native(\"C\", \"库\", \"符号\")", "C ABI 导入：从动态库按 C 调用约定导入外部函数" },
    { "Export", "@Export(\"lepus_run\")", "C ABI 导出：把函数按 C 调用约定导出为指定符号（构建命令指定输出库）" },
};
/**
 * @brief 判断文本是否为以字母或下划线开头的 ASCII 标识符。
 * @param s 待检查的文本。
 * @return 合法标识符为 true，否则为 false。
 */
bool identifier(const std::string &s)
{
    return !s.empty() && (std::isalpha((unsigned char)s[0]) || s[0] == '_') && std::all_of(s.begin() + 1, s.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '_';
    });
}
struct Token
{
    std::string word;
    size_t a, b;
    int kind = 0;
};
// 原生编辑期词法扫描器；保留不完整 token，不参与权威编译文法解析。
/**
 * @brief 扫描 Lepus 源码并产生编辑期词法项，保留不完整 token。
 * @param s 待扫描的源码。
 * @param trivia 是否保留空白与注释词法项。
 * @param multilineStrings 是否允许普通字符串跨行。
 * @param expandInterpolation 是否展开字符串插值中的代码与字面片段。
 * @return 按源码顺序排列的词法项序列。
 */
std::vector<Token> lex(const std::string &s, bool trivia = false, bool multilineStrings = false, bool expandInterpolation = false)
{
    std::vector<Token> out;
    size_t i = 0;
    const auto append = [&](size_t a, size_t b, int kind) {
        if (a < b && (trivia || !kind || kind == 10 || kind == 11))
            out.push_back({ s.substr(a, b - a), a, b, kind });
    };
    const auto scan = [&](const auto &self, bool interpolation, unsigned nesting, bool emit) -> void {
        int braces = 0;
        while (i < s.size())
        {
            if (std::isspace((unsigned char)s[i]))
            {
                ++i;
                continue;
            }
            size_t a = i;
            int kind = 0;
            char c = s[i++];
            if (interpolation && c == '}' && braces == 0)
            {
                if (emit) append(a, i, 11);
                return;
            }
            if (c == '{') ++braces;
            if (c == '}') --braces;
            if (c == 'f' && i < s.size() && s[i] == '"' && nesting < 64)
            {
                ++i;
                auto segment = a;
                const bool split = emit && expandInterpolation;
                while (i < s.size())
                {
                    const auto at = i;
                    const auto ch = s[i++];
                    if (ch == '\\' && i < s.size())
                        ++i;
                    else if (ch == '"')
                        break;
                    else if (ch == '{')
                    {
                        if (split)
                        {
                            append(segment, at, 9);
                            append(at, i, 11);
                        }
                        self(self, true, nesting + 1, split);
                        segment = i;
                    }
                }
                if (emit) append(split ? segment : a, i, 9);
                continue;
            }
            if (c == '/' && i < s.size() && (s[i] == '/' || s[i] == '*'))
            {
                kind = 8;
                if (s[i++] == '/')
                {
                    while (i < s.size() && s[i] != '\n')
                        ++i;
                }
                else
                {
                    auto end = s.find("*/", i);
                    i = end == s.npos ? s.size() : end + 2;
                }
            }
            else if (c == '"' || c == '\'')
            {
                kind = 9;
                while (i < s.size() && (multilineStrings || interpolation || s[i] != '\n'))
                {
                    char v = s[i++];
                    if (v == '\\' && i < s.size())
                        ++i;
                    else if (v == c)
                        break;
                }
            }
            else if (std::isdigit((unsigned char)c))
            {
                kind = 10;
                while (i < s.size() && (std::isalnum((unsigned char)s[i]) || s[i] == '_' || s[i] == '.' || ((s[i] == '+' || s[i] == '-') && (s[i - 1] == 'e' || s[i - 1] == 'E'))))
                    ++i;
            }
            else if (std::isalpha((unsigned char)c) || c == '_' || c == '$')
            {
                // `$!FLAG` 写出布尔构建标志：`!` 让它在语法层是普通变量名，词法层把
                // `$!` 与名称切成一个词，着色和悬停都按构建标志处理。
                if (c == '$' && i < s.size() && s[i] == '!') ++i;
                while (i < s.size() && (std::isalnum((unsigned char)s[i]) || s[i] == '_' || s[i] == '$'))
                    ++i;
            }
            else
            {
                for (auto op : { "::", "->", "=>", "...", "==", "!=", "<=", ">=", "++", "--",
                                 "+=", "-=", "*=", "/=", "&&", "||" })
                    if (s.compare(a, std::char_traits<char>::length(op), op) == 0)
                    {
                        i = a + std::char_traits<char>::length(op);
                        break;
                    }
            }
            if (emit) append(a, i, kind);
        }
    };
    scan(scan, false, 0, true);
    return out;
}

/**
 * @brief 判断词法项是否 `$!名称` 形式的布尔构建标志。
 * @param word 词法项的原文。
 * @retval `$!` 后跟合法标识符时为真。
 */
bool buildFlag(const std::string &word)
{
    return word.size() > 2 && starts(word, "$!") && identifier(word.substr(2));
}
/**
 * @brief 从指定下标起按嵌套深度查找与起始分组词匹配的结束位置。
 * @param t 待扫描的词法项数组。
 * @param begin 起始扫描下标。
 * @param open 起始分组词，如 "(" 或 "{"。
 * @param close 对应的结束分组词。
 * @return 闭合词法项之后的下标；未闭合时返回词法项数量。
 */
size_t groupEnd(const std::vector<Token> &t, size_t begin,
                const std::string &open, const std::string &close)
{
    int depth = 0;
    for (size_t i = begin; i < t.size(); ++i)
    {
        if (t[i].word == open)
            ++depth;
        else if (t[i].word == close && !--depth)
            return i + 1;
    }
    return t.size();
}
/**
 * @brief 去掉注释并按空白重新拼接词法项，整理为可显示的函数签名。
 * @param s 原始声明文本。
 * @return 规范化后的签名文本。
 */
std::string cleanSignature(const std::string &s)
{
    std::string out;
    size_t last = 0;
    for (auto &t : lex(s, true))
    {
        if (t.kind == 8)
            continue;
        if (!out.empty() && t.a > last)
            out += ' ';
        out += t.word;
        last = t.b;
    }
    return trim(out);
}
/**
 * @brief 清理文档注释标记，并把 Doxygen 标签转换成 Markdown 说明。
 * @param s 原始文档注释文本。
 * @return 可用于悬停展示的说明文本。
 */
std::string doc(const std::string &s)
{
    std::string value = s;
    if (starts(value, "/*"))
    {
        value.erase(0, 2);
        if (ends(value, "*/"))
            value.resize(value.size() - 2);
    }
    value = std::regex_replace(
        value, std::regex(R"((^|\n)[ \t]*(\*|///|//!)[ \t]?)"), "$1");
    value = std::regex_replace(value, std::regex("@brief[ \\t]*"), "");
    value = std::regex_replace(value, std::regex(R"(@param\s+(\w+)\s*)"),
                               "\n\n**参数 `$1`**：");
    value = std::regex_replace(value, std::regex(R"(@returns?\s*)"),
                               "\n\n**返回值**：");
    return trim(value);
}
/**
 * @brief 收集声明之前连续的文档注释并转换为可显示说明。
 * @param s 完整源码。
 * @param at 声明起始字节偏移。
 * @param tokens 可选的词法项数组；为空时重新扫描源码前段。
 * @return 格式化后的文档说明；没有紧邻注释时返回空串。
 */
std::string precedingDoc(const std::string &s, size_t at, const std::vector<Token> *tokens = nullptr)
{
    auto owned = tokens ? std::vector<Token>() : lex(s.substr(0, at), true);
    const auto &raw = tokens ? *tokens : owned;
    std::string out;
    size_t end = at;
    auto stop = std::lower_bound(raw.begin(), raw.end(), at, [](const Token &token, size_t value) { return token.a < value; });
    for (auto it = std::make_reverse_iterator(stop); it != raw.rend(); ++it)
    {
        if (it->kind != 8 || !trim(s.substr(it->b, end - it->b)).empty())
            break;
        if (!starts(it->word, "/*") && !starts(it->word, "///") && !starts(it->word, "//!"))
            break;
        out = it->word + "\n" + out;
        end = it->a;
    }
    return doc(out);
}
/**
 * @brief 提取源码中指定关键字之后的限定名称指令列表。
 * @param s 源码文本。
 * @param key 指令关键字，如 "module" 或 "import"。
 * @return 按出现顺序收集的名称列表。
 */
std::vector<std::string> directives(const std::string &s,
                                    const std::string &key)
{
    auto t = lex(s);
    std::vector<std::string> out;
    for (size_t i = 0; i < t.size(); ++i)
        if (t[i].word == key)
        {
            std::string name;
            for (++i; i < t.size() && (identifier(t[i].word) || t[i].word == "::");
                 ++i)
                name += t[i].word;
            if (!name.empty())
                out.push_back(name);
        }
    return out;
}
struct Record
{
    std::string name, module, owner, qualified, signature, documentation, source,
        type, kind = "function";
    size_t offset = 0;
    bool generated = false;
    size_t generatedLength = 0;
    A parameters;
};
/**
 * @brief 收集当前文本中不向语言服务公开的胶水类型名称。
 * @param tokens 已排除注释与字符串内容的词法序列。
 * @return 内建胶水类型及当前文本声明的 opcode 类型名称。
 */
std::set<std::string> opcodeNames(const std::vector<Token> &tokens)
{
    std::set<std::string> names{ "String", "BigInteger", "BigDecimal", "File", "Process", "bint", "bfloat", "file", "proc" };
    for (size_t i = 0; i + 1 < tokens.size(); ++i)
        if (tokens[i].word == "opcode" && identifier(tokens[i + 1].word)) names.insert(tokens[i + 1].word);
    return names;
}
/**
 * @brief 检查签名是否直接使用隐藏的胶水类型。
 * @param signature 待检查的类型或函数签名。
 * @param names 当前隐藏类型名称。
 * @return 签名含有独立的隐藏类型标识符时返回 true。
 */
bool opcodeSignature(const std::string &signature, const std::set<std::string> &names)
{
    for (const auto &token : lex(signature))
        if (names.count(token.word)) return true;
    return false;
}
/**
 * @brief 按模块、所属类型与名称拼接符号的限定名称。
 * @param r 符号记录。
 * @return 形如 "module::owner::name" 的限定名，空段省略。
 */
std::string qualified(const Record &r)
{
    return (r.module.empty() ? "" : r.module + "::") + (r.owner.empty() ? "" : r.owner + "::") + r.name;
}
/**
 * @brief 从函数声明签名中提取形参列表的 JSON 描述。
 * @param signature 函数声明文本。
 * @return 含 label 字段的参数描述数组；找不到形参列表时为空数组。
 */
A parameters(const std::string &signature)
{
    auto t = lex(signature);
    size_t opening = t.size();
    int depth = 0;
    for (size_t i = 0; i < t.size(); ++i)
    {
        if (t[i].word == "(" && !depth && i && (identifier(t[i - 1].word) || t[i - 1].word == ">"))
        {
            opening = i;
            break;
        }
        if (t[i].word == "(")
            ++depth;
        else if (t[i].word == ")")
            --depth;
    }
    A out;
    if (opening == t.size())
        return out;
    auto end = groupEnd(t, opening, "(", ")");
    size_t start = t[opening].b;
    depth = 0;
    for (size_t i = opening + 1; i < end; ++i)
    {
        auto w = t[i].word;
        if ((w == "," && !depth) || i == end - 1)
        {
            auto label = trim(signature.substr(start, t[i].a - start));
            if (!label.empty())
                out.push_back(object({ { "label", label } }));
            start = t[i].b;
        }
        else if (w == "(" || w == "<" || w == "[")
            ++depth;
        else if (w == ")" || w == ">" || w == "]")
            --depth;
    }
    return out;
}
/**
 * @brief 取得编辑文档声明的模块。
 * @param source 原始文档文本。
 * @return 显式模块名，缺省时返回 program。
 */
std::string documentModule(const std::string &source)
{
    const auto modules = directives(source, "module");
    return modules.empty() ? "program" : modules.front();
}

/**
 * @brief 跟踪宏定义的完整词法范围，忽略模板内的普通代码括号。
 * @param text 原始文档。
 * @param tokens 已跳过注释和字面量内容的词法项。
 * @param start 宏关键字的词法项下标。
 * @return 闭合词法项下标，未闭合时返回词法项数量。
 */
size_t macroDefinitionEnd(const std::string &text, const std::vector<Token> &tokens, size_t start)
{
    const auto initial = tokens[start].a;
    const auto newline = text.find('\n', initial);
    const auto head = text.substr(initial, newline == text.npos ? text.size() - initial : newline - initial);
    lepus_macro::Signature signature;
    Memory::String error;
    if (lepus_macro::readSignature(head.c_str(), signature, error) && signature.bodyOpening != Memory::String::npos)
    {
        const auto opening = initial + signature.bodyOpening;
        size_t depth = 0;
        for (auto i = start + 1; i < tokens.size(); ++i)
        {
            if (tokens[i].a < opening) continue;
            if (tokens[i].word == "{") ++depth;
            if (tokens[i].word == "}" && depth && !--depth) return i;
        }
        return tokens.size();
    }
    return start;
}

/**
 * @brief 扫描源码并收集语言服务可用的宏、类型、函数与成员声明。
 * @param source 文档 URI，用于标记声明来源。
 * @param s 待扫描的源码文本。
 * @return 按出现顺序收集的符号记录列表。
 */
std::vector<Record> scan(const std::string &source, const std::string &s)
{
    auto t = lex(s);
    const auto raw = lex(s, true);
    std::vector<Record> records;
    const auto module = documentModule(s);
    // 宏体不是普通函数声明；单独索引定义和撤销，支持同名重载。
    std::set<size_t> macroTokens;
    for (size_t i = 0; i < t.size(); ++i)
        if (t[i].word == "$macro" && i + 1 < t.size())
        {
            const auto end = macroDefinitionEnd(s, t, i);
            for (size_t j = i; j <= end && j < t.size(); ++j)
                macroTokens.insert(j);
            Record r;
            const size_t name = t[i + 1].word == "expr" && i + 2 < t.size() ? i + 2 : i + 1;
            r.name = t[name].word;
            r.module = module;
            r.kind = "macro";
            r.source = source;
            r.offset = t[name].a;
            auto nl = s.find('\n', t[i].a);
            r.signature = s.substr(t[i].a, (nl == s.npos ? s.size() : nl) - t[i].a);
            r.documentation = precedingDoc(s, t[i].a, &raw);
            r.parameters = parameters(r.signature);
            r.qualified = qualified(r);
            records.push_back(r);
            i = end < t.size() ? end : t.size() - 1;
        }
    for (size_t i = 0; i + 1 < t.size(); ++i)
    {
        if (t[i].word == "$replace")
        {
            Record r;
            const size_t name = t[i + 1].word == "expr" && i + 2 < t.size() ? i + 2 : i + 1;
            r.name = t[name].word;
            r.module = module;
            r.kind = "macro";
            r.source = source;
            r.offset = t[name].a;
            const auto end = s.find('\n', t[i].a);
            r.signature = s.substr(t[i].a, (end == s.npos ? s.size() : end) - t[i].a);
            r.documentation = precedingDoc(s, t[i].a, &raw);
            r.parameters = parameters(r.signature);
            r.qualified = qualified(r);
            records.push_back(r);
        }
        if (t[i].word == "$delete_macro")
        {
            const auto name = t[i + 1].word;
            records.erase(std::remove_if(records.begin(), records.end(),
                                         [&](const Record &r) {
                                             return r.kind == "macro" && r.name == name && r.offset < t[i].a;
                                         }),
                          records.end());
        }
        if (starts(t[i].word, "$"))
        {
            const auto end = s.find('\n', t[i].a);
            for (size_t j = i; j < t.size() && (end == s.npos || t[j].a < end); ++j)
                macroTokens.insert(j);
        }
    }
    std::function<void(size_t, size_t, std::string)> visit =
        [&](size_t begin, size_t limit, std::string owner) {
            size_t i = begin;
            while (i < limit)
            {
                if (macroTokens.count(i) || t[i].word == ";" || starts(t[i].word, "$"))
                {
                    ++i;
                    continue;
                }
                size_t start = i;
                int parens = 0, brackets = 0;
                while (i < limit)
                {
                    auto w = t[i].word;
                    if (w == "(")
                        ++parens;
                    if (w == ")")
                        --parens;
                    if (w == "[")
                        ++brackets;
                    if (w == "]")
                        --brackets;
                    if (!parens && !brackets && (w == ";" || w == "{"))
                        break;
                    ++i;
                }
                if (i == limit)
                    break;
                auto end = t[i].word == "{" ? groupEnd(t, i, "{", "}") : i + 1;
                Record r;
                r.module = module;
                r.owner = owner;
                r.source = source;
                r.signature =
                    cleanSignature(s.substr(t[start].a, t[i].a - t[start].a));
                r.documentation = precedingDoc(s, t[start].a, &raw);
                r.offset = t[start].a;
                const size_t typeStart = t[start].word == "@" && start + 2 < i && t[start + 1].word == "MoveOnly" ? start + 2 : start;
                if ((t[typeStart].word == "struct" || t[typeStart].word == "enum" || t[typeStart].word == "interface" || t[typeStart].word == "opcode") && typeStart + 1 < i)
                {
                    r.kind = t[typeStart].word;
                    r.name = t[typeStart + 1].word;
                    r.offset = t[typeStart + 1].a;
                    r.qualified = qualified(r);
                    records.push_back(r);
                    if (t[i].word == "{")
                    {
                        const auto childOwner = owner.empty() ? r.name : owner + "::" + r.name;
                        auto member = i + 1;
                        if (r.kind == "enum")
                        {
                            while (member < end - 1 && identifier(t[member].word))
                            {
                                const auto &variant = t[member++];
                                if (member < end - 1 && t[member].word == "(")
                                    member = groupEnd(t, member, "(", ")");
                                if (member > end - 1) break;
                                Record value;
                                value.module = module;
                                value.owner = childOwner;
                                value.name = variant.word;
                                value.qualified = qualified(value);
                                value.kind = "variant";
                                value.source = source;
                                value.offset = variant.a;
                                value.signature = cleanSignature(s.substr(variant.a, t[member - 1].b - variant.a));
                                records.push_back(std::move(value));
                                if (member == end - 1 || t[member++].word != ",") break;
                            }
                        }
                        visit(member, end - 1, childOwner);
                    }
                }
                else if (owner.empty() && start + 3 < i && t[start].word == "type" && t[start + 1].word == "alias")
                {
                    r.kind = "alias";
                    r.name = t[start + 2].word;
                    r.offset = t[start + 2].a;
                    r.qualified = qualified(r);
                    records.push_back(r);
                }
                else if (!owner.empty() && start + 1 < i && t[start + 1].word == "=" && (t[start].word == "new" || t[start].word == "drop" || t[start].word == "copy"))
                {
                    // opcode 生命周期绑定属于宿主协议，不是公开字段。
                }
                else if (t[start].word != "module" && t[start].word != "import" && t[start].word != "type" && t[start].word[0] != '%')
                {
                    size_t name = i;
                    int depth = 0;
                    for (size_t n = start; n < i; ++n)
                    {
                        if (t[n].word == "(" && !depth && n > start)
                        {
                            size_t k = n - 1;
                            if (t[k].word == ">")
                            {
                                int angle = 1;
                                while (k > start && angle)
                                {
                                    --k;
                                    if (t[k].word == ">")
                                        ++angle;
                                    else if (t[k].word == "<")
                                        --angle;
                                }
                                if (k > start)
                                    --k;
                            }
                            if (identifier(t[k].word) && t[k].word != "fn")
                            {
                                name = k;
                                break;
                            }
                        }
                        if (t[n].word == "(")
                            ++depth;
                        else if (t[n].word == ")")
                            --depth;
                    }
                    if (name < i && s.substr(t[start].a, t[name].a - t[start].a).find('=') == s.npos)
                    {
                        r.name = t[name].word;
                        r.offset = t[name].a;
                        r.parameters = parameters(r.signature);
                        r.qualified = qualified(r);
                        records.push_back(r);
                    }
                    else if (!owner.empty() || t[start].word == "const")
                    {
                        size_t stop = start;
                        while (stop < i && t[stop].word != "=")
                            ++stop;
                        size_t n = stop;
                        while (n > start)
                        {
                            --n;
                            if (identifier(t[n].word))
                            {
                                r.kind = owner.empty() ? "constant" : "member";
                                r.name = t[n].word;
                                r.offset = t[n].a;
                                r.type =
                                    cleanSignature(s.substr(t[start].a, t[n].a - t[start].a));
                                r.qualified = qualified(r);
                                records.push_back(r);
                                break;
                            }
                        }
                    }
                }
                i = std::max(i + 1, end);
            }
        };
    visit(0, t.size(), "");
    const auto hiddenTypes = opcodeNames(t);
    records.erase(std::remove_if(records.begin(), records.end(), [&](const Record &record) {
                      return record.kind != "function" && record.kind != "alias" && record.kind != "variant" && opcodeSignature(record.signature, hiddenTypes);
                  }),
                  records.end());
    return records;
}
struct Binding
{
    std::string name, type, kind;
    size_t offset = 0, end = 0;
    std::vector<int> scope;
    std::string iterable = {};
    size_t context = 0, parameter = 0, limit = std::string::npos, headerEnd = 0;
};
#include "native_lsp_type_shapes.hpp"
/**
 * @brief 扫描源码中的声明与作用域，建立可见名称绑定。
 * @param s 待扫描的源码文本。
 * @param types 当前可见的类型名集合。
 * @return 按源码顺序排列的名称绑定列表。
 */
std::vector<Binding> scanBindings(const std::string &s,
                                  std::set<std::string> types)
{
    auto t = lex(s, false, false, true);
    auto hiddenTypes = opcodeNames(t);
    // String 是语言值类型；隐藏胶水声明不应隐藏用户的字符串绑定。
    hiddenTypes.erase("String");
    types.insert(primitives.begin(), primitives.end());
    for (auto n :
         { "String", "List", "Set", "Map", "Option", "Result", "Any", "let" })
        types.insert(n);
    std::vector<std::vector<int>> scopes;
    std::vector<int> scope{ 0 };
    int serial = 0;
    for (auto &token : t)
    {
        if (token.word == "{")
            scope.push_back(++serial);
        scopes.push_back(scope);
        if (token.word == "}" && scope.size() > 1)
            scope.pop_back();
    }
    std::vector<Binding> out;
    std::vector<std::pair<size_t, size_t>> regions;
    for (size_t i = 0; i + 2 < t.size(); ++i)
        if ((t[i].word == "struct" || t[i].word == "enum" || t[i].word == "interface" || t[i].word == "opcode") && identifier(t[i + 1].word))
            types.insert(t[i + 1].word);
    for (size_t i = 1; i < t.size(); ++i)
    {
        // `$!FLAG` 整词是一个词法项：紧跟在它后面的名称属于构建标志，不能当作类型或绑定。
        const bool afterBuildFlag = buildFlag(t[i - 1].word);
        if (t[i].word == "<" && !afterBuildFlag && identifier(t[i - 1].word))
        {
            const auto end = groupEnd(t, i, "<", ">");
            size_t following = end;
            while (following < t.size() && (t[following].word == "copy" || t[following].word == "move" || t[following].word == "mut" || t[following].word == "const"))
            {
                ++following;
                if (following < t.size() && t[following].word == "[") following = groupEnd(t, following, "[", "]");
            }
            if (following >= t.size() || (t[following].word != "(" && t[following].word != "{" && t[following].word != ":")) continue;
            for (size_t j = i + 1; j + 1 < end; ++j)
                if (identifier(t[j].word) && (t[j - 1].word == "<" || t[j - 1].word == ",")) types.insert(t[j].word);
        }
    }
    /* 返回类型后置的具名函数 `fn name<类型参数>(形参) [-> 返回类型] { }` 没有前置类型，
     * 上面的类型引导扫描认不出来。只有 fn 后紧跟非关键字标识符、且能找到形参左括号时
     * 才登记函数绑定：这样不会把 `fn (形参) { }` / `fn move(形参) { }` 的 lambda、
     * `类型 fn(类型)` 的函数类型以及 `fn<类型参数>(...)` 的泛型闭包误判成声明。 */
    for (size_t i = 0; i + 1 < t.size(); ++i)
    {
        if (t[i].word != "fn" || !identifier(t[i + 1].word) || keywords.count(t[i + 1].word))
            continue;
        const size_t name = i + 1;
        size_t open = name + 1;
        if (open < t.size() && t[open].word == "<")
            open = groupEnd(t, open, "<", ">");
        if (open >= t.size() || t[open].word != "(")
            continue;
        const auto end = groupEnd(t, open, "(", ")");
        // 省略 `->` 时返回 void；写出来的返回类型只取箭头之后、函数体左花括号之前的部分。
        std::string result = "void";
        if (end < t.size() && t[end].word == "->")
        {
            size_t stop = end + 1;
            for (; stop < t.size() && t[stop].word != "{" && t[stop].word != ";"; ++stop)
                if (t[stop].word == "(" || t[stop].word == "[")
                    stop = groupEnd(t, stop, t[stop].word, t[stop].word == "(" ? ")" : "]") - 1;
            if (stop > end + 1)
                result = cleanSignature(s.substr(t[end].b, t[stop - 1].b - t[end].b));
        }
        out.push_back({ t[name].word, result, "function", t[name].a, t[name].b, scopes[name] });
        regions.push_back({ open, end });
    }
    for (size_t i = 0; i < t.size(); ++i)
    {
        if (!types.count(t[i].word) && !(i + 1 < t.size() && t[i + 1].word == "::"))
            continue;
        if (i && (t[i - 1].word == "struct" || t[i - 1].word == "enum" || t[i - 1].word == "interface" || t[i - 1].word == "opcode" || t[i - 1].word == "." || buildFlag(t[i - 1].word)))
            continue;
        size_t j = i + 1;
        while (j + 1 < t.size() && t[j].word == "::")
            j += 2;
        if (j < t.size() && t[j].word == "<")
            j = groupEnd(t, j, "<", ">");
        while (j < t.size() && (t[j].word == "const" || t[j].word == "mut" || t[j].word == "&"))
            ++j;
        while (j + 1 < t.size() && t[j].word == "fn" && t[j + 1].word == "(")
            j = groupEnd(t, j + 1, "(", ")");
        if (j >= t.size() || !identifier(t[j].word) || (t[j].word != "copy" && keywords.count(t[j].word)))
            continue;
        size_t next = j + 1;
        if (next < t.size() && t[next].word == "<")
            next = groupEnd(t, next, "<", ">");
        auto following = next < t.size() ? t[next].word : "";
        bool function = following == "(";
        if (!function && following != "=" && following != ";" && following != "," && following != "[" && following != ")" && following != "in")
            continue;
        std::string type = cleanSignature(s.substr(t[i].a, t[j].a - t[i].a));
        if (!function && opcodeSignature(type, hiddenTypes)) continue;
        out.push_back({ t[j].word, type, function ? "function" : "variable", t[j].a,
                        t[j].b, scopes[j] });
        if (function)
            regions.push_back({ next, groupEnd(t, next, "(", ")") });
        else
        {
            int depth = 0;
            for (size_t k = j + 1;
                 k < t.size() && !(depth == 0 && (t[k].word == ";" || t[k].word == ")"));
                 ++k)
            {
                auto w = t[k].word;
                if (w == "(" || w == "[" || w == "{")
                    ++depth;
                else if (w == ")" || w == "]" || w == "}")
                    --depth;
                else if (w == "," && !depth && k + 1 < t.size() && identifier(t[k + 1].word) && !types.count(t[k + 1].word))
                    out.push_back({ t[k + 1].word, type, "variable", t[k + 1].a,
                                    t[k + 1].b, scopes[k + 1] });
            }
        }
    }
    // 具名函数与匿名函数共享参数作用域；函数类型中的形参没有函数体，不建立作用域。
    for (size_t i = 0; i < t.size(); ++i)
        if (t[i].word == "fn")
        {
            size_t open = i + 1;
            if (open < t.size() && t[open].word == "<") open = groupEnd(t, open, "<", ">");
            while (open < t.size() && (t[open].word == "copy" || t[open].word == "move" || t[open].word == "mut" || t[open].word == "const"))
            {
                ++open;
                if (open < t.size() && t[open].word == "[") open = groupEnd(t, open, "[", "]");
            }
            if (open >= t.size() || t[open].word != "(") continue;
            const auto end = groupEnd(t, open, "(", ")");
            if (end >= t.size() || t[end].word != "{") continue;
            regions.push_back({ open, end });
            size_t ordinal = 0, begin = open + 1;
            for (size_t j = begin; j < end; ++j)
            {
                if (t[j].word == "(" || t[j].word == "[")
                {
                    j = groupEnd(t, j, t[j].word, t[j].word == "(" ? ")" : "]") - 1;
                    continue;
                }
                if (t[j].word != "," && j + 1 != end) continue;
                if (j == begin + 1 && identifier(t[begin].word) && (t[begin].word == "copy" || !keywords.count(t[begin].word)))
                {
                    Binding b{ t[begin].word, "let", "parameter", t[begin].a, t[begin].b, scopes[end] };
                    b.context = t[i].a;
                    b.parameter = ordinal;
                    b.limit = lspBlockLimit(t, end);
                    out.push_back(std::move(b));
                }
                begin = j + 1;
                ++ordinal;
            }
        }
    for (auto &b : out)
        for (auto &region : regions)
            if (b.offset > t[region.first].a && region.second && b.offset < t[region.second - 1].b)
            {
                b.kind = "parameter";
                size_t body = region.second;
                while (body < t.size() && (t[body].word == "copy" || t[body].word == "move" || t[body].word == "mut" || t[body].word == "const")) ++body;
                if (body < t.size() && t[body].word == "{")
                {
                    b.scope = scopes[body];
                    b.headerEnd = t[region.second - 1].b;
                    b.limit = lspBlockLimit(t, body);
                }
                else if (region.second)
                    b.limit = t[region.second - 1].b;
            }
    for (size_t i = 0; i + 1 < t.size(); ++i)
        if (t[i].word == "for" && t[i + 1].word == "(")
        {
            const auto end = groupEnd(t, i + 1, "(", ")");
            if (end >= t.size()) continue;
            for (auto &binding : out)
            {
                if (binding.offset <= t[i + 1].a || binding.offset >= t[end - 1].a || binding.scope != scopes[i]) continue;
                binding.headerEnd = t[end - 1].b;
                if (t[end].word == "{")
                {
                    binding.scope = scopes[end];
                    binding.limit = lspBlockLimit(t, end);
                }
                else
                {
                    size_t stop = end;
                    while (stop < t.size() && t[stop].word != ";") ++stop;
                    binding.limit = stop < t.size() ? t[stop].b : std::string::npos;
                }
            }
        }
    for (size_t i = 0; i + 3 < t.size(); ++i)
        if (t[i].word == "for" && t[i + 1].word == "(")
        {
            const auto end = groupEnd(t, i + 1, "(", ")");
            size_t in = i + 2;
            while (in < end && t[in].word != "in") ++in;
            if (in >= end || in == i + 2 || end > t.size()) continue;
            const auto &name = t[in - 1];
            auto found = std::find_if(out.begin(), out.end(), [&](const Binding &b) { return b.offset == name.a; });
            if (found == out.end())
            {
                out.push_back({ name.word, "let", "variable", name.a, name.b, scopes[i] });
                found = out.end() - 1;
            }
            found->iterable = s.substr(t[in].b, t[end - 1].a - t[in].b);
            if (end < t.size() && t[end].word == "{")
            {
                found->scope = scopes[end];
                found->limit = lspBlockLimit(t, end);
            }
            else
            {
                auto stop = end;
                while (stop < t.size() && t[stop].word != ";") ++stop;
                found->limit = stop < t.size() ? t[stop].b : std::string::npos;
            }
        }
    std::sort(out.begin(), out.end(), [](const Binding &a, const Binding &b) { return a.offset < b.offset; });
    out.erase(std::unique(out.begin(), out.end(), [](const Binding &a, const Binding &b) { return a.offset == b.offset; }), out.end());
    return out;
}
#include "native_lsp_cache.hpp"
#include "native_lsp_bindings.hpp"
/**
 * @brief 查询指定字节偏移所处的花括号作用域链。
 * @param s 源码文本。
 * @param cursor 查询位置的字节偏移。
 * @return 由外到内的作用域编号列表，顶层为 {0}。
 */
std::vector<int> scopeAt(const std::string &s, size_t cursor)
{
    if (activeUnit && activeUnit->text.get() == &s)
    {
        const auto at = std::upper_bound(activeUnit->braces.begin(), activeUnit->braces.end(), cursor);
        return at == activeUnit->braces.begin() ? std::vector<int>{ 0 } : activeUnit->scopes[size_t(at - activeUnit->braces.begin() - 1)];
    }
    std::vector<int> scope{ 0 };
    int serial = 0;
    for (auto &t : lex(s, false, false, true))
    {
        if (t.a > cursor)
            break;
        if (t.word == "{")
            scope.push_back(++serial);
        else if (t.word == "}" && scope.size() > 1)
            scope.pop_back();
    }
    return scope;
}
/**
 * @brief 判断绑定在给定作用域与光标位置是否可见。
 * @param b 待检查的名称绑定。
 * @param scope 查询位置的作用域链。
 * @param cursor 查询位置的字节偏移。
 * @return 绑定尚未失效且满足作用域或形参头部可见规则时为 true。
 */
bool visible(const Binding &b, const std::vector<int> &scope, size_t cursor)
{
    const bool inHeader = b.headerEnd && b.offset <= cursor && cursor < b.headerEnd && b.scope.size() <= scope.size() + 1 && std::equal(b.scope.begin(), b.scope.end() - 1, scope.begin());
    return cursor < b.limit && (b.offset <= cursor || b.scope.size() == 1) && (inHeader || (b.scope.size() <= scope.size() && std::equal(b.scope.begin(), b.scope.end(), scope.begin())));
}
/**
 * @brief 读取光标前的限定名或后缀表达式。
 * @param s 编辑源码。
 * @param cursor 光标偏移。
 * @return 保留调用与索引接收者的表达式文本。
 */
std::string expression(const std::string &s, size_t cursor)
{
    std::vector<Token> fallback;
    const std::vector<Token> *indexed = nullptr;
    size_t end = 0;
    if (activeUnit && activeUnit->text.get() == &s)
    {
        const auto &tokens = activeUnit->tokens;
        const auto stop = std::lower_bound(tokens.begin(), tokens.end(), cursor, [](const Token &token, size_t value) { return token.a < value; });
        end = size_t(stop - tokens.begin());
        if (!end || tokens[end - 1].b <= cursor) indexed = &tokens;
    }
    if (!indexed)
    {
        fallback = lex(s.substr(0, cursor), false, false, true);
        indexed = &fallback;
        end = fallback.size();
    }
    const auto &t = *indexed;
    if (!end) return "";
    if (t[end - 1].word == ">")
    {
        int level = 1;
        size_t at = end - 1;
        while (at && level)
        {
            --at;
            if (t[at].word == ">") ++level;
            if (t[at].word == "<") --level;
        }
        if (!level && at) end = at;
    }
    std::function<size_t(size_t)> consume = [&](size_t stop) -> size_t {
        if (!stop) return stop;
        size_t start = stop - 1;
        auto word = t[start].word;
        if (word == "." || word == "::" || word == "?") return consume(start);
        if (word == ")" || word == "]" || word == ">")
        {
            auto open = word == ")" ? "(" : word == "]" ? "[" :
                                                          "<";
            int level = 1;
            while (start && level)
            {
                --start;
                if (t[start].word == word) ++level;
                if (t[start].word == open) --level;
            }
            if (level) return stop;
            if (start && (identifier(t[start - 1].word) || t[start - 1].word == ")" || t[start - 1].word == "]" || t[start - 1].word == ">"))
                start = consume(start);
        }
        else if (!identifier(word) && !starts(word, "$"))
            return stop;
        while (start && (t[start - 1].word == "." || t[start - 1].word == "::"))
        {
            auto previous = consume(start - 1);
            if (previous == start - 1) break;
            start = previous;
        }
        return start;
    };
    auto start = consume(end);
    if (start == end) return "";
    std::string out;
    for (size_t i = start; i < end; ++i) out += t[i].word;
    return out;
}
/**
 * @brief 提取限定名中最后一个 "::" 之后的部分。
 * @param s 待截取的名称。
 * @return 末段名称；不含 "::" 时返回原文本。
 */
std::string tail(const std::string &s)
{
    auto p = s.rfind("::");
    return p == s.npos ? s : s.substr(p + 2);
}

/**
 * @brief 从编辑期声明和初始化式解析接收者类型，供悬停与成员补全共用。
 */
/**
 * @brief 当前请求由编译器确认的 auto 声明类型，以原始字节位置区分同名绑定。
 */
thread_local const std::map<size_t, std::string> *activeCompilerTypes = nullptr;
/**
 * @brief 在请求期间安装已确认类型，并在离开请求时恢复外层视图。
 */
struct CompilerTypeScope
{
    const std::map<size_t, std::string> *previous;
    std::map<size_t, std::string> values;
    /**
     * @brief 保存外层请求类型视图并安装本请求的空视图。
     */
    CompilerTypeScope() : previous(activeCompilerTypes) { activeCompilerTypes = &values; }
    /**
     * @brief 恢复外层视图，避免线程复用时泄漏上一文档的类型。
     */
    ~CompilerTypeScope() { activeCompilerTypes = previous; }
};

/**
 * @brief 为编辑中的成员补全替换别名形参，保留尚未求值的常量。
 * @param alias 词法索引中的别名声明。
 * @param use 调用处的类型拼写。
 * @param symbolic 使用声明的符号形参，不应用默认值。
 * @param resolveArgument 在调用模块中限定显式类型实参，可为空。
 * @return 替换后的类型文本，缺少必填实参时为空。
 */
std::string aliasReceiverType(const Record &alias, const std::string &use, bool symbolic = false,
                              const std::function<std::string(const std::string &)> &resolveArgument = {})
{
    const auto &signature = alias.signature;
    auto declaration = signature.find(alias.name, std::string("type alias").size());
    if (declaration == signature.npos) return {};
    declaration += alias.name.size();
    Memory::Vector<lepus_generic::Parameter> parameters;
    auto open = signature.find_first_not_of(" \t\r\n", declaration);
    if (open != signature.npos && signature[open] == '<')
    {
        Memory::Vector<Memory::String> groups;
        if (!lepus_syntax::groupArguments(signature.c_str(), open, groups, declaration)) return {};
        Memory::String error;
        if (!lepus_generic::parseParameters(Memory::String(signature.substr(open + 1, declaration - open - 2).c_str()), parameters, error)) return {};
    }
    const auto equal = signature.find('=', declaration);
    if (equal == signature.npos) return {};
    Memory::Vector<Memory::String> arguments;
    const auto owner = use.find_first_of("< &");
    auto end = owner == use.npos ? use.size() : owner;
    open = use.find_first_not_of(" \t\r\n", end);
    if (open != use.npos && use[open] == '<' && !lepus_syntax::groupArguments(use.c_str(), open, arguments, end)) return {};
    if (!symbolic && arguments.size() > parameters.size()) return {};
    Memory::Map<Memory::String, Memory::String> bindings;
    for (std::size_t i = 0; i < parameters.size(); ++i)
    {
        const auto &parameter = parameters[i];
        if (symbolic) bindings[parameter.name] = parameter.name;
        else if (i < arguments.size())
        {
            if (!parameter.constant && resolveArgument) bindings[parameter.name] = resolveArgument(arguments[i].c_str()).c_str();
            else bindings[parameter.name] = arguments[i];
        }
        else if (parameter.hasDefault) bindings[parameter.name] = lepus_generic::substituteIdentifiers(parameter.fallback, bindings);
        else return {};
    }
    const auto target = lepus_generic::substituteIdentifiers(trim(signature.substr(equal + 1)).c_str(), bindings);
    return std::string(target.data(), target.size()) + use.substr(end);
}

class ReceiverTypes
{
    const std::vector<Record> &records;
    const std::string &source;
    const std::string currentModule;
    std::vector<Binding> vars;

    /**
     * @brief 对表达式文本做词法扫描并去掉注释词法项，供类型推导使用。
     * @param value 待分析的表达式文本。
     * @return 保留空白与字面量的词法项序列。
     */
    std::vector<Token> valueTokens(const std::string &value) const
    {
        auto tokens = lex(value, true);
        tokens.erase(std::remove_if(tokens.begin(), tokens.end(), [](const Token &t) {
                         return t.kind == 8;
                     }),
                     tokens.end());
        return tokens;
    }

    /**
     * @brief 去掉类型文本中的泛型实参与引用修饰符，取得基础类型名。
     * @param type 类型文本。
     * @return 首个 "<"、" " 或 "&" 之前的基础类型文本。
     */
    std::string base(std::string type) const
    {
        auto p = type.find_first_of("< &");
        return p == type.npos ? type : type.substr(0, p);
    }
    /**
     * @brief 判断符号记录是否表示类型声明。
     * @param r 待检查的符号记录。
     * @return kind 为 struct、enum、interface、opcode 或 alias 时为 true。
     */
    bool isType(const Record &r) const
    {
        return r.kind == "struct" || r.kind == "enum" || r.kind == "interface" || r.kind == "opcode" || r.kind == "alias";
    }
    /**
     * @brief 去掉声明修饰符，并把短类型名解析为当前模块优先的限定名。
     * @param type 待解析的类型文本。
     * @param module 优先匹配的模块名，为空时使用当前文档模块。
     * @param depth 已展开的别名递归层数，用于防止循环。
     * @return 唯一匹配时的限定类型名；无法确定时返回去修饰后的原类型。
     */
    std::string qualify(std::string type, const std::string &module = "", std::size_t depth = 0) const
    {
        type = trim(type);
        for (auto modifier : { "static ", "inline ", "export " })
            if (starts(type, modifier)) type = trim(type.substr(std::string(modifier).size()));
        auto name = base(type);
        std::set<std::string> found, preferred;
        for (auto &r : records)
            if (isType(r) && (r.qualified == name || r.name == name || ends(r.qualified, "::" + name)))
            {
                found.insert(r.qualified);
                if (r.module == (module.empty() ? currentModule : module)) preferred.insert(r.qualified);
            }
        if (preferred.size() == 1) found = preferred;
        else if (found.size() == 2 && found.count("std::core::" + name))
        {
            const auto importedAlias = std::find_if(records.begin(), records.end(), [&](const Record &record) {
                return record.kind == "alias" && record.module != "std::core" && found.count(record.qualified);
            });
            if (importedAlias != records.end()) found = { importedAlias->qualified };
        }
        if (found.size() == 1)
        {
            const auto &qualified = *found.begin();
            if (depth < 16)
                for (const auto &record : records)
                    if (record.kind == "alias" && record.qualified == qualified)
                    {
                        const auto expanded = aliasReceiverType(record, type, false, [&](const std::string &argument) {
                            return qualify(argument, module, depth + 1);
                        });
                        if (!expanded.empty()) return qualify(expanded, record.module, depth + 1);
                        break;
                    }
            type.replace(0, name.size(), qualified);
        }
        return type;
    }
    /**
     * @brief 结合声明记录与接收者类型推导调用结果类型。
     * @param r 函数或成员声明记录。
     * @param receiver 方法调用的接收者类型文本。
     * @return 按接收者泛型实参替换并限定后的结果类型。
     */
    std::string resultType(const Record &r, const std::string &receiver) const
    {
        auto type = r.type;
        if (type.empty())
        {
            auto tokens = lex(r.signature);
            for (auto &t : tokens)
                if (t.word == r.name)
                {
                    type = trim(r.signature.substr(0, t.a));
                    break;
                }
        }
        if (type == "let" && r.kind == "member")
            for (const auto &binding : vars)
                if (binding.offset == r.offset && binding.name == r.name)
                {
                    type = bindingType(binding, binding.offset, 1);
                    break;
                }
        // 泛型字段与方法返回值中的类型形参按实例接收者替换。
        auto args = receiver.find('<');
        if (args != receiver.npos)
            for (auto &rType : records)
                if (isType(rType) && rType.qualified == base(receiver))
                {
                    auto parameters = lex(rType.signature), actual = lex(receiver.substr(args));
                    std::vector<std::string> names, values;
                    bool generic = false;
                    for (auto &t : parameters)
                    {
                        if (t.word == ">") break;
                        if (generic && identifier(t.word)) names.push_back(t.word);
                        if (t.word == "<") generic = true;
                    }
                    size_t begin = 1;
                    int depth = 0;
                    for (size_t i = 1; i < actual.size(); ++i)
                    {
                        auto w = actual[i].word;
                        if (!depth && (w == "," || w == ">"))
                        {
                            std::string value;
                            for (size_t j = begin; j < i; ++j) value += actual[j].word;
                            values.push_back(value);
                            begin = i + 1;
                            if (w == ">") break;
                        }
                        else if (w == "<")
                            ++depth;
                        else if (w == ">")
                            --depth;
                    }
                    auto tokens = lex(type);
                    std::string substituted;
                    size_t end = 0;
                    for (auto &t : tokens)
                    {
                        substituted += type.substr(end, t.a - end);
                        auto n = std::find(names.begin(), names.end(), t.word);
                        auto index = size_t(n - names.begin());
                        substituted += n != names.end() && index < values.size() ? values[index] : t.word;
                        end = t.b;
                    }
                    type = substituted + type.substr(end);
                    break;
                }
        return qualify(type, r.module);
    }

public:
    /**
     * @brief 按可见声明、编辑器源码与已知类型构造接收者类型推导视图。
     * @param entries 可见的符号声明集合。
     * @param text 编辑器源码。
     * @param known 已登记的类型名集合。
     */
    ReceiverTypes(const std::vector<Record> &entries, const std::string &text,
                  const std::set<std::string> &known)
        : records(entries), source(text), currentModule(documentModule(text)), vars(bindings(text, known)) {}

    /**
     * @brief 取得绑定的声明类型或根据初始化、遍历源及调用上下文推断类型。
     * @param binding 当前声明身份。
     * @param cursor 查询位置，保留给共享推断入口。
     * @param depth 推断递归深度。
     * @return 唯一可确定的类型，未知时返回空串。
     */
    std::string bindingType(const Binding &binding, size_t cursor, int depth = 0) const
    {
        (void)cursor;
        if (depth > 24) return "";
        if (binding.kind == "function")
        {
            auto tokens = valueTokens(source.substr(binding.end));
            size_t open = 0;
            if (!tokens.empty() && tokens[0].word == "<") open = groupEnd(tokens, 0, "<", ">");
            if (open >= tokens.size() || tokens[open].word != "(") return "";
            const auto end = groupEnd(tokens, open, "(", ")");
            if (!end || end > tokens.size()) return "";
            return lspFunctionText(lspFunctionShape(binding.type + " fn" + source.substr(binding.end + tokens[open].a, tokens[end - 1].b - tokens[open].a)));
        }
        if (base(binding.type) != "let") return qualify(binding.type);
        if (activeCompilerTypes)
        {
            const auto found = activeCompilerTypes->find(binding.offset);
            if (found != activeCompilerTypes->end()) return found->second;
        }
        if (!binding.iterable.empty())
        {
            auto type = infer(binding.iterable, binding.offset, depth + 1);
            auto open = type.find('<');
            const auto head = tail(type.substr(0, open));
            if (head == "String") return "char";
            if (open != type.npos && (head == "List" || head == "Set" || head == "Iterator" || head == "Range"))
            {
                auto tokens = valueTokens(type);
                size_t begin = 0;
                while (begin < tokens.size() && tokens[begin].word != "<") ++begin;
                int nesting = 0;
                for (size_t i = begin + 1; i < tokens.size(); ++i)
                {
                    if (!nesting && (tokens[i].word == "," || tokens[i].word == ">")) return qualify(trim(type.substr(tokens[begin].b, tokens[i].a - tokens[begin].b)));
                    if (tokens[i].word == "<") ++nesting;
                    if (tokens[i].word == ">") --nesting;
                }
            }
            if (binding.iterable.find("..") != std::string::npos) return "int64";
            return "";
        }
        if (binding.context)
        {
            auto expected = contextualType(binding.context, depth + 1);
            auto shape = lspFunctionShape(expected);
            return shape.valid && binding.parameter < shape.arguments.size() ? shape.arguments[binding.parameter] : "";
        }
        auto initializer = valueTokens(source.substr(binding.end));
        if (initializer.empty() || initializer[0].word != "=") return "";
        size_t end = 1;
        int nesting = 0;
        for (; end < initializer.size(); ++end)
        {
            const auto &word = initializer[end].word;
            if (!nesting && (word == ";" || word == "," || word == "}")) break;
            if (word == "<" && end > 1 && initializer[end - 1].word == "fn")
            {
                end = groupEnd(initializer, end, "<", ">") - 1;
                continue;
            }
            if (word == "(" || word == "[" || word == "{") ++nesting;
            if (word == ")" || word == "]" || word == "}") --nesting;
        }
        if (end <= 1) return "";
        const auto begin = initializer[1].a;
        return infer(source.substr(binding.end + begin, initializer[end - 1].b - begin), binding.end + begin, depth + 1);
    }

    /**
     * @brief 取得绑定在悬停与补全中共用的展示类型。
     * @param binding 已解析身份的声明。
     * @param cursor 当前查询位置。
     * @return 自动类型与函数使用推导结果；无法确定时保留声明类型。
     */
    std::string displayType(const Binding &binding, size_t cursor) const
    {
        if (base(binding.type) != "let" && binding.kind != "function") return binding.type;
        const auto inferred = bindingType(binding, cursor);
        return inferred.empty() ? binding.type : inferred;
    }

    /**
     * @brief 为省略类型的匿名函数查询初始化、赋值目标或外层调用的参数类型。
     * @param at fn 关键字的源码偏移。
     * @param depth 递归预算。
     * @return 唯一的预期函数类型，歧义时返回空串。
     */
    std::string contextualType(size_t at, int depth = 0) const
    {
        if (depth > 24) return "";
        for (const auto &binding : vars)
            if (binding.end < at && base(binding.type) != "let" && trim(source.substr(binding.end, at - binding.end)) == "=") return binding.type;
        auto tokens = valueTokens(source.substr(0, at));
        if (!tokens.empty() && tokens.back().word == "=")
        {
            const auto target = expression(source, tokens.back().a);
            const auto expected = infer(target, tokens.back().a, depth + 1);
            if (lspFunctionShape(expected).valid) return expected;
        }
        struct Frame
        {
            size_t open;
            size_t argument;
        };
        std::vector<Frame> stack;
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            const auto &w = tokens[i].word;
            if (w == "(" || w == "[" || w == "{")
                stack.push_back({ i, 0 });
            else if (w == ")" || w == "]" || w == "}")
            {
                if (!stack.empty()) stack.pop_back();
            }
            else if (w == "," && !stack.empty())
                ++stack.back().argument;
        }
        if (stack.empty() || tokens[stack.back().open].word != "(") return "";
        const auto &frame = stack.back();
        auto name = expression(source, tokens[frame.open].a);
        auto callable = lspFunctionShape(infer(name, at, depth + 1));
        if (callable.valid && frame.argument < callable.arguments.size()) return callable.arguments[frame.argument];
        std::set<std::string> expected;
        for (const auto &record : records)
            if (record.kind == "function" && (record.qualified == name || (record.owner.empty() && record.name == name)))
            {
                std::string args;
                for (const auto &parameter : record.parameters) args += (args.empty() ? "" : ", ") + str(parameter, "label");
                auto shape = lspFunctionShape("void fn(" + args + ")");
                if (shape.valid && frame.argument < shape.arguments.size()) expected.insert(shape.arguments[frame.argument]);
            }
        return expected.size() == 1 ? *expected.begin() : "";
    }

    /**
     * @brief 使用实参数量和唯一的精确类型匹配筛选重载，未知或需要转换时保留候选。
     * @param entries 同名调用候选。
     * @param arguments 原始实参文本。
     * @param cursor 调用位置。
     * @param depth 类型推断递归预算。
     * @return 精确匹配集合，不能确定时返回原候选。
     */
    std::vector<Record> selectedCalls(const std::vector<Record> &entries, const Memory::Vector<Memory::String> &arguments, size_t cursor, int depth = 0) const
    {
        std::vector<Record> selected;
        for (const auto &record : entries)
        {
            std::string params;
            for (const auto &parameter : record.parameters) params += (params.empty() ? "" : ", ") + str(parameter, "label");
            auto shape = lspFunctionShape("void fn(" + params + ")");
            if (shape.arguments.size() != arguments.size()) continue;
            bool exact = true;
            for (size_t i = 0; i < arguments.size(); ++i)
            {
                const auto actual = infer(arguments[i].c_str(), cursor, depth + 1);
                const auto expected = qualify(shape.arguments[i]);
                if (actual.empty() || actual != expected)
                {
                    exact = false;
                    break;
                }
            }
            if (exact) selected.push_back(record);
        }
        return selected.empty() ? entries : selected;
    }

    /**
     * @brief 按当前已输入实参筛选签名候选，保留尚不能判定的泛型和不完整表达式。
     * @param entries 可见的同名声明。
     * @param arguments 已输入的分组实参，末项可为空。
     * @param cursor 当前编辑位置。
     * @param closed 调用右括号是否已输入。
     * @return 当前仍可匹配的声明，保持原有顺序。
     */
    std::vector<Record> signatureCandidates(const std::vector<Record> &entries, const Memory::Vector<Memory::String> &arguments, size_t cursor, bool closed) const
    {
        std::vector<Record> result;
        const auto entered = arguments.size() == 1 && trim(arguments.front().c_str()).empty() ? size_t(0) : arguments.size();
        const auto normalized = [&](std::string type) {
            auto tokens = lex(type);
            std::string plain;
            for (const auto &token : tokens)
                if (token.word != "const" && token.word != "mut" && token.word != "&") plain += token.word;
            if (plain == "String") plain = "std::core::String";
            return plain;
        };
        for (const auto &record : entries)
        {
            if (record.kind != "function") continue;
            const auto arity = record.parameters.size();
            const bool variadic = arity && str(record.parameters.back(), "label").find("...") != std::string::npos;
            if (!variadic && entered > arity) continue;
            size_t required = 0;
            for (const auto &parameter : record.parameters)
            {
                const auto label = str(parameter, "label");
                if (label.find('=') == std::string::npos && label.find("...") == std::string::npos) ++required;
            }
            if (closed && entered < required) continue;
            bool accepted = true;
            for (size_t index = 0; index < arguments.size(); ++index)
            {
                const auto expression = trim(arguments[index].c_str());
                if (expression.empty() || !arity) continue;
                auto label = str(record.parameters[std::min(index, arity - 1)], "label");
                const auto equal = label.find('=');
                if (equal != label.npos) label.resize(equal);
                const auto spread = label.find("...");
                if (spread != label.npos) label.erase(spread, 3);
                const auto shape = lspFunctionShape("void fn(" + label + ")");
                if (!shape.valid || shape.arguments.empty()) continue;
                const auto expected = normalized(qualify(shape.arguments.front(), record.module));
                const auto actual = normalized(infer(expression, cursor));
                if (actual.empty() || expected.empty() || actual == expected) continue;
                // 数值转换仍是合法候选；精确的范围和借用规则由编译器诊断负责。
                const auto numeric = [&](const std::string &type) {
                    return lspIntegerBits(type) || type == "float32" || type == "float64" || type == "bool" || type == "char";
                };
                if (numeric(actual) && numeric(expected)) continue;
                if (std::isupper(static_cast<unsigned char>(expected.front())) && std::none_of(records.begin(), records.end(), [&](const Record &type) { return isType(type) && (type.name == expected || type.qualified == expected); }) && expected.find("::") == expected.npos) continue;
                accepted = false;
                break;
            }
            if (accepted) result.push_back(record);
        }
        return result;
    }

    /**
     * @brief 将显式泛型实参或直接类型形参的推断结果代入调用返回类型。
     * @param record 函数声明。
     * @param result 尚未实例化的返回类型。
     * @param callee 含可选尖括号实参的被调名称。
     * @param arguments 调用实参。
     * @param cursor 调用位置。
     * @param depth 推断递归预算。
     * @return 已替换的返回类型；未确定的形参保留原文。
     */
    std::string instantiateResult(const Record &record, std::string result, const std::string &callee, const Memory::Vector<Memory::String> &arguments, size_t cursor, int depth) const
    {
        auto tokens = valueTokens(record.signature);
        std::vector<std::string> names;
        for (size_t i = 0; i + 1 < tokens.size(); ++i)
            if (tokens[i].word == record.name && tokens[i + 1].word == "<")
            {
                const auto end = groupEnd(tokens, i + 1, "<", ">");
                for (size_t j = i + 2; j + 1 < end; ++j)
                    if (identifier(tokens[j].word) && (tokens[j - 1].word == "<" || tokens[j - 1].word == ",")) names.push_back(tokens[j].word);
                break;
            }
        if (names.empty()) return qualify(result, record.module);
        std::map<std::string, std::string> values;
        const auto open = callee.find('<');
        if (open != callee.npos)
        {
            Memory::Vector<Memory::String> actual;
            size_t end = open;
            if (lepus_syntax::groupArguments(callee.c_str(), open, actual, end) && actual.size() == names.size())
                for (size_t i = 0; i < names.size(); ++i) values[names[i]] = trim(actual[i].c_str());
        }
        else
        {
            std::string params;
            for (const auto &parameter : record.parameters) params += (params.empty() ? "" : ", ") + str(parameter, "label");
            const auto shape = lspFunctionShape("void fn(" + params + ")");
            for (size_t i = 0; i < shape.arguments.size() && i < arguments.size(); ++i)
                if (std::find(names.begin(), names.end(), shape.arguments[i]) != names.end())
                {
                    auto actual = infer(arguments[i].c_str(), cursor, depth + 1);
                    if (actual.empty()) continue;
                    auto old = values.find(shape.arguments[i]);
                    if (old != values.end() && old->second != actual) return "";
                    values[shape.arguments[i]] = actual;
                }
        }
        std::string substituted;
        size_t previous = 0;
        for (const auto &token : valueTokens(result))
        {
            substituted += result.substr(previous, token.a - previous);
            auto found = values.find(token.word);
            if (found == values.end() && std::find(names.begin(), names.end(), token.word) != names.end()) return "";
            substituted += found == values.end() ? token.word : found->second;
            previous = token.b;
        }
        return qualify(substituted + result.substr(previous), record.module);
    }

    /**
     * @brief 解析表达式类型。
     * @param value 接收者或初始化式。
     * @param cursor 可见位置。
     * @param depth 递归深度，限制循环初始化。
     * @return 唯一可确定的类型；未知返回空串。
     */
    std::string infer(std::string value, size_t cursor, int depth = 0) const
    {
        if (depth > 24) return "";
        value = trim(value);
        const auto originalValue = value;
        if (starts(value, "f\"")) return qualify("std::core::String");
        auto t = valueTokens(value);
        if (t.empty()) return "";
        auto shape = lspFunctionShape(value);
        if (shape.valid)
        {
            if (!shape.result.empty() && shape.result != "let") return lspFunctionText(shape);
            // 初始化式的精确起点由绑定传入；不能退回到其他作用域的同文表达式。
            auto at = source.find(value, cursor);
            const auto expected = at == source.npos ? "" : contextualType(at, depth + 1);
            const auto context = lspFunctionShape(expected);
            if (context.valid && !context.result.empty() && context.result != "let") return expected;
            size_t body = 0;
            while (body < t.size() && t[body].word != "{") ++body;
            if (body == t.size()) return "";
            const auto end = groupEnd(t, body, "{", "}");
            if (!end || end > t.size()) return "";
            std::set<std::string> results;
            size_t tail = body + 1;
            int blockDepth = 0;
            for (size_t i = tail; i + 1 < end; ++i)
            {
                if (t[i].word == "return")
                {
                    size_t stop = i + 1;
                    while (stop + 1 < end && t[stop].word != ";")
                    {
                        if (t[stop].word == "(" || t[stop].word == "[" || t[stop].word == "{")
                            stop = groupEnd(t, stop, t[stop].word, t[stop].word == "(" ? ")" : t[stop].word == "[" ? "]" :
                                                                                                                     "}");
                        else
                            ++stop;
                    }
                    const auto result = stop == i + 1 ? "void" : infer(value.substr(t[i + 1].a, t[stop - 1].b - t[i + 1].a), at == source.npos ? cursor : at + t[i].a, depth + 1);
                    if (result.empty()) return "";
                    results.insert(result);
                }
                // 返回表达式中的匿名函数属于下一层，不能收集其内部 return。
                if (t[i].word == "fn")
                {
                    size_t nested = i + 1;
                    while (nested + 1 < end && t[nested].word != "{") ++nested;
                    if (nested + 1 < end) i = groupEnd(t, nested, "{", "}") - 1;
                    continue;
                }
                if (t[i].word == "(" || t[i].word == "[")
                {
                    i = groupEnd(t, i, t[i].word, t[i].word == "(" ? ")" : "]") - 1;
                    continue;
                }
                if (t[i].word == "{") ++blockDepth;
                if (t[i].word == "}") --blockDepth;
                if (t[i].word == ";" && !blockDepth) tail = i + 1;
            }
            if (tail + 1 < end && t[tail].word != "return")
            {
                const auto result = infer(value.substr(t[tail].a, t[end - 2].b - t[tail].a), at == source.npos ? cursor : at + t[tail].a, depth + 1);
                if (result.empty()) return "";
                results.insert(result);
            }
            if (results.empty()) return "";
            if (results.size() != 1) return "";
            shape.result = *results.begin();
            return lspFunctionText(shape);
        }
        if (t.back().word == "?")
        {
            auto sourceType = infer(value.substr(0, t.back().a), cursor, depth + 1);
            return propagationTypes(sourceType).first;
        }
        if (t.front().word == "if" || t.front().word == "match")
        {
            std::set<std::string> results;
            auto origin = source.find(value, cursor);
            if (origin == source.npos) origin = cursor;
            for (size_t i = 0; i < t.size(); ++i)
                if (t[i].word == "{")
                {
                    if (t.front().word == "match" && (!i || t[i - 1].word != "=>")) continue;
                    auto end = groupEnd(t, i, "{", "}");
                    if (end <= i + 1) break;
                    bool complex = false;
                    bool hasResult = false;
                    for (size_t j = i + 1; j + 1 < end; ++j)
                        if (t[j].word == ";") complex = true;
                    if (!complex && end > i + 2)
                    {
                        auto result = infer(value.substr(t[i + 1].a, t[end - 2].b - t[i + 1].a), origin + t[i + 1].a, depth + 1);
                        if (result.empty()) return "";
                        results.insert(result);
                        hasResult = true;
                    }
                    else
                        for (size_t j = i + 1; j + 1 < end; ++j)
                            if (t[j].word == "break")
                            {
                                size_t stop = j + 1;
                                while (stop + 1 < end && t[stop].word != ";") ++stop;
                                if (stop > j + 1)
                                {
                                    auto result = infer(value.substr(t[j + 1].a, t[stop - 1].b - t[j + 1].a), origin + t[j].a, depth + 1);
                                    if (result.empty()) return "";
                                    results.insert(result);
                                    hasResult = true;
                                }
                            }
                    if (!hasResult) return "";
                    i = end - 1;
                }
            return results.size() == 1 ? *results.begin() : "";
        }
        if (t.front().word == "(" && groupEnd(t, 0, "(", ")") == t.size())
            return infer(value.substr(t.front().b, t.back().a - t.front().b), cursor, depth + 1);
        const auto split = lspBinarySplit(t);
        if (split != std::string::npos)
        {
            const auto &word = t[split].word;
            const auto leftText = trim(value.substr(0, t[split].a));
            const auto rightText = trim(value.substr(t[split].b));
            auto left = infer(leftText, cursor, depth + 1);
            auto right = infer(rightText, cursor, depth + 1);
            if (left.empty() || right.empty()) return "";
            if (lspBinaryPriority(word) <= 4) return "bool";
            if (word == "+" && (tail(left) == "String" || tail(right) == "String")) return "std::core::String";
            const bool leftLiteral = lspFitsIntegerLiteral(leftText, "uint64");
            const bool rightLiteral = lspFitsIntegerLiteral(rightText, "uint64");
            if (leftLiteral && !rightLiteral && lspFitsIntegerLiteral(leftText, right)) left = right;
            if (rightLiteral && !leftLiteral && lspFitsIntegerLiteral(rightText, left)) right = left;
            const auto leftBits = lspIntegerBits(left), rightBits = lspIntegerBits(right);
            if (leftBits && rightBits) return std::string(starts(left, "uint") || starts(right, "uint") ? "uint" : "int") + std::to_string(std::max(leftBits, rightBits));
            const bool leftNumeric = leftBits || left == "float32" || left == "float64" || left == "char" || left == "bool";
            const bool rightNumeric = rightBits || right == "float32" || right == "float64" || right == "char" || right == "bool";
            if (!leftNumeric || !rightNumeric) return "";
            if (left == "float64" || right == "float64") return "float64";
            if (left == "float32" || right == "float32") return "float32";
            return "int64";
        }
        bool call = t.back().word == ")";
        Memory::Vector<Memory::String> arguments;
        if (call)
        {
            int level = 0;
            size_t open = t.size() - 1;
            for (size_t i = t.size(); i--;)
            {
                if (t[i].word == ")") ++level;
                if (t[i].word == "(" && !--level)
                {
                    open = i;
                    break;
                }
            }
            value = trim(value.substr(0, t[open].a));
            size_t ignored = 0;
            lepus_syntax::groupArguments(originalValue.c_str(), t[open].a, arguments, ignored);
            if (value.empty()) return "";
        }
        int level = 0;
        size_t dot = value.npos;
        auto words = valueTokens(value);
        for (auto &word : words)
        {
            if (word.word == "(" || word.word == "[" || word.word == "<")
                ++level;
            else if (word.word == ")" || word.word == "]" || word.word == ">")
                --level;
            else if (!level && word.word == ".")
                dot = word.a;
        }
        if (dot != value.npos)
        {
            auto receiver = infer(value.substr(0, dot), cursor, depth + 1);
            auto memberName = trim(value.substr(dot + 1));
            if (call && memberName == "toString" && arguments.empty() && !receiver.empty()) return "std::core::String";
            auto entries = members(receiver, base(memberName));
            if (call) entries = selectedCalls(entries, arguments, cursor, depth + 1);
            std::set<std::string> results;
            for (auto &r : entries)
                if (call || r.kind == "member")
                {
                    auto result = resultType(r, receiver);
                    if (call && r.kind == "member")
                    {
                        const auto callable = lspFunctionShape(result);
                        if (!callable.valid) continue;
                        Record declaration;
                        declaration.name = "__closure";
                        declaration.signature = "__closure" + callable.generics;
                        for (const auto &parameter : callable.arguments) declaration.parameters.push_back(object({ { "label", parameter } }));
                        result = instantiateResult(declaration, callable.result, memberName, arguments, cursor, depth + 1);
                    }
                    auto explicitAt = memberName.find('<');
                    if (explicitAt != memberName.npos && !memberName.empty() && memberName.back() == '>')
                    {
                        auto argument = memberName.substr(explicitAt + 1, memberName.size() - explicitAt - 2);
                        auto parameter = r.name == "mapErr" ? "F" : "E";
                        auto tokens = valueTokens(result);
                        std::string replaced;
                        size_t previous = 0;
                        for (auto &token : tokens)
                        {
                            replaced += result.substr(previous, token.a - previous);
                            replaced += token.word == parameter ? argument : token.word;
                            previous = token.b;
                        }
                        result = replaced + result.substr(previous);
                    }
                    if (!result.empty()) results.insert(result);
                }
            return results.size() == 1 ? *results.begin() : "";
        }
        auto variantAt = value.rfind("::");
        if (variantAt != value.npos)
        {
            auto owner = value.substr(0, variantAt), variant = value.substr(variantAt + 2);
            auto ownerName = base(qualify(owner));
            if ((ownerName == "std::core::Result" && (variant == "Ok" || variant == "Fail")) || (ownerName == "std::core::Option" && (variant == "Value" || variant == "None"))) return qualify(owner);
        }
        if (!call)
        {
            const Binding *best = nullptr;
            auto scope = scopeAt(source, cursor);
            for (auto &b : vars)
                if (b.name == value && visible(b, scope, cursor) && (!best || b.scope.size() > best->scope.size() || (b.scope.size() == best->scope.size() && b.offset > best->offset))) best = &b;
            if (best)
            {
                if (best->kind == "function" && best->scope.size() == 1)
                {
                    size_t count = 0;
                    for (const auto &record : records)
                        if (record.kind == "function" && record.owner.empty() && (record.name == value || record.qualified == value)) ++count;
                    if (count > 1) return "";
                }
                return bindingType(*best, cursor, depth + 1);
            }
            if (words.size() == 1)
            {
                if (words[0].kind == 9) return words[0].word[0] == '"' ? "std::core::String" : "char";
                if (value == "true" || value == "false") return "bool";
                const bool binaryUnsigned = value.size() > 2 && (value[0] == 'b' || value[0] == 'B') && value.back() == 'u' && std::all_of(value.begin() + 1, value.end() - 1, [](char ch) { return ch == '0' || ch == '1' || ch == '_'; });
                if (words[0].kind == 10 || binaryUnsigned)
                {
                    if (!value.empty() && value.back() == 'u') return "uint64";
                    const bool decimal = !starts(value, "0x") && !starts(value, "0X");
                    if (decimal && !value.empty() && value.back() == 'f') return "float32";
                    return decimal && value.find_first_of(".eE") != value.npos ? "float64" : "int64";
                }
            }
            return "";
        }
        auto name = base(value);
        /* `copy(x)` 还是调用形式，运算符 `move x` 不需要在这里特判：它不改变操作数的类型。 */
        if ((name == "copy" || name == "std::core::copy") && t.back().word == ")")
        {
            size_t open = 0;
            while (open < t.size() && t[open].word != "(") ++open;
            if (open < t.size())
            {
                auto operand = trim(originalValue.substr(t[open].b, t.back().a - t[open].b));
                if (!operand.empty() && operand[0] == '&') operand = trim(operand.substr(1));
                return infer(operand, cursor, depth + 1);
            }
        }
        for (auto &r : records)
            if (isType(r) && (r.qualified == name || r.name == name || ends(r.qualified, "::" + name))) return qualify(value);
        std::vector<Record> functions;
        for (const auto &record : records)
            if (record.kind == "function" && (record.qualified == name || (record.owner.empty() && record.name == name) || ends(record.qualified, "::" + name))) functions.push_back(record);
        if (functions.empty())
        {
            const auto callable = lspFunctionShape(infer(!value.empty() && value.back() == '>' ? base(value) : value, cursor, depth + 1));
            if (callable.valid)
            {
                Record declaration;
                declaration.name = "__closure";
                declaration.signature = "__closure" + callable.generics;
                for (const auto &parameter : callable.arguments) declaration.parameters.push_back(object({ { "label", parameter } }));
                return instantiateResult(declaration, callable.result, value, arguments, cursor, depth + 1);
            }
        }
        std::set<std::string> results;
        for (auto &r : selectedCalls(functions, arguments, cursor, depth + 1))
            if (r.kind == "function" && (r.qualified == name || (r.owner.empty() && r.name == name) || ends(r.qualified, "::" + name)))
            {
                auto type = instantiateResult(r, resultType(r, ""), value, arguments, cursor, depth + 1);
                if (!type.empty() && base(type) != "let") results.insert(type);
            }
        return results.size() == 1 ? *results.begin() : "";
    }

    /**
     * @brief 查询显式传播协议的成功及失败类型。
     * @param type 来源类型。
     * @return 成功类型与传播载荷。
     */
    std::pair<std::string, std::string> propagationTypes(const std::string &type) const
    {
        auto head = base(qualify(type));
        std::string signature = type;
        if (head == "std::core::Result" || head == "std::core::Option")
        {
            auto open = signature.find('<');
            if (open == signature.npos) return {};
            auto tokens = valueTokens(signature.substr(open));
            int level = 0;
            std::vector<std::string> arguments;
            std::string current;
            for (size_t i = 1; i < tokens.size(); ++i)
            {
                auto word = tokens[i].word;
                if (!level && (word == "," || word == ">"))
                {
                    arguments.push_back(current);
                    current.clear();
                    if (word == ">") break;
                }
                else
                {
                    current += word;
                    if (word == "<")
                        ++level;
                    else if (word == ">")
                        --level;
                }
            }
            if (arguments.empty()) return {};
            return { qualify(arguments[0]), arguments.size() > 1 ? "ErrorResidual<" + arguments[1] + ">" : "NoneResidual" };
        }
        for (auto &r : records)
            if (isType(r) && r.qualified == head)
            {
                auto tokens = valueTokens(r.signature);
                for (size_t i = 0; i + 2 < tokens.size(); ++i)
                    if ((tokens[i].word == "Try" || tokens[i].word == "TryMove") && tokens[i + 1].word == "<")
                    {
                        std::string output, residual;
                        int level = 0;
                        bool second = false;
                        for (size_t j = i + 2; j < tokens.size(); ++j)
                        {
                            auto word = tokens[j].word;
                            if (!level && word == ">")
                            {
                                Record result;
                                result.module = r.module;
                                result.type = output;
                                auto actualOutput = resultType(result, type);
                                result.type = residual;
                                return { actualOutput, resultType(result, type) };
                            }
                            if (!level && word == ",")
                            {
                                second = true;
                                continue;
                            }
                            (second ? residual : output) += word;
                            if (word == "<")
                                ++level;
                            else if (word == ">")
                                --level;
                        }
                    }
            }
        return {};
    }

    /**
     * @brief 获取别名限定的静态成员或枚举变体所属的类型名。
     * @param type 包含泛型实参的别名拼写。
     * @return 已展开类型的限定名，非别名或无法展开时为空。
     */
    std::string aliasOwner(const std::string &type) const
    {
        const auto name = base(type);
        if (std::none_of(records.begin(), records.end(), [&](const Record &record) {
                return record.kind == "alias" && (record.name == name || record.qualified == name);
            })) return {};
        const auto target = base(qualify(type));
        return target != name && std::none_of(records.begin(), records.end(), [&](const Record &record) {
            return record.kind == "alias" && record.qualified == target;
        }) ? target : std::string();
    }

    /**
     * @brief 获取指定类型及其迭代器适配的直接成员声明。
     * @param type 实例类型。
     * @param name 成员过滤名，为空时返回全部成员。
     * @param includeStatic 是否包含静态成员与枚举变体。
     * @return 匹配的成员声明列表。
     */
    std::vector<Record> members(const std::string &type, const std::string &name = "", bool includeStatic = false) const
    {
        std::vector<Record> out;
        if (type.empty()) return out;
        auto owner = base(qualify(type));
        for (auto &r : records)
            if (!r.owner.empty() && r.name != tail(r.owner) && (includeStatic || (r.kind != "variant" && !starts(r.signature, "static "))) && (r.module.empty() ? r.owner : r.module + "::" + r.owner) == owner && (name.empty() || r.name == name)) out.push_back(r);
        // 编译器把这些实例调用改写为 std::iter 函数调用。沿用可见函数的签名和文档，
        // 并从参数列表移除由接收者提供的第一个实参。
        static const std::map<std::string, std::map<std::string, std::string>> iteratorMethods{
            { "std::core::List", { { "listIter", "iter" }, { "listIterMut", "iterMut" }, { "listIntoIter", "intoIter" } } },
            { "std::core::Set", { { "setIter", "iter" }, { "setIntoIter", "intoIter" } } },
            { "std::core::Map", { { "mapIter", "iter" }, { "mapIntoIter", "intoIter" } } },
            { "std::core::String", { { "chars", "chars" } } },
        };
        static const std::set<std::string> iteratorAdapters{
            "map", "filter", "filterMap", "mapWhile", "takeWhile", "skipWhile", "findMap",
            "fold", "tryFold", "scan", "take", "skip", "zip", "cycle", "chain", "rev",
            "enumerate", "peekingTakeWhile", "stepBy", "fuse", "inspect", "sameItems", "collect"
        };
        const auto methods = iteratorMethods.find(owner);
        if (!includeStatic && (methods != iteratorMethods.end() || owner == "std::iter::Iter"))
            for (const auto &record : records)
            {
                if (record.module != "std::iter" || !record.owner.empty() || record.kind != "function" || record.parameters.empty()) continue;
                std::string member;
                if (methods != iteratorMethods.end())
                {
                    const auto method = methods->second.find(record.name);
                    if (method != methods->second.end()) member = method->second;
                }
                else if (iteratorAdapters.count(record.name))
                    member = record.name;
                if (member.empty() || (!name.empty() && name != member)) continue;
                const auto function = record.signature.find(" " + record.name);
                if (function == std::string::npos) continue;
                auto method = record;
                method.name = member;
                method.owner = tail(owner);
                method.type = record.signature.substr(0, function);
                method.signature = method.type + " " + member + "(";
                method.parameters.erase(method.parameters.begin());
                for (const auto &parameter : method.parameters)
                {
                    if (method.signature.back() != '(') method.signature += ", ";
                    method.signature += str(parameter, "label");
                }
                method.signature += ")";
                out.push_back(std::move(method));
            }
        if (!includeStatic && (name.empty() || name == "toString") && std::none_of(out.begin(), out.end(), [](const Record &record) { return record.name == "toString" && record.parameters.empty(); }))
        {
            Record method;
            method.name = "toString";
            method.owner = owner;
            method.qualified = owner + "::toString";
            method.signature = "String toString()";
            method.type = "std::core::String";
            method.documentation = "返回拥有型字符串。默认结构体使用 {值, ...}，List 使用 [...]，Set/Map 使用 {...}，元组使用 (...)；嵌套字符串加引号。自定义无参 toString 或 ImplicitConvert<String> 优先。";
            method.source = "source/semantics/value_text.cpp";
            out.push_back(std::move(method));
        }
        return out;
    }
};
/**
 * @brief 按名称、成员接收者或限定名查找当前可见的声明候选。
 * @param records 当前可见的符号声明集合。
 * @param name 待解析的名称或后缀表达式。
 * @param source 当前源码文本。
 * @param cursor 查询位置的字节偏移。
 * @param types 当前可见的类型名集合。
 * @return 解析到的声明列表；无法确定接收者时为空。
 */
std::vector<Record> matching(const std::vector<Record> &records,
                             const std::string &name, const std::string &source,
                             size_t cursor,
                             const std::set<std::string> &types)
{
    if (starts(name, "$"))
        return matching(records, name.substr(1), source, cursor, types);
    std::vector<Record> out;
    auto dot = name.rfind('.');
    if (dot != name.npos)
    {
        auto receiver = name.substr(0, dot), member = name.substr(dot + 1);
        ReceiverTypes resolver(records, source, types);
        return resolver.members(resolver.infer(receiver, cursor), member);
    }
    const auto separator = name.rfind("::");
    for (const auto &r : records)
        if (separator != name.npos ? (r.qualified == name || ends(r.qualified, "::" + name)) : (r.name == name && r.owner.empty()))
            out.push_back(r);
    if (separator != name.npos && out.empty())
    {
        const auto receiver = name.substr(0, separator);
        const auto head = receiver.substr(0, receiver.find('<'));
        if (std::any_of(records.begin(), records.end(), [&](const Record &record) {
                return record.kind == "alias" && (record.name == head || record.qualified == head);
            }))
        {
            const auto target = ReceiverTypes(records, source, types).aliasOwner(receiver);
            if (!target.empty())
            {
                const auto member = target + name.substr(separator);
                for (const auto &r : records)
                    if (r.qualified == member) out.push_back(r);
            }
        }
    }
    if (name.find("::") == name.npos && std::count_if(out.begin(), out.end(), [](const Record &entry) {
            return entry.module != "std::core";
        }) == 1 && std::any_of(out.begin(), out.end(), [](const Record &entry) { return entry.kind == "alias"; }))
        out.erase(std::remove_if(out.begin(), out.end(), [](const Record &entry) {
            return entry.module == "std::core" && entry.kind != "function";
        }), out.end());
    if (name.find("::") == name.npos && std::any_of(out.begin(), out.end(), [](const Record &entry) {
            return entry.module != "std::core" && entry.kind == "function";
        }))
        out.erase(std::remove_if(out.begin(), out.end(), [](const Record &entry) {
                      return entry.module == "std::core" && entry.kind == "function";
                  }),
                  out.end());
    return out;
}
/**
 * @brief 按 Lepus 源码格式规则重新排版文本，保护注释与多行字符串内容。
 * @param s 待排版的源码。
 * @return 排版后的源码文本。
 */
std::string format(const std::string &s)
{
    std::string mask = s;
    std::set<int> protectedLines;
    for (auto &t : lex(s, true, true))
        if (t.kind == 8 || t.kind == 9)
        {
            int line = integer(get(position(s, t.a), "line"));
            if (s.substr(t.a, t.b - t.a).find('\n') != s.npos)
            {
                for (size_t p = t.a; p < t.b; ++p)
                {
                    protectedLines.insert(line);
                    if (s[p] == '\n')
                        ++line;
                }
                protectedLines.insert(line);
            }
            for (size_t p = t.a; p < t.b; ++p)
                if (mask[p] != '\n')
                    mask[p] = ' ';
        }
    std::istringstream input(s), code(mask);
    std::string line, m, out;
    int depth = 0, n = 0;
    while (std::getline(input, line) && std::getline(code, m))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        auto v = trim(m);
        int closing = 0;
        while (size_t(closing) < v.size() && v[closing] == '}')
            ++closing;
        auto content = trim(line);
        if (protectedLines.count(n) || starts(content, "$"))
            out += line;
        else if (!content.empty())
            out +=
                std::string(size_t(std::max(0, depth - closing)) * 4, ' ') + content;
        out += '\n';
        depth = std::max(0, depth + int(std::count(m.begin(), m.end(), '{')) - int(std::count(m.begin(), m.end(), '}')));
        ++n;
    }
    return out;
}

// HTTP 包的完整 SHA-256，与源码内容指纹分别使用，不能互相替代。
/**
 * @brief 计算 HTTP 依赖包的完整 SHA-256 摘要，与源码内容指纹分别使用。
 * @param input 待计算摘要的字节数据。
 * @return 64 位小写十六进制摘要。
 */
std::string sha256(const std::string &input)
{
    static const uint32_t constants[] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
        0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
        0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
        0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
        0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
        0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
        0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };
    std::array<uint32_t, 8> hash{ 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                  0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    auto r = [](uint32_t v, int n) { return (v >> n) | (v << (32 - n)); };
    std::string data = input;
    uint64_t bits = uint64_t(data.size()) * 8;
    data += char(0x80);
    while (data.size() % 64 != 56)
        data += '\0';
    for (int i = 7; i >= 0; --i)
        data += char(bits >> (i * 8));
    for (size_t at = 0; at < data.size(); at += 64)
    {
        uint32_t w[64]{};
        for (int i = 0; i < 16; ++i)
            for (int j = 0; j < 4; ++j)
                w[i] = (w[i] << 8) | uint8_t(data[at + i * 4 + j]);
        for (int i = 16; i < 64; ++i)
        {
            auto x = w[i - 15], y = w[i - 2];
            w[i] = w[i - 16] + (r(x, 7) ^ r(x, 18) ^ (x >> 3)) + w[i - 7] + (r(y, 17) ^ r(y, 19) ^ (y >> 10));
        }
        auto v = hash;
        for (int i = 0; i < 64; ++i)
        {
            auto a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], f = v[5], g = v[6],
                 h = v[7];
            uint32_t first = h + (r(e, 6) ^ r(e, 11) ^ r(e, 25)) + ((e & f) ^ (~e & g)) + constants[i] + w[i],
                     second = (r(a, 2) ^ r(a, 13) ^ r(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            v = { first + second, a, b, c, d + first, e, f, g };
        }
        for (int i = 0; i < 8; ++i)
            hash[i] += v[i];
    }
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (auto v : hash)
        out << std::setw(8) << v;
    return out.str();
}
/**
 * @brief 计算字节数据的 CRC32 校验值。
 * @param s 待计算校验值的字节数据。
 * @return 输入字节数据的 CRC32 校验值。
 */
uint32_t crc32(const std::string &s)
{
    uint32_t crc = ~0u;
    for (unsigned char c : s)
    {
        crc ^= c;
        for (int i = 0; i < 8; ++i)
            crc = (crc >> 1) ^ (0xedb88320u & uint32_t(-int(crc & 1)));
    }
    return ~crc;
}
/**
 * @brief 从归档字节流读取小端整数。
 * @param s 待读取的归档字节数据。
 * @param at 读取起始偏移。
 * @param count 读取的字节数，通常不超过 4。
 * @return 按小端字节序解码的整数值；数据截断时抛出运行时错误。
 */
uint32_t little(const std::string &s, size_t at, int count = 4)
{
    if (at > s.size() || size_t(count) > s.size() - at)
        throw std::runtime_error("压缩包截断");
    uint32_t value = 0;
    for (int i = count - 1; i >= 0; --i)
        value = (value << 8) | uint8_t(s[at + size_t(i)]);
    return value;
}
constexpr size_t downloadLimit = 64 * 1024 * 1024,
                 unpackLimit = 256 * 1024 * 1024;
/**
 * @brief 用 miniz 解压归档中的 DEFLATE 数据块并校验解压大小。
 * @param data 压缩数据。
 * @param size 期望的解压后字节数，同时作为解压上限。
 * @return 解压后的原始字节数据；数据无效或超出限制时抛出运行时错误。
 */
std::string inflate(const std::string &data, size_t size)
{
    if (size > unpackLimit)
        throw std::runtime_error("在线依赖解压超出限制");
    std::string output(std::max<size_t>(1, size), '\0');
    size_t written = tinfl_decompress_mem_to_mem(output.data(), output.size(),
                                                 data.data(), data.size(), 0);
    if (written != size)
        throw std::runtime_error("无效 Deflate 压缩数据");
    output.resize(size);
    return output;
}
/**
 * @brief 通过 WinHTTP 或 curl 下载 HTTP/HTTPS 依赖资源并校验响应状态。
 * @param url 依赖资源的下载地址。
 * @return 下载得到的响应体；网络错误、状态码异常或超过 64 MiB 时抛出运行时错误。
 */
std::string download(const std::string &url)
{
#ifdef _WIN32
    struct Http
    {
        HINTERNET h = nullptr;
        /**
         * @brief 关闭下载过程持有的网络句柄。
         */
        ~Http()
        {
            if (h)
                WinHttpCloseHandle(h);
        }
    };
    auto wide = fs::u8path(url).wstring();
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength =
        DWORD(-1);
    if (!WinHttpCrackUrl(wide.c_str(), DWORD(wide.size()), 0, &parts) || (parts.nScheme != INTERNET_SCHEME_HTTP && parts.nScheme != INTERNET_SCHEME_HTTPS))
        throw std::runtime_error("仅支持 HTTP/HTTPS 来源");
    std::wstring host(parts.lpszHostName, parts.dwHostNameLength),
        path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength)
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    if (path.empty())
        path = L"/";
    const auto agent = std::string("Lepus/") + lepus_package::compilerVersion;
    const std::wstring wideAgent(agent.begin(), agent.end());
    Http session{ WinHttpOpen(wideAgent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0) };
    if (!session.h)
        throw std::runtime_error("无法初始化 HTTP");
    WinHttpSetTimeouts(session.h, 30000, 30000, 30000, 30000);
    Http connection{ WinHttpConnect(session.h, host.c_str(), parts.nPort, 0) };
    if (!connection.h)
        throw std::runtime_error("无法连接依赖服务器");
    Http request{ WinHttpOpenRequest(
        connection.h, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) };
    if (!request.h || !WinHttpSendRequest(request.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(request.h, nullptr))
        throw std::runtime_error("在线依赖请求失败");
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(
            request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            nullptr, &status, &size, nullptr)
        || status < 200 || status >= 300)
        throw std::runtime_error("在线依赖 HTTP 状态：" + std::to_string(status));
    std::string out;
    char buffer[65536];
    DWORD used = 0;
    while (true)
    {
        if (!WinHttpReadData(request.h, buffer, sizeof(buffer), &used))
            throw std::runtime_error("在线依赖读取失败");
        if (!used)
            break;
        if (used > downloadLimit - out.size())
            throw std::runtime_error("在线依赖下载超过 64 MiB");
        out.append(buffer, used);
    }
    return out;
#else
    Temporary tmp;
    auto result = execute(
        { "curl", "--fail", "--location", "--proto", "=http,https",
          "--proto-redir", "=http,https", "--max-time", "30", "--max-filesize",
          "67108864", "--output", (tmp.path / "download").u8string(), "--", url },
        fs::current_path(), "", 35);
    if (result.code)
        throw std::runtime_error("在线依赖下载失败：" + result.error);
    if (fs::file_size(tmp.path / "download") > downloadLimit)
        throw std::runtime_error("在线依赖下载超过 64 MiB");
    return read(tmp.path / "download");
#endif
}
/**
 * @brief 解包 ZIP/TAR 依赖归档，校验路径安全并限制文件数量与总大小。
 * @param data 归档字节数据。
 * @param destination 解压目标目录。
 * @return 含 lepus.toml 的项目根目录；路径不安全或结构不符时抛出运行时错误。
 */
fs::path extract(std::string data, const fs::path &destination)
{
    size_t count = 0, total = 0;
    std::set<std::string> written;
    auto store = [&](std::string name, const std::string &content,
                     bool directory) {
        std::replace(name.begin(), name.end(), '\\', '/');
        auto p = fs::u8path(name);
        if (name.empty() || name[0] == '/' || name.find(':') != name.npos || name.find('\0') != name.npos)
            throw std::runtime_error("在线依赖包含不安全路径：" + name);
        for (const auto &part : p)
            if (part == "..")
                throw std::runtime_error("在线依赖包含不安全路径：" + name);
        if (++count > 10000 || content.size() > unpackLimit - total)
            throw std::runtime_error("在线依赖解压大小或文件数量超出限制");
        total += content.size();
        auto target = destination / p;
        if (directory)
            fs::create_directories(target);
        else
        {
            if (!written.insert(p.lexically_normal().generic_u8string()).second)
                throw std::runtime_error("压缩包包含重复文件");
            fs::create_directories(target.parent_path());
            write(target, content);
        }
    };
    if (starts(data, "PK\003\004") || starts(data, "PK\005\006"))
    {
        size_t eocd = data.rfind("PK\005\006");
        if (eocd == data.npos || data.size() - eocd < 22)
            throw std::runtime_error("无效 ZIP 目录");
        if (little(data, eocd + 4, 2) || little(data, eocd + 6, 2))
            throw std::runtime_error("不支持分卷 ZIP");
        size_t entries = little(data, eocd + 10, 2), at = little(data, eocd + 16);
        if (entries > 10000)
            throw std::runtime_error("ZIP 文件数量超出限制");
        for (size_t n = 0; n < entries; ++n)
        {
            if (little(data, at) != 0x02014b50)
                throw std::runtime_error("无效 ZIP 文件项");
            auto flags = little(data, at + 8, 2), method = little(data, at + 10, 2),
                 crc = little(data, at + 16), compressed = little(data, at + 20),
                 size = little(data, at + 24), names = little(data, at + 28, 2),
                 extra = little(data, at + 30, 2), comment = little(data, at + 32, 2),
                 attributes = little(data, at + 38), local = little(data, at + 42);
            if (flags & 1 || size == 0xffffffffu || compressed == 0xffffffffu)
                throw std::runtime_error("不支持加密或 ZIP64 压缩包");
            uint32_t mode = (attributes >> 16) & 0170000;
            if (mode && mode != 0100000 && mode != 0040000)
                throw std::runtime_error("在线依赖不支持链接或特殊文件");
            if (at + 46 > data.size() || names > data.size() - at - 46)
                throw std::runtime_error("ZIP 文件名截断");
            auto name = data.substr(at + 46, names);
            if (little(data, local) != 0x04034b50)
                throw std::runtime_error("无效 ZIP 本地文件项");
            size_t body = size_t(local) + 30 + little(data, local + 26, 2) + little(data, local + 28, 2);
            if (body > data.size() || compressed > data.size() - body || size > unpackLimit - total)
                throw std::runtime_error("ZIP 数据截断或过大");
            auto bytes = data.substr(body, compressed);
            if (method == 8)
                bytes = inflate(bytes, size);
            else if (method != 0 || bytes.size() != size)
                throw std::runtime_error("不支持的 ZIP 压缩方法");
            if (crc32(bytes) != crc)
                throw std::runtime_error("ZIP CRC 不匹配");
            store(name, bytes, ends(name, "/"));
            at += 46 + names + extra + comment;
        }
    }
    else
    {
        if (data.size() > 2 && uint8_t(data[0]) == 0x1f && uint8_t(data[1]) == 0x8b)
        {
            if (data.size() < 18 || uint8_t(data[2]) != 8 || (uint8_t(data[3]) & 0xe0))
                throw std::runtime_error("无效 Gzip 头");
            size_t at = 10;
            unsigned flags = uint8_t(data[3]);
            if (flags & 4)
            {
                auto length = little(data, at, 2);
                at += 2 + length;
            }
            for (auto bit : { 8, 16 })
                if (flags & bit)
                {
                    auto end = data.find('\0', at);
                    if (end == data.npos)
                        throw std::runtime_error("Gzip 头截断");
                    at = end + 1;
                }
            if (flags & 2)
                at += 2;
            if (at > data.size() - 8)
                throw std::runtime_error("Gzip 头截断");
            auto expected = little(data, data.size() - 8),
                 size = little(data, data.size() - 4);
            data = inflate(data.substr(at, data.size() - 8 - at), size);
            if (crc32(data) != expected)
                throw std::runtime_error("Gzip CRC 不匹配");
        }
        if (data.size() > unpackLimit)
            throw std::runtime_error("TAR 包过大");
        auto octal = [&](size_t at, size_t width) {
            size_t value = 0;
            auto end = at + width;
            if (end > data.size())
                throw std::runtime_error("TAR 头截断");
            while (at < end && (data[at] == ' ' || data[at] == '\0'))
                ++at;
            for (; at < end && data[at] != '\0' && data[at] != ' '; ++at)
            {
                if (data[at] < '0' || data[at] > '7' || value > unpackLimit)
                    throw std::runtime_error("无效 TAR 数值");
                value = value * 8 + size_t(data[at] - '0');
            }
            return value;
        };
        auto tarText = [&](size_t at, size_t width) {
            auto value = data.substr(at, width);
            auto end = value.find('\0');
            if (end != value.npos)
                value.resize(end);
            return value;
        };
        std::string longName;
        for (size_t at = 0; at + 512 <= data.size();)
        {
            bool zero = true;
            for (size_t i = at; i < at + 512; ++i)
                if (data[i])
                {
                    zero = false;
                    break;
                }
            if (zero)
                break;
            size_t checksum = 0;
            for (size_t i = 0; i < 512; ++i)
                checksum += i >= 148 && i < 156 ? 32 : uint8_t(data[at + i]);
            if (checksum != octal(at + 148, 8))
                throw std::runtime_error("TAR 头校验失败");
            auto size = octal(at + 124, 12);
            auto name = longName.empty() ? tarText(at, 100) : longName;
            longName.clear();
            auto prefix = tarText(at + 345, 155);
            if (!prefix.empty())
                name = prefix + "/" + name;
            if (size > data.size() - at - 512 || size > unpackLimit - total)
                throw std::runtime_error("TAR 内容截断或过大");
            auto content = data.substr(at + 512, size);
            auto type = data[at + 156];
            if (type == 'L')
            {
                longName = content;
                if (!longName.empty() && longName.back() == '\0')
                    longName.pop_back();
            }
            else if (type == '0' || type == '\0' || type == '5')
                store(name, content, type == '5');
            else
                throw std::runtime_error("在线依赖不支持链接、特殊文件或扩展 TAR 项");
            at += 512 + ((size + 511) / 512) * 512;
        }
    }
    if (fs::is_regular_file(destination / "lepus.toml"))
        return destination;
    std::vector<fs::path> children;
    for (auto &child : fs::directory_iterator(destination))
        children.push_back(child.path());
    if (children.size() == 1 && fs::is_directory(children[0]) && fs::is_regular_file(children[0] / "lepus.toml"))
        return children[0];
    throw std::runtime_error("在线依赖压缩包根目录或唯一顶层目录需要 lepus.toml");
}
const std::string toolVersion = lepus_package::compilerVersion;
/**
 * @brief 校验依赖包声明的 compiler 版本要求是否满足当前编译器版本。
 * @param data 依赖包解析后的 TOML 数据。
 * @note package.compiler 须为 >=X.Y.Z 形式，版本不足时抛出运行时错误。
 */
void checkVersion(const toml::Value &data)
{
    auto requirement = text(field(field(data, "package"), "compiler"));
    if (requirement.empty())
        return;
    if (!std::regex_match(requirement, std::regex(R"(>=\d+\.\d+\.\d+)")))
        throw std::runtime_error("package.compiler 必须为 >=X.Y.Z");
    auto parts = [](const std::string &s) {
        std::array<int, 3> values{};
        std::istringstream input(s);
        std::string word;
        for (auto &v : values)
        {
            std::getline(input, word, '.');
            v = std::stoi(word);
        }
        return values;
    };
    if (parts(toolVersion) < parts(requirement.substr(2)))
        throw std::runtime_error("编译器版本不满足 " + requirement);
}
/**
 * @brief 用新锁文件替换目标锁文件。
 * @param from 临时锁文件路径。
 * @param to 最终锁文件路径。
 */
void replaceFile(const fs::path &from, const fs::path &to)
{
#ifdef _WIN32
    if (!MoveFileExW(from.c_str(), to.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("无法更新锁文件：" + to.u8string());
#else
    fs::rename(from, to);
#endif
}
/**
 * @brief 解析本地路径、带 SHA-256 的 HTTP 归档或 Git 提交来源，返回依赖根目录。
 * @param base 当前工程根目录，用于解析相对路径与调用 git。
 * @param name 依赖名称，仅允许字母、数字、下划线与连字符。
 * @param source 依赖来源，支持 path:、URL#sha256= 或 git+URL#提交号。
 * @param offline 是否禁止联网，仅使用已有本地缓存。
 * @param refresh 是否允许下载并刷新在线依赖缓存。
 * @param libraries 在线依赖缓存的存放目录。
 * @return 规范化后的依赖根目录；来源或校验失败时抛出运行时错误。
 */
fs::path dependencyRoot(const fs::path &base, const std::string &name,
                        const std::string &source, bool offline, bool refresh,
                        const fs::path &libraries)
{
    if (!std::regex_match(name, std::regex("[A-Za-z0-9_-]+")) || source.empty())
        throw std::runtime_error("非法依赖名称或来源：" + name);
    if (starts(source, "http://") || starts(source, "https://"))
    {
        std::smatch match;
        if (!std::regex_match(
                source, match,
                std::regex(R"((https?://[^#]+)#sha256=([0-9a-fA-F]{64}))")))
            throw std::runtime_error("HTTP 依赖必须使用 URL#sha256=完整64位摘要");
        auto digest = match[2].str();
        std::transform(digest.begin(), digest.end(), digest.begin(),
                       [](unsigned char c) { return char(std::tolower(c)); });
        auto root = libraries / (name + "-" + digest);
        if (fs::exists(root))
            return normalizedPath(root);
        if (offline || !refresh)
            throw std::runtime_error("离线缓存缺失：" + name + "；请先运行 lepus deps lock");
        fs::create_directories(libraries);
        Temporary tmp;
        auto bytes = download(match[1]);
        if (sha256(bytes) != digest)
            throw std::runtime_error("在线依赖 SHA-256 不匹配：" + name);
        auto staging = tmp.path / "unpacked";
        fs::create_directory(staging);
        struct Cleanup
        {
            fs::path p;
            /**
             * @brief 删除解压或检出使用的临时目录。
             */
            ~Cleanup()
            {
                std::error_code ec;
                fs::remove_all(p, ec);
            }
        } cleanup{ staging };
        auto package = extract(std::move(bytes), staging);
        manifest(package / "lepus.toml");
        std::error_code ec;
        fs::rename(package, root, ec);
        if (ec && !fs::is_directory(root))
            throw std::runtime_error("无法发布依赖缓存：" + ec.message());
        return normalizedPath(root);
    }
    if (!starts(source, "git+"))
        return normalizedPath(
            base / fs::u8path(starts(source, "path:") ? source.substr(5) : source));
    std::smatch match;
    if (!std::regex_match(source, match,
                          std::regex(R"(git\+(.+)#([0-9a-fA-F]{40}))"))
        || starts(match[1], "-"))
        throw std::runtime_error("Git 依赖必须使用 git+URL#完整40位提交号");
    auto url = match[1].str(), commit = match[2].str();
    auto root = libraries / (name + "-" + commit);
    auto git = [&](std::vector<std::string> args) {
        auto result = execute(args, base, "", 120);
        if (result.code)
            throw std::runtime_error("Git 依赖操作失败：" + result.error);
        return trim(result.output);
    };
    if (!fs::exists(root))
    {
        auto legacy = base / ".lepus" / "deps" / (name + "-" + commit);
        if (fs::exists(legacy))
            root = legacy;
        else
        {
            if (offline || !refresh)
                throw std::runtime_error("离线缓存缺失：" + name + "；请先运行 lepus deps lock");
            fs::create_directories(libraries);
            Temporary tmp;
            auto staging = tmp.path / "checkout";
            struct Cleanup
            {
                fs::path p;
                /**
                 * @brief 删除解压或检出使用的临时目录。
                 */
                ~Cleanup()
                {
                    std::error_code ec;
                    fs::remove_all(p, ec);
                }
            } cleanup{ staging };
            git({ "git", "clone", "--no-checkout", "--", url, staging.u8string() });
            git({ "git", "-C", staging.u8string(), "checkout", "--detach", commit });
            fs::rename(staging, root);
        }
    }
    auto head = git({ "git", "-C", root.u8string(), "rev-parse", "HEAD" });
    std::transform(commit.begin(), commit.end(), commit.begin(),
                   [](unsigned char c) { return char(std::tolower(c)); });
    if (head != commit)
        throw std::runtime_error("依赖 " + name + " 缓存提交号不符");
    if (git({ "git", "-C", root.u8string(), "remote", "get-url", "origin" }) != url)
        throw std::runtime_error("依赖 " + name + " 缓存来源不符");
    return normalizedPath(root);
}
/**
 * @brief 递归校验工程依赖并刷新或核对 lepus.lock 锁文件。
 * @param requested 工程根目录或 lepus.toml 所在目录。
 * @param offline 是否禁止联网，仅使用已有本地依赖缓存。
 * @param refresh 为真时重新生成锁文件，为假时校验现有锁文件。
 * @param libraries 在线依赖缓存的存放目录。
 * @param active 当前递归路径集合，用于检测循环依赖。
 * @return 工程锁文件 lepus.lock 的路径。
 */
fs::path lockProject(const fs::path &requested, bool offline, bool refresh,
                     const fs::path &libraries, std::set<fs::path> &active)
{
    auto base = normalizedPath(requested);
    if (active.size() >= 128 || !active.insert(base).second)
        throw std::runtime_error("循环依赖或嵌套过深：" + base.u8string());
    struct Remove
    {
        std::set<fs::path> &active;
        fs::path p;
        /**
         * @brief 离开作用域时从递归路径集合中移除当前工程。
         */
        ~Remove() { active.erase(p); }
    } cleanup{ active, base };
    auto data = manifest(base / "lepus.toml");
    checkVersion(data);
    std::map<std::string, A> records;
    auto dependencies = field(data, "dependencies");
    if (auto table = dependencies.asTable())
        for (auto &entry : table->members())
        {
            auto source = text(entry.value);
            auto root =
                dependencyRoot(base, entry.key, source, offline, refresh, libraries);
            auto child = manifest(root / "lepus.toml");
            if (auto nested = field(child, "dependencies").asTable())
            {
                if (!nested->members().empty())
                    lockProject(root, offline, refresh, libraries, active);
                else if (fs::exists(root / "lepus.lock"))
                    lockProject(root, offline, refresh, libraries, active);
            }
            else if (fs::exists(root / "lepus.lock"))
                lockProject(root, offline, refresh, libraries, active);
            checkVersion(child);
            auto relative = root.lexically_relative(base);
            if (relative.empty())
                relative = root;
            records[entry.key] =
                A{ source, relative.generic_u8string(),
                   text(field(field(child, "package"), "version")),
                   std::string(lepus_package::dependencyFingerprint(root).c_str()) };
        }
    else if (data.find("dependencies"))
        throw std::runtime_error("dependencies 必须是表");
    auto path = base / "lepus.lock";
    if (refresh)
    {
        std::string output = "[lock]\nversion = \"1\"\ncompiler = \"" + toolVersion + "\"\n\n[dependencies]\n";
        for (auto &entry : records)
            output += entry.first + " = " + J(entry.second).dump() + "\n";
        auto temp =
            base / (".lepus-lock-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        try
        {
            write(temp, output);
            replaceFile(temp, path);
        } catch (...)
        {
            std::error_code ec;
            fs::remove(temp, ec);
            throw;
        }
    }
    else
    {
        auto lock = manifest(path);
        bool equal = text(field(field(lock, "lock"), "version")) == "1";
        auto table = field(lock, "dependencies").asTable();
        if (!table || table->members().size() != records.size())
            equal = false;
        else
            for (auto &entry : table->members())
            {
                auto it = records.find(entry.key);
                auto values = entry.value.asArray();
                if (it == records.end() || !values || values->size() != it->second.size())
                {
                    equal = false;
                    break;
                }
                for (size_t i = 0; i < values->size(); ++i)
                    if (!(*values)[i].asString() || text((*values)[i]) != str(it->second[i]))
                        equal = false;
            }
        if (!equal)
            throw std::runtime_error("锁文件与来源或内容不符：" + path.u8string() + "；运行 lepus deps lock");
    }
    return path;
}
/**
 * @brief 判断当前宿主能否完成原生构建，即是否找到 clang 驱动。
 * @param compilerDirectory 编译器所在目录，也是工程工具链的查找起点。
 * @return 显式指定的驱动或可执行文件存在时返回真。
 */
bool clangAvailable(const fs::path &compilerDirectory)
{
    const char *environment = std::getenv("LEPUS_LLVM_CLANG");
    const fs::path wanted = environment && *environment ? fs::path(environment) : fs::path();
#ifdef _WIN32
    const auto executable = [](const fs::path &path) {
        std::error_code error;
        return fs::is_regular_file(path, error);
    };
    const auto named = [&](const fs::path &directory) { return executable(directory / "clang.exe") || executable(directory / "clang"); };
#else
    const auto executable = [](const fs::path &path) {
        std::error_code error;
        auto status = fs::status(path, error);
        return !error && (fs::is_regular_file(status) || fs::is_symlink(status)) && access(path.c_str(), X_OK) == 0;
    };
    const auto named = [&](const fs::path &directory) { return executable(directory / "clang"); };
#endif
    if (!wanted.empty()) return executable(wanted);
    if (const char *path = std::getenv("PATH"))
    {
        std::string directories(path);
        std::size_t begin = 0;
        for (;;)
        {
            const auto end = directories.find(static_cast<char>(fs::path::preferred_separator), begin);
            if (named(fs::path(directories.substr(begin, end == std::string::npos ? std::string::npos : end - begin)))) return true;
            if (end == std::string::npos) break;
            begin = end + 1;
        }
    }
    for (const auto *relative : { "build/dependencies/llvm/toolchain/bin", "llvm/bin", "build/dependencies/llvm/static-sdk/bin" })
        if (named(compilerDirectory / relative))
            return true;
    return false;
}
/**
 * @brief 执行 lepus deps lock/check 子命令，生成或校验依赖锁文件。
 * @param argc 命令行参数数量。
 * @param argv 完整命令行，argv[2] 为 lock 或 check。
 * @param compiler 当前编译器路径，用于读取编译器版本。
 * @return 命令退出码，成功为零。
 */
int deps(int argc, char **argv, const fs::path &compiler)
{
    bool offline = false;
    fs::path base = fs::current_path();
    if (argc < 3)
        throw std::runtime_error(
            "用法：lepus deps lock|check [--project 目录] [--offline]");
    std::string action = argv[2];
    if (action == "--help" || action == "-h")
    {
        std::cout << LEPUS_TEXT(
            "用法：lepus deps lock|check [--project 目录] [--offline]\n");
        return 0;
    }
    if (action != "lock" && action != "check")
        throw std::runtime_error("依赖操作必须是 lock 或 check");
    for (int i = 3; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--offline")
            offline = true;
        else if (arg == "--project" && i + 1 < argc)
            base = fs::u8path(argv[++i]);
        else
            throw std::runtime_error("未知依赖参数：" + arg);
    }
    base = normalizedPath(base);
    if (fs::is_regular_file(base))
        base = base.parent_path();
    while (!fs::exists(base / "lepus.toml"))
    {
        auto next = base.parent_path();
        if (base == next || base.empty())
            throw std::runtime_error("找不到 lepus.toml");
        base = next;
    }
    std::set<fs::path> active;
    auto lock = lockProject(base, offline, action == "lock",
                            compiler.parent_path() / "libraries", active);
    std::cout << (action == "lock" ? "依赖已锁定：" : "依赖校验通过：")
              << lock.u8string() << "\n";
    return 0;
}
/**
 * @brief 执行 lepus test 命令，运行 .lep 测试样例并汇总通过、失败与跳过数量。
 * @param argc 命令行参数数量。
 * @param argv 完整命令行，包含 --json、--list、--filter 等选项。
 * @param compiler 当前编译器路径，用于运行样例。
 * @return 命令退出码，全部通过为零。
 */
int tests(int argc, char **argv, const fs::path &compiler)
{
    bool json = false, list = false;
    double timeout = 120;
    std::string filter, backend = "interpret";
    std::vector<fs::path> paths;
    for (int i = 2; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--json")
            json = true;
        else if (arg == "--list")
            list = true;
        else if (arg == "--filter" && i + 1 < argc)
            filter = argv[++i];
        else if (arg == "--backend" && i + 1 < argc)
            backend = argv[++i];
        else if (arg == "--timeout" && i + 1 < argc)
            timeout = std::stod(argv[++i]);
        else if (arg == "--help" || arg == "-h")
        {
            std::cout << LEPUS_TEXT(
                "用法：lepus test [路径...] [--filter 文本] [--backend "
                "interpret] [--timeout 秒] [--json|--list]\n");
            return 0;
        }
        else if (starts(arg, "--"))
            throw std::runtime_error("未知测试参数：" + arg);
        else
            paths.push_back(fs::u8path(arg));
    }
    if (backend != "interpret")
        throw std::runtime_error("不支持的测试后端");
    if (!std::isfinite(timeout) || timeout <= 0)
        throw std::runtime_error("测试超时必须为正数");
    if (paths.empty())
        paths.push_back("tests");
    std::set<fs::path> files;
    for (auto &path : paths)
    {
        if (fs::is_directory(path))
        {
            for (auto &entry : fs::recursive_directory_iterator(path))
                if (entry.is_regular_file() && entry.path().extension() == ".lep" && (starts(entry.path().filename().u8string(), "test_") || ends(entry.path().filename().u8string(), "_test.lep")))
                    files.insert(normalizedPath(entry.path()));
        }
        else if (path.extension() == ".lep")
            files.insert(normalizedPath(path));
    }
    A results;
    int passed = 0, failed = 0, skipped = 0;
    for (auto &file : files)
    {
        if (!filter.empty() && file.u8string().find(filter) == std::string::npos)
            continue;
        if (list)
        {
            std::cout << file.u8string() << "\n";
            continue;
        }
        auto begin = std::chrono::steady_clock::now();
        std::string status = "passed", message;
        bool missing = false;
        try
        {
            auto sidecar = file;
            sidecar.replace_extension(".test.toml");
            toml::Value config;
            if (fs::exists(sidecar))
                config = manifest(sidecar);
            auto skip = field(config, "skip");
            bool skipTest = skip.asBool().value_or(false) || !text(skip).empty();
            if (skipTest)
            {
                status = "skipped";
                message = text(skip);
            }
            else
            {
                Temporary temp;
                std::vector<std::string> arguments;
                if (auto a = field(config, "args").asArray())
                    for (auto &v : *a)
                    {
                        if (!v.asString())
                            throw std::runtime_error("测试 args 必须为字符串数组");
                        arguments.push_back(text(v));
                    }
                double limit = timeout;
                if (auto p = config.find("timeout"))
                    limit = p->asDouble().value_or(
                        double(p->asInt().value_or(int64_t(timeout))));
                if (!std::isfinite(limit) || limit <= 0)
                    throw std::runtime_error("测试超时必须为正数");
                // 当前版本只有 checked 原生执行路径；宿主没有 clang 时无法运行用例，
                // 改为语义检查并标记跳过，避免把“缺工具链”误报成用例失败。
                if (!clangAvailable(compiler.parent_path()))
                {
                    // 语义检查不运行程序；用例的 --timeout 只约束执行，检查保留至少一分钟上限。
                    const double checkingLimit = std::max(limit, 60.0);
                    std::vector<std::string> command{ compiler.u8string(), "check", file.u8string() };
                    command.insert(command.end(), arguments.begin(), arguments.end());
                    auto result = execute(command, fs::current_path(), "", checkingLimit);
                    if (result.code != 0)
                        throw std::runtime_error("check 退出码 " + std::to_string(result.code) + "：" + result.error);
                    missing = true;
                }
                else
                {
                    int expected = int(field(config, "expected_exit").asInt().value_or(0));
                    std::string first;
                    bool hasFirst = false;
                    for (auto &mode : std::vector<std::string>{ backend })
                    {
                        auto output = temp.path / ("test-" + mode
#ifdef _WIN32
                                                   + ".exe"
#endif
                                      );
                        std::vector<std::string> command;
                        command = { compiler.u8string(), "interpret", file.u8string(), "--out", output.u8string(), "--" };
                        command.insert(command.end(), arguments.begin(), arguments.end());
                        auto result = execute(command, fs::current_path(), "", limit);
                        result.output =
                            std::regex_replace(result.output, std::regex("\r\n"), "\n");
                        if (result.code != expected || result.error.find("timed out") != std::string::npos)
                            throw std::runtime_error(mode + " 退出码 " + std::to_string(result.code) + "：" + result.error);
                        auto expectedFile = file;
                        expectedFile.replace_extension(".expected");
                        if (fs::exists(expectedFile) && result.output != std::regex_replace(read(expectedFile), std::regex("\r\n"), "\n"))
                            throw std::runtime_error(mode + " 输出不符合 " + expectedFile.u8string() + "：" + result.output);
                        if (!result.error.empty())
                            throw std::runtime_error(mode + " 标准错误非空：" + result.error);
                        if (hasFirst && result.output != first)
                            throw std::runtime_error("各执行方式输出不同");
                        first = result.output;
                        hasFirst = true;
                    }
                }
            }
        } catch (const std::exception &e)
        {
            status = "failed";
            message = e.what();
        }
        if (missing && status == "passed")
        {
            status = "skipped";
            message = "宿主没有 clang，未运行程序；已完成语义检查";
        }
        int duration = int(std::chrono::duration_cast<std::chrono::milliseconds>(
                               std::chrono::steady_clock::now() - begin)
                               .count());
        results.push_back(object({ { "file", file.u8string() },
                                   { "status", status },
                                   { "message", message },
                                   { "durationMs", duration } }));
        if (status == "passed")
            ++passed;
        else if (status == "failed")
            ++failed;
        else
            ++skipped;
        if (!json)
            std::cout << "[" << status << "] " << file.u8string()
                      << (message.empty() ? "" : "：" + message) << "\n";
    }
    if (list)
        return 0;
    if (results.empty())
        throw std::runtime_error("没有找到测试文件（test_*.lep 或 *_test.lep）");
    if (json)
        std::cout << object({ { "schemaVersion", 1 },
                              { "tests", results },
                              { "summary", object({ { "passed", passed },
                                                    { "failed", failed },
                                                    { "skipped", skipped } }) } })
                         .dump()
                  << "\n";
    else
        std::cout << "通过 " << passed << "，失败 " << failed << "，跳过 "
                  << skipped << "\n";
    return failed ? 1 : 0;
}

/**
 * @brief 多个提示线程共用的只读标准库声明。
 */
struct LspLibrary
{
    std::vector<Record> standard;
    std::map<std::string, std::vector<std::string>> imports;
    std::set<std::string> types, sourceModules;
    std::mutex sourceMutex;
    std::map<std::string, std::shared_ptr<const LspUnit>> sources;
};
#include "native_lsp_macro_help.hpp"
#include "native_lsp_macro_tokens.hpp"
class Server
{
    fs::path compiler;
    using Document = std::pair<std::string, J>;
    using Documents = std::map<std::string, std::shared_ptr<const Document>>;
    Documents documents;
    std::vector<fs::path> roots;
    std::shared_ptr<LspLibrary> library;
    const std::vector<Record> &standard;
    const std::map<std::string, std::vector<std::string>> &standardImports;
    const std::set<std::string> &baseTypes;
    std::set<std::string> types;
    std::shared_ptr<LspCache> cache;
    std::shared_ptr<LspAnalysisBudget> analysisBudget = std::make_shared<LspAnalysisBudget>();
    bool backgroundAnalysis = false;
    bool ephemeralAnalysis = false;
    std::shared_ptr<std::mutex> outputMutex;
    std::mutex stateMutex;
    std::map<std::string, std::shared_ptr<std::atomic<bool>>> requests, diagnostics;
    std::map<std::string, std::string> requestDocuments;
    /**
     * @brief 每个已登记请求的序列号与所属文档；编辑只取消登记在该文档序号之前的请求。
     */
    std::map<std::string, std::pair<std::string, uint64_t>> requestOrder;
    uint64_t requestSerial = 0;
    std::array<std::unique_ptr<LspQueue>, 6> queues;
    std::shared_ptr<std::atomic<uint64_t>> revision = std::make_shared<std::atomic<uint64_t>>(0);
    uint64_t snapshotRevision = 0;
    std::map<std::string, std::string> sourceSnapshot;
    std::string analysisEntry, analysisGraph;
    std::set<std::string> usedDocuments;
    bool definitionLinks = false;
    bool shutdown = false;
    std::shared_ptr<std::atomic<bool>> requestCancelled;
    /**
     * @brief 初始化语言服务器的缓存与请求调度状态。
     * @param parent 语言服务器父进程的信息。
     * @param snapshot 用于当前请求的一致性文档快照。
     * @param folders 工作区文件夹列表。
     * @param version 捕获文档快照时的全局编辑版本。
     */
    Server(const Server &parent, Documents snapshot, std::vector<fs::path> folders, uint64_t version) : compiler(parent.compiler), documents(std::move(snapshot)), roots(std::move(folders)),
                                                                                                        library(parent.library), standard(library->standard), standardImports(library->imports),
                                                                                                        baseTypes(library->types), types(baseTypes), cache(parent.cache), analysisBudget(parent.analysisBudget), outputMutex(parent.outputMutex), revision(parent.revision), snapshotRevision(version), definitionLinks(parent.definitionLinks) {}
    /**
     * @brief 取得指定 URI 的源码内容，优先使用当前文档快照与请求快照。
     * @param u 文档 URI，支持 lepus-stdlib: 只读标准库 URI。
     * @return 源码文本；缺失时从磁盘缓存读取并记入请求快照。
     */
    std::string source(const std::string &u)
    {
        if (starts(u, "lepus-stdlib:")) return *standardUnit(u)->text;
        auto it = documents.find(u);
        if (it != documents.end()) return it->second->first;
        const auto previous = sourceSnapshot.find(u);
        if (previous != sourceSnapshot.end()) return previous->second;
        const auto body = cache->source(pathOf(u));
        sourceSnapshot.emplace(u, body);
        return body;
    }
    /**
     * @brief 递归收集工程目录及配置声明的搜索路径。
     * @param base 待遍历的目录或工程根目录。
     * @param out 收集到的规范化目录列表。
     * @param visited 已访问目录集合，用于去重与避免循环。
     */
    void paths(const fs::path &base, std::vector<fs::path> &out,
               std::set<fs::path> &visited)
    {
        auto p = normalizedPath(base);
        if (!visited.insert(p).second)
            return;
        out.push_back(p);
        out.push_back(p / "modules");
        try
        {
            auto data = manifest(p / "lepus.toml");
            for (auto key : { "search_paths", "import_paths", "include_paths" })
                if (auto a = field(field(data, "lepus"), key).asArray())
                    for (auto &v : *a)
                        out.push_back(p / fs::u8path(text(v)));
            if (fs::is_regular_file(p / "lepus.lock"))
            {
                auto lock = manifest(p / "lepus.lock");
                if (auto table = field(lock, "dependencies").asTable())
                    for (auto &entry : table->members())
                        if (auto a = entry.value.asArray())
                            if (a->size() > 1)
                                paths(p / fs::u8path(text((*a)[1])), out, visited);
            }
        } catch (const std::exception &)
        {
        }
    }
    /**
     * @brief 从文件所在目录向上查找 lepus.toml，并收集该工程参与语言服务的目录。
     * @param file 工程内任意文件路径。
     * @return 规范化目录列表；未找到工程配置时返回空列表。
     */
    std::vector<fs::path> projectPaths(const fs::path &file)
    {
        std::vector<fs::path> out;
        std::set<fs::path> visited;
        for (auto p = file.parent_path(); !p.empty();)
        {
            if (fs::exists(p / "lepus.toml"))
            {
                paths(p, out, visited);
                break;
            }
            auto next = p.parent_path();
            if (next == p)
                break;
            p = next;
        }
        return out;
    }
    /**
     * @brief 收集指定文档的可见符号与导入依赖，并更新当前可见类型集合。
     * @param u 文档 URI。
     * @param s 文档源码。
     * @return 当前可见的符号声明集合。
     */
    std::vector<Record> collect(const std::string &u, const std::string &s)
    {
        types = baseTypes;
        auto search = projectPaths(pathOf(u));
        std::set<std::string> visited, modules{ "std::core", "std" };
        std::vector<Record> out;
        std::string graph;
        std::function<void(const std::string &, const std::string &)> visit =
            [&](const std::string &current, const std::string &body) {
                if (!visited.insert(current).second)
                    return;
                graph += current + ":" + lspHash(body) + "\n";
                const auto unit = cache->unit(current, body);
                const auto &entries = unit->records;
                for (auto &r : entries)
                {
                    if (r.kind == "struct" || r.kind == "enum" || r.kind == "interface" || r.kind == "opcode" || r.kind == "alias")
                        types.insert(r.name);
                    out.push_back(r);
                }
                auto local = pathOf(current).parent_path();
                std::vector<fs::path> lookup{ local, local / "modules" };
                lookup.insert(lookup.end(), search.begin(), search.end());
                for (auto &module : unit->imports)
                {
                    modules.insert(module);
                    if (standardImports.count(module))
                        continue;
                    auto relative =
                        std::regex_replace(module, std::regex("::"), "/") + ".lep";
                    for (auto &root : lookup)
                    {
                        auto target = uri(root / fs::u8path(relative));
                        try
                        {
                            auto child = source(target);
                            auto declared = directives(child, "module");
                            if ((declared.empty() ? "program" : declared[0]) == module)
                                visit(target, child);
                            break;
                        } catch (const std::exception &)
                        {
                        }
                    }
                }
            };
        visit(u, s);
        cache->dependencies(u, visited);
        usedDocuments = visited;
        const auto active = documents.find(u);
        analysisEntry = active != documents.end() && active->second->first == s ? u : std::string();
        analysisGraph = lspHash(graph);
        std::vector<std::string> pending(modules.begin(), modules.end());
        while (!pending.empty())
        {
            auto name = pending.back();
            pending.pop_back();
            auto found = standardImports.find(name);
            if (found == standardImports.end())
                continue;
            for (auto &child : found->second)
                if (modules.insert(child).second)
                    pending.push_back(child);
        }
        for (auto &r : standard)
            if (modules.count(r.module))
                out.push_back(r);
        return out;
    }
    /**
     * @brief 读取工作区根目录下的 Lepus 源文件及当前打开文档的内容。
     * @return URI 到源码文本的映射。
     */
    std::map<std::string, std::string> workspace()
    {
        std::map<std::string, std::string> sources;
        for (auto &root : roots)
        {
            std::error_code ec;
            fs::recursive_directory_iterator it(
                root, fs::directory_options::skip_permission_denied, ec),
                end;
            for (; it != end; it.increment(ec))
            {
                if (ec)
                {
                    ec.clear();
                    continue;
                }
                if (requestCancelled && requestCancelled->load()) throw std::runtime_error("请求已取消");
                auto name = it->path().filename().u8string();
                if (it->is_directory(ec) && (name == ".git" || name == "build" || name == "node_modules" || name == ".lepus" || name == "tmp" || name == "libraries" || name == "bin"))
                {
                    it.disable_recursion_pending();
                    continue;
                }
                if (it->is_regular_file(ec) && it->path().extension() == ".lep")
                    try
                    {
                        sources[uri(it->path())] = cache->source(it->path());
                    } catch (const std::exception &)
                    {
                    }
            }
        }
        for (auto &d : documents)
            sources[d.first] = d.second->first;
        return sources;
    }
    /**
     * @brief 查询工作区中名称包含指定文本的符号，供工作区符号请求使用。
     * @param query 不区分大小写的符号名过滤文本。
     * @return LSP 文档符号信息数组。
     */
    J symbols(const std::string &query)
    {
        A out;
        auto lower = [](std::string s) {
            for (auto &c : s)
                c = char(std::tolower((unsigned char)c));
            return s;
        };
        for (auto &file : workspace())
            for (auto &r : cache->unit(file.first, file.second)->records)
                if (lower(r.qualified).find(lower(query)) != std::string::npos)
                    out.push_back(
                        object({ { "name", r.qualified },
                                 { "kind", symbolKind(r) },
                                 { "containerName", r.module },
                                 { "location",
                                   object({ { "uri", r.source },
                                            { "range", range(file.second, r.offset,
                                                             r.offset + r.name.size()) } }) } }));
        return out;
    }
    /**
     * @brief 将内部符号类别映射为 LSP DocumentSymbolKind 编号。
     * @param r 符号记录。
     * @return LSP 文档符号类别编号。
     */
    static int symbolKind(const Record &r)
    {
        if (r.kind == "struct" || r.kind == "opcode" || r.kind == "alias")
            return 23;
        if (r.kind == "enum")
            return 10;
        if (r.kind == "interface")
            return 11;
        if (r.kind == "member")
            return 8;
        if (r.kind == "constant")
            return 14;
        if (r.kind == "variant")
            return 22;
        return r.owner.empty() ? 12 : 6;
    }
    /**
     * @brief 将内部符号类别映射为 LSP CompletionItemKind 编号。
     * @param r 符号记录。
     * @return LSP 补全项类别编号。
     */
    static int completionKind(const Record &r)
    {
        if (r.kind == "struct" || r.kind == "opcode" || r.kind == "alias")
            return 22;
        if (r.kind == "enum")
            return 13;
        if (r.kind == "interface")
            return 8;
        if (r.kind == "member")
            return 5;
        if (r.kind == "constant")
            return 21;
        if (r.kind == "variant")
            return 20;
        return 3;
    }
    /**
     * @brief 将说明文本包装为 LSP Markdown 标记内容。
     * @param s Markdown 文本。
     * @return 含 kind 与 value 字段的标记内容对象。
     */
    J markup(const std::string &s)
    {
        return object({ { "kind", "markdown" }, { "value", s } });
    }
    /**
     * @brief 为函数体中尚未完成的输入核对外层宏声明，不发布修复文本。
     * @param u 当前文档 URI。
     * @param text 原始未保存源码。
     * @param cursor 当前编辑位置。
     * @param records 已确认的词法声明。
     * @return 隔离检查的真实报告；位置不在普通函数体时返回空值。
     */
    J generatedDeclarationProbe(const std::string &u, const std::string &text, size_t cursor, const std::vector<Record> &records)
    {
        const auto tokens = lex(text);
        for (const auto &record : records)
        {
            if (record.source != u || record.kind != "function" || !record.owner.empty() || record.offset >= cursor) continue;
            size_t opening = 0;
            while (opening < tokens.size() && tokens[opening].a <= record.offset) ++opening;
            while (opening < tokens.size() && tokens[opening].word != "{" && tokens[opening].word != ";") ++opening;
            if (opening == tokens.size() || tokens[opening].word != "{" || tokens[opening].a >= cursor) continue;
            const auto stop = groupEnd(tokens, opening, "{", "}");
            const bool closed = stop > opening && stop <= tokens.size() && tokens[stop - 1].word == "}";
            const auto end = closed ? tokens[stop - 1].a : text.size();
            if (cursor > end) continue;
            auto candidate = text;
            for (size_t at = tokens[opening].b; at < end; ++at)
                if (candidate[at] != '\n' && candidate[at] != '\r') candidate[at] = ' ';
            if (!closed) candidate += "\n}";
            auto snapshot = documents;
            snapshot[u] = std::make_shared<const Document>(candidate, documents.at(u)->second);
            Server probe(*this, std::move(snapshot), roots, snapshotRevision);
            probe.ephemeralAnalysis = true;
            probe.sourceSnapshot = sourceSnapshot;
            probe.sourceSnapshot.erase(u);
            probe.requestCancelled = requestCancelled;
            return probe.checkReport(u, [] { return false; }, 8);
        }
        return J();
    }
    /**
     * @brief 合并编译器实际登记的宏生成声明，保留调用点来源并过滤非公开名称。
     * @param analysis 当前源码快照的编译器分析结果。
     * @param records 接收已核对声明的符号列表。
     */
    void mergeGeneratedDeclarations(const J &analysis, std::vector<Record> &records)
    {
        for (const auto &entry : array(get(analysis, "generatedDeclarations")))
        {
            const auto file = str(entry, "file");
            const auto name = str(entry, "name");
            if (file.empty() || file.front() == '<' || name.empty() || name.find("__lepus_") != name.npos) continue;
            const auto declarationUri = uri(fs::u8path(file));
            const auto body = source(declarationUri);
            const auto line = integer(get(entry, "line"));
            const auto column = integer(get(entry, "column"));
            if (line < 1 || column < 1) continue;
            size_t offset = 0;
            for (int64_t current = 1; current < line && offset < body.size(); ++current)
            {
                const auto next = body.find('\n', offset);
                offset = next == body.npos ? body.size() : next + 1;
            }
            const auto end = body.find('\n', offset);
            offset = std::min(offset + static_cast<size_t>(column - 1), end == body.npos ? body.size() : end);
            Record record;
            record.name = name;
            record.module = str(entry, "module");
            record.owner = str(entry, "owner");
            record.kind = str(entry, "kind");
            record.type = str(entry, "type");
            record.signature = str(entry, "signature");
            record.source = declarationUri;
            record.offset = offset;
            record.generated = true;
            record.generatedLength = body.compare(offset, name.size(), name) == 0 ? name.size() : 0;
            record.qualified = qualified(record);
            record.parameters = parameters(record.signature);
            record.documentation = "宏生成声明；定位指向实际展开调用。";
            const auto macro = str(entry, "macro");
            if (!macro.empty()) record.documentation += " 来源：" + macro;
            if (record.kind == "struct" || record.kind == "enum" || record.kind == "interface" || record.kind == "opcode")
            { types.insert(record.name); types.insert(record.qualified); }
            if (std::any_of(records.begin(), records.end(), [&](const Record &existing) {
                    return existing.source == record.source && existing.qualified == record.qualified && existing.signature == record.signature;
                })) continue;
            records.push_back(std::move(record));
        }
    }
    /**
     * @brief 将符号记录转换为 LSP Location 数组，标准库符号解析到内嵌源码位置。
     * @param entries 待转换的符号记录列表。
     * @return 位置对象数组；无来源的符号被忽略。
     */
    J locations(const std::vector<Record> &entries)
    {
        A out;
        for (auto &r : entries)
            if (!r.source.empty())
                try
                {
                    if (starts(r.source, "lepus-stdlib:"))
                    {
                        const auto location = standardLocation(r);
                        if (!location.isNull()) out.push_back(location);
                        continue;
                    }
                    auto s = source(r.source);
                    out.push_back(object(
                        { { "uri", r.source },
                          { "range", range(s, r.offset, r.offset + (r.generated ? r.generatedLength : r.name.size())) } }));
                } catch (const std::exception &)
                {
                }
        return out;
    }
    /**
     * @brief 按 Content-Length 帧格式将 JSON-RPC 消息写入标准输出。
     * @param message 待发送的 JSON-RPC 消息。
     */
    void send(const J &message)
    {
        auto data = message.dump();
        std::lock_guard<std::mutex> lock(*outputMutex);
        std::cout << "Content-Length: " << data.size() << "\r\n\r\n"
                  << data;
        std::cout.flush();
    }
    /**
     * @brief 向语言客户端发送无 id 的 JSON-RPC 通知。
     * @param method 通知方法名。
     * @param params 通知参数对象。
     */
    void notify(const std::string &method, J params)
    {
        send(object({ { "jsonrpc", "2.0" },
                      { "method", method },
                      { "params", std::move(params) } }));
    }
    /**
     * @brief 计算文档源码的内容指纹，供分析缓存判断是否需要重新检查。
     * @param file 本地文件路径。
     * @return 源码哈希字符串；读取失败时返回 "missing"。
     */
    std::string fingerprint(const std::string &file)
    {
        const auto target = uri(fs::u8path(file));
        try
        {
            return lspHash(source(target));
        } catch (...) { return "missing"; }
    }
    /**
     * @brief 从最近一次成功报告恢复小改动之前、仍完整的类型提示。
     * @param u 当前文档 URI。
     * @param body 当前源码。
     * @param current 本次分析；完整时直接返回。
     * @return 当前分析，或仅含仍有效的历史类型提示的分析视图。
     */
    J stableTypeHints(const std::string &u, const std::string &body, const J &current)
    {
        const auto complete = get(current, "complete").asBool();
        if (complete && *complete) return current;
        const auto previous = cache->lastGood(u);
        if (!previous.first) return current;
        const auto &old = *previous.first;
        const auto prefix = std::size_t(std::mismatch(old.begin(), old.end(), body.begin(), body.end()).first - old.begin());
        const auto unchanged = old.size() == body.size() && prefix == body.size();
        if (unchanged && current.isNull() && body.find('$') == body.npos) return current;
        std::size_t lines = std::numeric_limits<std::size_t>::max();
        if (!unchanged)
        {
            const auto suffix = std::size_t(std::mismatch(old.rbegin(), old.rend() - prefix, body.rbegin(), body.rend() - prefix).first - old.rbegin());
            const auto oldChange = old.size() - prefix - suffix, newChange = body.size() - prefix - suffix;
            if (oldChange > 256 || newChange > 256 || scopeAt(body, prefix).size() < 2) return current;
            if (old.substr(prefix, oldChange).find_first_of("$#") != old.npos ||
                body.substr(prefix, newChange).find_first_of("$#") != body.npos) return current;
            lines = std::size_t(std::count(body.begin(), body.begin() + prefix, '\n'));
        }
        const auto path = normalizedPath(pathOf(u));
        if (integer(get(*previous.second, "language"), -1) != int(lepus_i18n::language())) return current;
        const auto &dependencies = get(*previous.second, "dependencies");
        if (!dependencies.asObject()) return current;
        for (const auto &dependency : dependencies.asObject()->members())
        {
            const std::string name(dependency.key);
            if (fs::u8path(name) != path && fingerprint(name) != str(dependency.value)) return current;
        }
        const auto &analysis = get(get(*previous.second, "report"), "analysis");
        const auto beforeChange = [&](const char *key) {
            A facts;
            for (const auto &fact : array(get(analysis, key)))
            {
                const auto file = str(fact, "file");
                const auto line = integer(get(fact, "line"));
                if (line > 0 && std::size_t(line) <= lines && !file.empty() && file.front() != '<' && normalizedPath(fs::u8path(file)) == path)
                    facts.push_back(fact);
            }
            return facts;
        };
        return object({ { "complete", true }, { "typeHints", beforeChange("typeHints") },
                        { "generatedDeclarations", beforeChange("generatedDeclarations") } });
    }
    /**
     * @brief 调用编译器生成前端检查报告，并合并同一入口的缓存报告与类型提示。
     * @param u 待检查文档的 URI。
     * @param cancelled 请求取消检查回调。
     * @param timeout 本次检查的超时秒数。
     * @return 检查结果 JSON；取消或请求失效时返回空值。
     */
    J checkReport(const std::string &u, const std::function<bool()> &cancelled, double timeout = 30)
    {
        const auto &body = documents.at(u)->first;
        if (!ephemeralAnalysis && analysisEntry != u) collect(u, body);
        const std::shared_ptr<const std::string> textSnapshot(documents.at(u), &body);
        const auto interrupted = [&] { return cancelled() || (requestCancelled && requestCancelled->load()) || revision->load() != snapshotRevision; };
        const auto serial = cache->reportLock(u);
        std::unique_lock<std::timed_mutex> single(*serial, std::defer_lock);
        bool waited = false;
        while (!single.try_lock_for(std::chrono::milliseconds(20)))
        {
            waited = true;
            if (interrupted()) return J();
        }
        if (waited) ++cache->mergedChecks;
        if (interrupted()) return J();
        const auto file = pathOf(u);
        const auto input = lspHash(body);
        const auto language = int(lepus_i18n::language());
        const auto saved = cache->path("diagnostics", u + "\n" + analysisGraph + "\n" + std::to_string(language));
        if (!ephemeralAnalysis && cache->persistent)
        {
            const auto validReport = [&](const J &entry) {
                if (integer(get(entry, "schema")) != 5 || integer(get(entry, "language"), -1) != language ||
                    str(entry, "input") != input || str(entry, "graph") != analysisGraph ||
                    !get(entry, "dependencies").asObject() || !get(entry, "report").find("diagnostics")) return false;
                for (const auto &dependency : get(entry, "dependencies").asObject()->members())
                    if (fingerprint(std::string(dependency.key)) != str(dependency.value)) return false;
                return true;
            };
            try
            {
                if (const auto memory = cache->report(u); memory && validReport(*memory))
                {
                    ++cache->diagnosticHits;
                    ++cache->memoryReportHits;
                    cache->touch(saved);
                    return get(*memory, "report");
                }
                const auto entry = parse(read(saved));
                if (validReport(entry))
                {
                    ++cache->diagnosticHits;
                    cache->rememberReport(u, entry, textSnapshot);
                    cache->touch(saved);
                    return get(entry, "report");
                }
            } catch (...) {}
        }
        if (interrupted()) return J();
        std::map<std::string, std::string> configurations;
        for (auto parent = file.parent_path(); !parent.empty();)
        {
            for (const auto name : { "lepus.toml", "lepus.lock" })
            {
                const auto config = (parent / name).u8string();
                configurations[config] = fingerprint(config);
            }
            const auto next = parent.parent_path();
            if (next == parent) break;
            parent = next;
        }
        Temporary temporary;
        json::Object overlays;
        for (const auto &document : documents)
        {
            const auto path = pathOf(document.first);
            if (!path.empty()) overlays[normalizedPath(path).u8string()] = document.second->first;
        }
        for (const auto &source : sourceSnapshot)
        {
            const auto path = pathOf(source.first);
            if (!path.empty() && path.extension() == ".lep") overlays[normalizedPath(path).u8string()] = source.second;
        }
        write(temporary.path / "overlays.json", J(std::move(overlays)).dump());
        auto slot = analysisBudget->acquire(!backgroundAnalysis, interrupted);
        if (!slot) return J();
        ++cache->checks;
        std::vector<std::string> command{ compiler.u8string(), "--check", "--diagnostics=json", "--warning-profile=editor", "--source-stdin",
                                          "--source-overlays", (temporary.path / "overlays.json").u8string(),
                                          "--analysis-deps", (temporary.path / "dependencies.json").u8string(),
                                          "--analysis-types", (temporary.path / "types.json").u8string(), file.u8string() };
        if (!ephemeralAnalysis && cache->persistent) command.insert(command.end(), { "--incremental", "--cache-dir", (cache->directory / "preprocess").u8string() });
        const auto result = execute(command, file.parent_path(), body, timeout, interrupted);
        slot.reset();
        if (result.cancelled || interrupted()) return J();
        if (result.error == "timed out") throw std::runtime_error("语义检查超时");
        if (result.output.empty()) throw std::runtime_error("编译器未返回语义检查报告");
        auto report = parse(result.output);
        try
        {
            const auto analysis = parse(read(temporary.path / "types.json"));
            if (auto *fields = report.asObject()) (*fields)["analysis"] = analysis;
        } catch (...) {}
        try
        {
            if (ephemeralAnalysis) return report;
            const auto dependencies = parse(read(temporary.path / "dependencies.json"));
            cache->parallelModules += integer(get(dependencies, "parallelModules"));
            if (get(dependencies, "complete").asBool() && *get(dependencies, "complete").asBool())
            {
                json::Object hashes;
                std::set<std::string> dependencyUris;
                for (const auto &dependency : array(get(dependencies, "dependencies")))
                {
                    const auto name = str(dependency);
                    if (!name.empty() && name.front() != '<')
                    {
                        hashes[normalizedPath(fs::u8path(name)).u8string()] = fingerprint(name);
                        dependencyUris.insert(uri(fs::u8path(name)));
                    }
                }
                for (const auto &config : configurations)
                {
                    hashes[config.first] = config.second;
                    dependencyUris.insert(uri(fs::u8path(config.first)));
                }
                cache->dependencies(u, dependencyUris);
                if (interrupted()) return J();
                const auto entry = object({ { "schema", 5 }, { "language", language }, { "input", input }, { "graph", analysisGraph }, { "dependencies", J(std::move(hashes)) }, { "report", report } });
                cache->rememberReport(u, entry, textSnapshot);
                cache->save(saved, entry);
            }
        } catch (...) {}
        return report;
    }
    /**
     * @brief 对文档执行检查并把诊断按行发布给语言客户端。
     * @param u 待检查文档的 URI。
     * @param cancelled 请求取消检查回调。
     * @return 检查结果 JSON；取消时返回空值。
     */
    J diagnose(const std::string &u, const std::function<bool()> &cancelled)
    {
        const auto &document = *documents.at(u);
        const auto unit = cache->unit(u, document.first);
        LspIndexScope index(*unit);
        A diagnostics;
        try
        {
            auto report = checkReport(u, cancelled);
            if (cancelled()) return J();
            for (auto &entry : array(get(report, "diagnostics")))
            {
                auto &span = get(entry, "span");
                int line = std::max(0, integer(get(span, "line")) - 1),
                    column = std::max(0, integer(get(span, "column")) - 1),
                    end = std::max(column + 1, integer(get(span, "endColumn")) - 1);
                size_t start = offsetAt(document.first,
                                        object({ { "line", line }, { "character", 0 } }));
                auto a = position(document.first, std::min(document.first.size(),
                                                           start + size_t(column))),
                     b = position(document.first,
                                  std::min(document.first.size(), start + size_t(end)));
                auto filename = str(span, "file"), message = str(entry, "message");
                if (str(entry, "code") == "LEP1205")
                {
                    static const std::regex nameAtEnd("[:：][ \\t]*([A-Za-z_][A-Za-z0-9_]*)[ \\t]*$");
                    std::smatch name;
                    if (std::regex_search(message, name, nameAtEnd))
                    {
                        auto stop = document.first.find('\n', start);
                        if (stop == document.first.npos) stop = document.first.size();
                        for (const auto &token : unit->tokens)
                            if (token.a >= start && token.a < stop && token.word == name[1].str())
                            {
                                a = position(document.first, token.a);
                                b = position(document.first, token.b);
                                break;
                            }
                    }
                }
                if (!filename.empty() && filename != "<stdin>" && filename != "<标准输入>" && normalizedPath(fs::u8path(filename)) != normalizedPath(pathOf(u)))
                {
                    a = object({ { "line", 0 }, { "character", 0 } });
                    b = object({ { "line", 0 }, { "character", 1 } });
                    message += "\n" + filename + ":" + std::to_string(line + 1);
                }
                diagnostics.push_back(
                    object({ { "range", object({ { "start", a }, { "end", b } }) },
                             { "severity", str(entry, "severity") == "warning" ? 2 : 1 },
                             { "source", "lepus" },
                             { "code", get(entry, "code") },
                             { "message", message },
                             { "data", object({ { "fixes", get(entry, "fixes") } }) } }));
            }
        } catch (const std::exception &e)
        {
            diagnostics.push_back(
                object({ { "range", range(document.first, 0,
                                          std::min<size_t>(1, document.first.size())) },
                         { "severity", 1 },
                         { "source", "lepus" },
                         { "message", std::string("编译器检查失败：") + e.what() } }));
        }
        // 命名风格只产生编辑器警告，和编译器错误独立，不改变程序是否可编译。
        for (auto &diagnostic : diagnostics) diagnostic = ownershipInformation(document.first, u, std::move(diagnostic));
        return object({ { "uri", u },
                        { "version", document.second },
                        { "diagnostics", diagnostics } });
    }
    /**
     * @brief 为文档生成语义着色词法项。
     * @param s 当前源码文本。
     * @return 以相对 UTF-16 位置编码的语义标记。
     */
    J semantic(const std::string &s)
    {
        const auto unit = activeUnit ? std::shared_ptr<const LspUnit>() : cache->unit("semantic", s);
        const auto &raw = activeUnit ? activeUnit->raw : unit->raw;
        const auto &t = activeUnit ? activeUnit->tokens : unit->tokens;
        std::map<size_t, std::pair<int, int>> classes;
        // `$!FLAG` 的着色身份与名称无关：同名变量、类型、形参和卫生局部都不得改写它。
        std::set<size_t> buildFlags;
        std::set<std::string> generic;
        std::set<std::string> known = types;
        known.insert(primitives.begin(), primitives.end());
        // 区间按半开 [a, b) 保存，颜色必须落在词法项起点，不能看「偏移是否落在词内」。
        for (size_t i = 0; i < t.size(); ++i)
        {
            if (!identifier(t[i].word) && !buildFlag(t[i].word)) continue;
            if (t[i].word == "struct" || t[i].word == "enum" || t[i].word == "interface" || t[i].word == "opcode" || t[i].word == "type")
            {
                if (i + 1 == t.size()) continue;
                size_t name = i + 1;
                if (t[i].word == "type" && name + 1 < t.size() && t[name].word == "alias" && identifier(t[name + 1].word))
                    ++name;
                if (!identifier(t[name].word)) continue;
                known.insert(t[name].word);
                classes[t[name].a] = { 1, 1 };
                if (name + 1 < t.size() && t[name + 1].word == "<")
                {
                    auto end = groupEnd(t, name + 1, "<", ">");
                    for (size_t g = name + 2; g + 1 < end; ++g)
                        if (identifier(t[g].word) && (t[g - 1].word == "<" || t[g - 1].word == ","))
                        {
                            generic.insert(t[g].word);
                            classes[t[g].a] = { 2, 1 };
                        }
                }
            }
            if (i + 1 < t.size() && t[i + 1].word == "<" && identifier(t[i].word))
            {
                auto end = groupEnd(t, i + 1, "<", ">");
                // `fn` 前缀的具名函数没有前置类型，也要把名字后的类型参数当作声明着色。
                if (end < t.size() && t[end].word == "(" && i && !buildFlag(t[i - 1].word) &&
                    (known.count(t[i - 1].word) || t[i - 1].word == ")" ||
                     t[i - 1].word == ">" || t[i - 1].word == "fn"))
                {
                    for (size_t g = i + 2; g + 1 < end; ++g)
                        if (identifier(t[g].word) && (t[g - 1].word == "<" || t[g - 1].word == ","))
                        {
                            generic.insert(t[g].word);
                            classes[t[g].a] = { 2, 1 };
                        }
                }
            }
        }
        known.insert(generic.begin(), generic.end());
        // 先记下构建标志自身的起点，随后遍历原始词法项时直接命中标志身份。
        for (const auto &token : t)
            if (buildFlag(token.word)) buildFlags.insert(token.a);
        auto vars = bindings(s, known);
        std::map<std::string, std::vector<const Binding *>> names;
        for (const auto &binding : vars) names[binding.name].push_back(&binding);
        for (auto &b : vars)
            classes[b.offset] = { b.kind == "function" ? 6 : b.kind == "parameter" ? 3 :
                                                                                     4,
                                  1 };
        A data;
        int lastLine = 0, lastCol = 0;
        // 原始 token 按字节位置递增；一次推进 UTF-16 游标，避免长行反复扫描行首。
        size_t positionByte = 0;
        int positionLine = 0, positionColumn = 0;
        const auto advancePosition = [&](size_t target) {
            while (positionByte < target)
            {
                if (s[positionByte] == '\n')
                {
                    ++positionLine;
                    positionColumn = 0;
                    ++positionByte;
                }
                else
                {
                    const auto width = charWidth(s, positionByte);
                    if (positionByte + width > target) break;
                    positionColumn += width == 4 ? 2 : 1;
                    positionByte += width;
                }
            }
        };
        const auto macroTokens = lspMacroTokens(s, t);
        size_t coveredUntil = 0;
        size_t index = 0;
        for (auto &token : raw)
        {
            if (token.a < coveredUntil) continue;
            int kind = 11, mod = 0;
            size_t tokenEnd = token.b;
            auto word = token.word;
            while (index < t.size() && t[index].a < token.a) ++index;
            auto prev = index ? t[index - 1].word : "",
                 next = index + 1 < t.size() ? t[index + 1].word : "";
            const auto macro = macroTokens.find(token.a);
            if (buildFlags.count(token.a))
            {
                // `$!FLAG` 与 `$system`、`$cpu` 同为编译期常量，着色成只读字面量；
                // 它优先于同名的宏形参、循环变量和卫生局部，保证标志身份不被遮蔽。
                kind = 4;
                mod = 2;
            }
            else if (macro != macroTokens.end() && token.kind != 8 && token.kind != 9)
            {
                kind = macro->second.kind;
                mod = macro->second.modifiers;
                tokenEnd = macro->second.end;
                coveredUntil = tokenEnd;
            }
            else if (token.kind)
                kind = token.kind;
            else if (classes.count(token.a))
            {
                kind = classes[token.a].first;
                mod = classes[token.a].second;
            }
            else if (primitives.count(word))
                kind = 1;
            // `alias` 只是 `type alias` 的上下文关键字：它仍是普通标识符，可以当变量名、
            // 参数名或函数名，所以只有紧跟 `type` 时着色成关键字，其余位置保持变量类别。
            else if (word == "alias" && prev == "type")
                kind = 7;
            else if (keywords.count(word) && (word != "copy" || prev == "fn" ||
                     (prev == "]" && (next == "[" || next == "(")) || (prev == ")" && next == "{")))
                kind = 7;
            else if (identifier(word))
            {
                const Binding *best = nullptr;
                auto scope = scopeAt(s, token.a);
                for (const auto *item : names[word])
                {
                    const auto &b = *item;
                    if (b.name == word && visible(b, scope, token.a) && (!best || b.scope.size() > best->scope.size() || (b.scope.size() == best->scope.size() && b.offset > best->offset)))
                        best = &b;
                }
                if (prev == ".")
                    kind = next == "(" ? 6 : 5;
                else if (best && prev != "::")
                    kind = best->kind == "function" ? 6 : best->kind == "parameter" ? 3 :
                                                                                      4;
                else if (generic.count(word))
                    kind = 2;
                else if (known.count(word))
                    kind = 1;
                else if (next == "::" || prev == "module" || prev == "import")
                    kind = 0;
                else if (next == "(")
                    kind = 6;
                else
                    kind = 4;
            }
            size_t start = token.a;
            while (start < tokenEnd)
            {
                auto end = s.find('\n', start);
                if (end == s.npos || end > tokenEnd)
                    end = tokenEnd;
                auto stop = end;
                if (stop > start && s[stop - 1] == '\r')
                    --stop;
                if (stop > start)
                {
                    advancePosition(start);
                    const int line = positionLine, col = positionColumn;
                    advancePosition(stop);
                    const int length = positionColumn - col;
                    data.emplace_back(line - lastLine);
                    data.emplace_back(line == lastLine ? col - lastCol : col);
                    data.emplace_back(length);
                    data.emplace_back(kind);
                    data.emplace_back(mod);
                    lastLine = line;
                    lastCol = col;
                }
                start = end + 1;
            }
        }
        return object({ { "data", data } });
    }
    /**
     * @brief 从编译器报告生成宏展开预览及偏移映射。
     * @param u 待处理文档的 URI。
     * @param s 当前源码文本。
     * @param params 含 mode（one 或 all）及可选调用位置的参数。
     * @return 包含展开文本、映射与诊断的结果对象。
     */
    J preview(const std::string &u, const std::string &s, const J &params)
    {
        const auto requested = str(params, "mode");
        const auto mode = requested.empty() ? std::string("all") : requested;
        if (mode != "one" && mode != "all")
            return object({ { "text", "" }, { "format", "json" }, { "diagnostics", A{ J("macro mode must be one or all") } }, { "mappings", A{} } });
        auto report = checkReport(u, [] { return false; }, 120);
        const auto &analysis = get(report, "analysis");
        A expansions, diagnostics, mappings;
        for (const auto &entry : array(get(analysis, "macros")))
        {
            const auto file = str(entry, "file");
            if (!file.empty() && file.front() != '<' && normalizedPath(fs::u8path(file)) == normalizedPath(pathOf(u)))
            {
                auto selected = entry;
                if (mode == "all" && get(entry, "expandedTree").asObject()) selected["tree"] = get(entry, "expandedTree");
                if (auto fields = selected.asObject()) fields->erase("expandedTree");
                expansions.push_back(std::move(selected));
            }
        }
        if (get(params, "position").asObject())
        {
            const auto &position = get(params, "position");
            const int line = integer(get(position, "line"), -1) + 1;
            const auto cursor = offsetAt(s, position);
            const auto newline = cursor ? s.rfind('\n', cursor - 1) : std::string::npos;
            const int column = static_cast<int>(cursor - (newline == std::string::npos ? 0 : newline + 1)) + 1;
            int best = -1;
            for (const auto &entry : expansions)
                if (integer(get(entry, "line")) == line && integer(get(entry, "column")) <= column)
                    best = std::max(best, integer(get(entry, "column")));
            A selected;
            for (const auto &entry : expansions)
                if (integer(get(entry, "line")) == line && integer(get(entry, "column")) == best) selected.push_back(entry);
            expansions = std::move(selected);
        }
        for (const auto &entry : array(get(report, "diagnostics")))
            if (str(entry, "severity") == "error") diagnostics.push_back(str(entry, "message"));
        std::string text = "{\n  \"format\": \"hygienic-ast\",\n  \"mode\": " + J(mode).dump() + ",\n  \"expansions\": [";
        int expandedLine = 3;
        bool firstExpansion = true;
        for (const auto &entry : expansions)
        {
            if (!firstExpansion) text += ',';
            firstExpansion = false;
            text += '\n';
            ++expandedLine;
            mappings.push_back(object({ { "expandedLine", expandedLine }, { "uri", u }, { "sourceLine", std::max(0, integer(get(entry, "line")) - 1) } }));
            const auto body = entry.dump(2);
            text += "    ";
            for (const auto ch : body)
            {
                text += ch;
                if (ch == '\n')
                {
                    ++expandedLine;
                    text += "    ";
                }
            }
        }
        text += "\n  ]\n}";
        return object({ { "text", text }, { "format", "json" }, { "diagnostics", diagnostics }, { "mappings", mappings } });
    }
#include "native_lsp_features.hpp"
#include "native_lsp_folding.hpp"
#include "native_lsp_integration.hpp"
#include "native_lsp_actions.hpp"
    /**
     * @brief 查询光标下别名的声明目标、编译展开或暂定源码预览。
     * @param u 当前文档 URI。
     * @param source 当前文档的源码快照。
     * @param cursor 光标的 UTF-8 字节位置。
     * @param records 已收集的可见声明。
     * @return 带源码范围的原拼写及展开类型，未成功解析时为空。
     */
    J aliasPreview(const std::string &u, const std::string &source, std::size_t cursor, const std::vector<Record> &records)
    {
        const auto tokens = lex(source);
        std::size_t begin = 0, end = 0;
        const Record *selected = nullptr;
        bool declaration = false;
        const auto module = documentModule(source);
        const auto imports = directives(source, "import");
        for (std::size_t i = 0; i < tokens.size() && tokens[i].a <= cursor; ++i)
        {
            const auto &token = tokens[i];
            if (!identifier(token.word) || (i && tokens[i - 1].word == ".")) continue;
            const bool isDeclaration = i >= 2 && tokens[i - 1].word == "alias" && tokens[i - 2].word == "type";
            auto start = i;
            while (start >= 2 && tokens[start - 1].word == "::" && identifier(tokens[start - 2].word)) start -= 2;
            std::string name;
            for (auto j = start; j <= i; ++j) name += tokens[j].word;
            const Record *candidate = nullptr;
            int priority = 0;
            bool ambiguous = false;
            for (const auto &record : records)
            {
                if (record.name != token.word || !record.owner.empty()) continue;
                if (record.kind != "alias" && record.kind != "struct" && record.kind != "enum"
                    && record.kind != "interface" && record.kind != "opcode") continue;
                const int rank = start != i ? (record.qualified == name ? 3 : 0)
                    : record.module == module ? 3
                    : std::find(imports.begin(), imports.end(), record.module) != imports.end() ? 2
                    : record.module == "std::core" ? 1 : 0;
                if (!rank || rank < priority || (isDeclaration && (record.source != u || record.offset != token.a))) continue;
                if (rank == priority && candidate)
                {
                    if (candidate->qualified != record.qualified) ambiguous = true;
                    continue;
                }
                candidate = &record;
                priority = rank;
                ambiguous = false;
            }
            if (!candidate || ambiguous || candidate->kind != "alias") continue;
            auto stop = token.b;
            auto open = source.find_first_not_of(" \t\r\n", stop);
            if (open != source.npos && source[open] == '<')
            {
                Memory::Vector<Memory::String> arguments;
                if (!lepus_syntax::groupArguments(source.c_str(), open, arguments, stop)) continue;
            }
            if (cursor > stop) continue;
            begin = tokens[start].a;
            end = stop;
            selected = candidate;
            declaration = isDeclaration;
        }
        if (!selected) return J();
        const auto spelling = source.substr(begin, end - begin);
        auto key = spelling;
        key.erase(std::remove_if(key.begin(), key.end(), [](unsigned char ch) { return std::isspace(ch); }), key.end());
        if (!declaration)
        {
            const auto report = checkReport(u, [] { return false; });
            const auto &analysis = get(report, "analysis");
            for (const auto &item : array(get(analysis, "typeAliases")))
                if ((str(item, "module") == module || (module == "program" && str(item, "module").empty())) && str(item, "spelling") == key)
                    return object({ { "spelling", spelling }, { "type", str(item, "type") }, { "range", range(source, begin, end) }, { "mode", "resolved" } });
            const auto complete = get(analysis, "complete").asBool();
            if (complete && *complete) return J();
        }
        const auto target = aliasReceiverType(*selected, spelling, declaration);
        if (target.empty()) return J();
        return object({ { "spelling", spelling }, { "type", target }, { "range", range(source, begin, end) },
                        { "mode", declaration ? "declaration" : "provisional" } });
    }

    /**
     * @brief 分派并处理单个 LSP 请求，返回对应的 JSON-RPC 结果。
     * @param method LSP 方法名。
     * @param params 请求参数对象。
     * @return 方法处理结果；不支持的方法返回空值。
     */
    J request(const std::string &method, const J &params)
    {
        if (method == "initialize")
        {
            definitionLinks = get(get(get(get(params, "capabilities"), "textDocument"), "definition"),
                                  "linkSupport").asBool().value_or(false);
            roots.clear();
            for (auto &folder : array(get(params, "workspaceFolders")))
                roots.push_back(pathOf(str(folder, "uri")));
            if (roots.empty() && !str(params, "rootUri").empty())
                roots.push_back(pathOf(str(params, "rootUri")));
            A legend;
            for (auto n : { "namespace", "type", "typeParameter", "parameter",
                            "variable", "property", "function", "keyword", "comment",
                            "string", "number", "operator" })
                legend.emplace_back(n);
            return object(
                { { "capabilities",
                    object(
                        { { "positionEncoding", "utf-16" },
                          { "textDocumentSync", 2 },
                          { "hoverProvider", true },
                          { "completionProvider",
                            object({ { "triggerCharacters", A{ ":", ".", "$", "%" } } }) },
                          { "definitionProvider", true },
                          { "codeActionProvider", object({ { "codeActionKinds", A{ J("quickfix") } }, { "resolveProvider", false } }) },
                          { "referencesProvider", true },
                          { "renameProvider", object({ { "prepareProvider", true } }) },
                          { "inlayHintProvider", true },
                          { "documentSymbolProvider", true },
                          { "foldingRangeProvider", true },
                          { "workspaceSymbolProvider", true },
                          { "documentFormattingProvider", true },
                          { "signatureHelpProvider",
                            object({ { "triggerCharacters", A{ "(", ",", "[", "<", "{" } },
                                     { "retriggerCharacters", A{ "," } } }) },
                          { "semanticTokensProvider",
                            object({ { "legend", object({ { "tokenTypes", legend },
                                                          { "tokenModifiers",
                                                            A{ "declaration", "readonly" } } }) },
                                     { "full", true } }) },
                          { "experimental",
                            object({ { "macroExpansionProvider", true }, { "typeAliasExpansionProvider", true } }) } }) },
                  { "serverInfo", object({ { "name", "Lepus" }, { "version", lepus_package::compilerVersion } }) } });
        }
        if (method == "shutdown")
        {
            shutdown = true;
            return J();
        }
        if (method == "lepus/standardSource")
        {
            const auto target = str(params, "uri");
            return object({ { "uri", target }, { "text", standardText(target) }, { "languageId", "lepus" }, { "readonly", true } });
        }
        if (method == "lepus/projectInfo") return projectInfo(params);
        if (method == "lepus/projectEdit") return projectEdit(params);
        if (method == "workspace/symbol")
            return symbols(str(params, "query"));
        if (method == "lepus/lspStats")
        {
            auto result = cache->stats();
            const auto budget = analysisBudget->state();
            (*result.asObject())["analysisActive"] = int64_t(budget.active);
            (*result.asObject())["analysisPeak"] = int64_t(budget.peak);
            (*result.asObject())["analysisWaiting"] = int64_t(budget.interactive);
            return result;
        }
        auto u = str(get(params, "textDocument"), "uri");
        auto d = documents.find(u);
        if (d == documents.end())
            return J();
        const auto unit = cache->unit(u, d->second->first);
        const auto &s = *unit->text;
        LspIndexScope index(*unit);
        size_t cursor = offsetAt(s, get(params, "position"));
        if (method == "textDocument/foldingRange") return foldingRanges(s);
        auto records = collect(u, s);
        if (method == "lepus/expandTypeAlias") return aliasPreview(u, s, cursor, records);
        J compilerReport;
        if (s.find('$') != s.npos && (method == "textDocument/hover" || method == "textDocument/completion" ||
                                     method == "textDocument/signatureHelp" || method == "textDocument/definition" ||
                                     method == "textDocument/documentSymbol" || method == "textDocument/references" ||
                                     method == "textDocument/prepareRename" || method == "textDocument/rename"))
        {
            try
            {
                compilerReport = checkReport(u, [] { return false; });
                mergeGeneratedDeclarations(get(compilerReport, "analysis"), records);
                if (get(compilerReport, "analysis").isNull() && !inMacroTemplate(s, cursor))
                    mergeGeneratedDeclarations(get(generatedDeclarationProbe(u, s, cursor, records), "analysis"), records);
            } catch (const std::exception &)
            {
                // 不完整源码仍使用已经确认的词法声明，不从宏模板猜测类型。
            }
        }
        if (method == "textDocument/semanticTokens/full")
            return semantic(s);
        auto vars = bindings(s, types);
        CompilerTypeScope compilerTypes;
        if (method == "textDocument/hover" || method == "textDocument/completion" || method == "textDocument/signatureHelp")
        {
            try
            {
                const auto analysis = stableTypeHints(u, s, get(compilerReport, "analysis"));
                mergeGeneratedDeclarations(analysis, records);
                const auto complete = get(analysis, "complete").asBool();
                if (complete && *complete)
                    for (const auto &binding : vars)
                    {
                        if (!starts(binding.type, "let")) continue;
                        const auto declaration = position(s, binding.offset);
                        long long distance = std::numeric_limits<long long>::max();
                        for (const auto &hint : array(get(analysis, "typeHints")))
                        {
                            if (str(hint, "name") != binding.name || integer(get(hint, "line")) != integer(get(declaration, "line")) + 1) continue;
                            const auto file = str(hint, "file");
                            if (file.empty() || file.front() == '<' || normalizedPath(fs::u8path(file)) != normalizedPath(pathOf(u))) continue;
                            const auto current = std::llabs(static_cast<long long>(integer(get(hint, "column"))) - integer(get(position(s, binding.end), "character")) - 1);
                            if (current < distance && !str(hint, "type").empty())
                            {
                                distance = current;
                                compilerTypes.values[binding.offset] = str(hint, "type");
                            }
                        }
                    }
            } catch (const std::exception &)
            {
                // 未完成缓冲区可能还没有有效的编译分析报告，继续使用词法类型和宏签名。
            }
        }
        if (method == "textDocument/references" || method == "textDocument/prepareRename" || method == "textDocument/rename")
            return refactor(method, params, u, s, records, cursor);
        if (method == "textDocument/codeAction") return codeActions(u, s, params, records);
        if (method == "textDocument/inlayHint")
        {
            const auto report = checkReport(u, [] { return false; });
            return inlayHints(s, records, get(params, "range"), stableTypeHints(u, s, get(report, "analysis")), u);
        }
        if (method == "lepus/expandMacro")
            return preview(u, s, params);
        if (method == "textDocument/formatting")
        {
            auto output = format(s);
            return output == s ? J(A{}) : J(A{ object({ { "range", range(s, 0, s.size()) }, { "newText", output } }) });
        }
        if (method == "textDocument/documentSymbol")
        {
            A out;
            std::set<size_t> seen;
            for (auto &r : records)
            {
                if (r.source != u) continue;
                seen.insert(r.offset);
                out.push_back(
                    object({ { "name", r.name },
                             { "kind", symbolKind(r) },
                             { "range", range(s, r.offset, r.offset + (r.generated ? r.generatedLength : r.name.size())) },
                             { "selectionRange",
                               range(s, r.offset, r.offset + (r.generated ? r.generatedLength : r.name.size())) } }));
            }
            for (auto &b : vars)
                if (!seen.count(b.offset))
                    out.push_back(
                        object({ { "name", b.name },
                                 { "kind", b.kind == "function" ? 12 : 13 },
                                 { "range", range(s, b.offset, b.end) },
                                 { "selectionRange", range(s, b.offset, b.end) } }));
            return out;
        }
        if (method == "textDocument/signatureHelp")
        {
            auto macro = lspMacroSignature(s, cursor, records, get(params, "context"));
            if (!macro.isNull()) return macro;
            auto t = lex(s.substr(0, cursor));
            struct Call
            {
                std::string word;
                size_t at;
                int active;
            };
            std::vector<Call> stack;
            for (size_t i = 0; i < t.size(); ++i)
            {
                auto w = t[i].word;
                bool angle = false;
                if (w == "<" && i && identifier(t[i - 1].word))
                {
                    auto end = groupEnd(t, i, "<", ">");
                    angle = end < t.size() && (t[end].word == "(" || t[end].word == "::" || t[end].word == ">");
                }
                if (w == "(" || w == "[" || w == "{" || angle)
                    stack.push_back({ w, t[i].a, 0 });
                else if (w == ")" || w == "]" || w == "}" || (w == ">" && !stack.empty() && stack.back().word == "<"))
                {
                    if (!stack.empty())
                        stack.pop_back();
                }
                else if (w == "," && !stack.empty())
                    ++stack.back().active;
            }
            for (auto it = stack.rbegin(); it != stack.rend(); ++it)
                if (it->word == "(")
                {
                    for (size_t at = 2; at < t.size(); ++at)
                        if (t[at].a == it->at && t[at - 2].word == "fn" && (t[at - 1].word == "move" || t[at - 1].word == "copy" || t[at - 1].word == "const" || t[at - 1].word == "mut")) return J();
                    auto name = expression(s, it->at);
                    if (name.empty())
                        continue;
                    auto entries = matching(records, name, s, cursor, types);
                    ReceiverTypes resolver(records, s, types);
                    Memory::Vector<Memory::String> entered;
                    size_t parsedEnd = it->at;
                    const auto prefix = s.substr(0, cursor);
                    if (lepus_syntax::groupArguments(prefix.c_str(), it->at, entered, parsedEnd, true))
                        entries = resolver.signatureCandidates(entries, entered, cursor, false);
                    A signatures;
                    const auto callable = lspFunctionShape(ReceiverTypes(records, s, types).infer(name, cursor));
                    if (callable.valid && entries.empty())
                    {
                        A params;
                        for (const auto &argument : callable.arguments) params.push_back(object({ { "label", argument } }));
                        signatures.push_back(object({ { "label", lspFunctionText(callable) }, { "parameters", params } }));
                    }
                    int active = 0;
                    bool chosen = false;
                    for (auto &r : entries)
                        if (r.kind == "function" || r.kind == "macro")
                        {
                            if (!chosen && int(r.parameters.size()) > it->active)
                            {
                                active = int(signatures.size());
                                chosen = true;
                            }
                            signatures.push_back(
                                object({ { "label", r.signature },
                                         { "documentation", markup(r.documentation) },
                                         { "parameters", r.parameters } }));
                        }
                    if (signatures.empty())
                        return J();
                    const auto &previous = get(get(params, "context"), "activeSignatureHelp");
                    const auto &previousSignatures = array(get(previous, "signatures"));
                    const auto selected = integer(get(previous, "activeSignature"));
                    if (selected >= 0 && static_cast<size_t>(selected) < previousSignatures.size())
                    {
                        auto label = str(previousSignatures[static_cast<size_t>(selected)], "label");
                        const auto counter = label.find("] ");
                        if (counter != label.npos) label.erase(0, counter + 2);
                        for (size_t index = 0; index < signatures.size(); ++index)
                            if (str(signatures[index], "label") == label) active = static_cast<int>(index);
                    }
                    for (size_t index = 0; index < signatures.size(); ++index)
                    {
                        auto &item = signatures[index];
                        const auto label = str(item, "label");
                        (*item.asObject())["label"] = std::string(LEPUS_TEXT("函数")) + " [" + std::to_string(index + 1) + "/" + std::to_string(signatures.size()) + "] " + label;
                        const auto count = array(get(item, "parameters")).size();
                        (*item.asObject())["activeParameter"] = count ? std::min(it->active, static_cast<int>(count - 1)) : 0;
                    }
                    return object({ { "signatures", signatures },
                                    { "activeSignature", active },
                                    { "activeParameter", get(signatures[static_cast<size_t>(active)], "activeParameter") } });
                }
            return J();
        }
        if (method == "textDocument/completion")
        {
            for (const auto &token : unit->raw)
                if (token.a < cursor && cursor <= token.b && (token.kind == 8 || token.kind == 9) && (cursor < token.b || starts(token.word, "//") || (starts(token.word, "/*") && !ends(token.word, "*/")) || (token.kind == 9 && token.word.back() != token.word.front())))
                    return A{};
            auto name = expression(s, cursor);
            const bool macroCompletion = starts(name, "$") || (cursor > 0 && s[cursor - 1] == '$');
            auto separator = name.rfind("::"), dot = name.rfind('.');
            bool member = dot != name.npos, qualifiedName = separator != name.npos;
            std::string receiver;
            if (member)
                receiver = name.substr(0, dot);
            else if (qualifiedName)
                receiver = name.substr(0, separator);
            if (macroCompletion && starts(receiver, "$")) receiver.erase(0, 1);
            std::set<std::string> modules;
            for (auto &m : standardImports)
                modules.insert(m.first);
            auto workspaceSymbols = symbols("");
            for (auto &symbol : array(workspaceSymbols))
                if (!str(symbol, "containerName").empty())
                    modules.insert(str(symbol, "containerName"));
            std::string aliasTarget;
            if (qualifiedName && !member)
            {
                aliasTarget = ReceiverTypes(records, s, types).aliasOwner(receiver);
                if (!aliasTarget.empty()) receiver = aliasTarget;
                std::string selected;
                for (const auto &m : modules)
                    if ((receiver == m || starts(receiver, m + "::")) && m.size() > selected.size())
                        selected = m;
                if (!selected.empty() && aliasTarget.empty())
                    records = collect(u, "import " + selected + ";\n" + s);
            }
            A out;
            auto addImport = [&](J &item, const std::string &module) {
                auto imported = directives(s, "import");
                if (module.empty() || module == "std::core" || module == "std" || std::find(imported.begin(), imported.end(), module) != imported.end())
                    return;
                auto t = lex(s);
                size_t insertion = 0;
                if (!t.empty() && t[0].word == "module")
                    for (auto &token : t)
                        if (token.word == ";")
                        {
                            insertion = token.b;
                            break;
                        }
                (*item.asObject())["additionalTextEdits"] = A{
                    object({ { "range", range(s, insertion, insertion) },
                             { "newText", (insertion ? "\n" : "") + std::string("import ") + module + ";\n" } })
                };
            };
            if (!member && !qualifiedName && !macroCompletion)
            {
                auto scope = scopeAt(s, cursor);
                std::map<std::string, Binding> names;
                for (auto &b : vars)
                    if (visible(b, scope, cursor))
                        names[b.name] = b;
                ReceiverTypes resolver(records, s, types);
                for (auto &entry : names)
                    if (entry.second.kind != "function")
                    {
                        const auto type = resolver.displayType(entry.second, cursor);
                        out.push_back(object({ { "label", entry.first }, { "kind", 6 }, { "detail", type + " " + entry.first } }));
                    }
                for (auto &word : keywords)
                    out.push_back(object({ { "label", word }, { "kind", 14 } }));
                /* 编译期注解补全：输入 @ 前缀时给出编译器保留注解。 */
                bool annotationCompletion = false;
                std::string annotationTyped;
                if (starts(name, "@"))
                {
                    annotationCompletion = true;
                    annotationTyped = name.substr(1);
                }
                else if (cursor > 0 && s[cursor - 1] == '@')
                {
                    annotationCompletion = true;
                    annotationTyped.clear();
                }
                else if (!name.empty() && identifier(name) && cursor > name.size() && s[cursor - name.size() - 1] == '@')
                {
                    annotationCompletion = true;
                    annotationTyped = name;
                }
                if (annotationCompletion)
                    for (const auto &item : compileAnnotations)
                    {
                        if (!starts(item.name, annotationTyped)) continue;
                        out.push_back(object({ { "label", std::string("@") + item.name },
                                               { "insertText", (starts(name, "@") ? "" : std::string("@")) + item.name },
                                               { "filterText", std::string("@") + item.name },
                                               { "kind", 14 },
                                               { "detail", item.detail },
                                               { "documentation", markup(item.documentation) } }));
                    }
            }
            if (member)
                records = matching(records, receiver + ".", s, cursor, types);
            // 同一模块的重载共享短名称；跨模块同名或可见局部遮蔽时保留限定名。
            std::map<std::string, std::set<std::string>> completionNames;
            const auto completionScope = scopeAt(s, cursor);
            for (const auto &record : records)
                if (record.owner.empty())
                    completionNames[record.name].insert(record.qualified);
            auto shortCompletion = [&](const Record &record) {
                auto owners = completionNames[record.name];
                if (record.module != "std::core") owners.erase("std::core::" + record.name);
                if (owners.size() != 1)
                    return false;
                for (const auto &binding : vars)
                    if (binding.name == record.name && visible(binding, completionScope, cursor) && !(record.source == u && (binding.offset == record.offset || (record.kind == "function" && binding.kind == "function" && binding.scope.size() == 1))))
                        return false;
                return true;
            };
            std::set<std::string> ownerTypes;
            if (macroCompletion && !member && (!qualifiedName || receiver == "std::core"))
            {
                for (const auto *builtin : { "fields", "variants", "methods", "interfaces" })
                {
                    const std::string plain = builtin;
                    out.push_back(object({ { "label", "$" + plain },
                                           { "insertText", (starts(name, "$") ? "" : "$") + plain },
                                           { "filterText", plain },
                                           { "kind", 3 },
                                           { "detail", "$" + plain + "<T>()" },
                                           { "documentation", markup("具体类型的编译期只读元数据；仅接受一个显式类型实参") } }));
                }
            }
            std::set<std::pair<std::string, std::string>> standardMacros;
            for (auto &r : records)
            {
                if (macroCompletion && r.kind != "macro") continue;
                const bool standardMacro = r.kind == "macro" && starts(r.module, "std::");
                if (standardMacro && starts(r.name, "__")) continue;
                if (!member && qualifiedName)
                {
                    auto prefix =
                        r.qualified.substr(0, r.qualified.size() - r.name.size() - 2);
                    if (prefix != receiver && !(receiver.find("::") == receiver.npos && ends(prefix, "::" + receiver)))
                        continue;
                }
                else if (!member && !r.owner.empty())
                    continue;
                // 同一标准宏可能同时来自公开索引与已载入的模块。
                if (standardMacro && !standardMacros.emplace(r.qualified, r.signature).second) continue;
                // 宏在源码里写成 `$名字`：跨模块同名时和普通标识符一样用限定名，
                // 唯一时用短名，其余使用模块限定名。
                const bool dollarMacro = r.kind == "macro" && (starts(r.signature, "$macro") || starts(r.signature, "$replace"));
                const bool shorthand = member || qualifiedName || r.source == u || shortCompletion(r) || (r.kind == "macro" && !dollarMacro);
                const auto plain = shorthand ? r.name : r.qualified;
                auto label = dollarMacro ? "$" + plain : plain;
                const auto insertion = dollarMacro ? (starts(name, "$") ? "" : "$") + plain : plain;
                J item = object({ { "label", label },
                                  { "insertText", insertion },
                                  { "kind", completionKind(r) },
                                  { "detail", r.signature },
                                  { "documentation", markup(r.documentation) } });
                if (dollarMacro) (*item.asObject())["filterText"] = plain;
                if (qualifiedName && aliasTarget.empty())
                    addImport(item, r.module);
                out.push_back(item);
            }
            if (qualifiedName && !macroCompletion)
                for (auto &r : standard)
                    if (r.module == receiver && !r.owner.empty())
                        ownerTypes.insert(r.owner.substr(0, r.owner.find("::")));
            for (auto &name : ownerTypes)
            {
                if (std::any_of(records.begin(), records.end(), [&](const Record &entry) {
                        return entry.name == name && entry.owner.empty() && (entry.kind == "struct" || entry.kind == "enum" || entry.kind == "interface");
                    })) continue;
                auto item = object({ { "label", name },
                                     { "insertText", name },
                                     { "kind", 7 },
                                     { "detail", "类型 " + receiver + "::" + name } });
                addImport(item, receiver);
                out.push_back(item);
            }
            auto t = lex(s.substr(0, cursor));
            bool importContext = false;
            std::string prefix;
            for (size_t i = t.size(); i > 0; --i)
            {
                if (t[i - 1].word == ";" || t[i - 1].word == "{" || t[i - 1].word == "}")
                    break;
                if (t[i - 1].word == "import")
                {
                    importContext = true;
                    for (size_t j = i; j < t.size(); ++j)
                        prefix += t[j].word;
                    break;
                }
            }
            if (importContext)
                out.clear();
            else if (qualifiedName)
                prefix = receiver + "::";
            if (!member && (!macroCompletion || qualifiedName))
            {
                auto split = prefix.rfind("::");
                auto base = split == prefix.npos ? "" : prefix.substr(0, split + 2);
                std::set<std::string> choices;
                std::set<std::string> macroModules;
                if (macroCompletion)
                    for (const auto &record : records)
                        if (record.kind == "macro") macroModules.insert(record.module);
                for (const auto &m : macroCompletion ? macroModules : modules)
                    if (starts(m, prefix) && m.size() > base.size())
                        choices.insert(m.substr(
                            base.size(), m.find("::", base.size()) == m.npos ? m.size() - base.size() : m.find("::", base.size()) - base.size()));
                for (auto &choice : choices)
                {
                    if (importContext && base == "std::" && choice == "core") continue;
                    out.push_back(object({ { "label", choice },
                                           { "insertText", choice },
                                           { "kind", 9 },
                                           { "detail", "模块 " + base + choice } }));
                }
            }
            return out;
        }
        const auto &tokens = unit->tokens;
        if (method == "textDocument/hover")
            for (size_t at = 1; at < tokens.size(); ++at)
            {
                const auto &token = tokens[at];
                if (token.a <= cursor && cursor <= token.b && tokens[at - 1].word == "fn" && (token.word == "move" || token.word == "copy" || token.word == "const" || token.word == "mut"))
                {
                    const auto message = token.word == "move"  ? LEPUS_TEXT("按值捕获并转移外部变量所有权；创建闭包后，被移出的源变量不能继续读取。") :
                                         token.word == "copy"  ? LEPUS_TEXT("按值捕获外部变量的副本；原变量仍可继续使用。") :
                                         token.word == "const" ? LEPUS_TEXT("按只读借用捕获外部变量；借用来源必须在闭包使用期间保持有效。") :
                                                                 LEPUS_TEXT("按可写借用捕获外部变量；闭包读写当前值，借用来源必须保持有效。");
                    return object({ { "contents", markup("```lepus\n" + tokens[at - 1].word + " " + token.word + "(...) { ... }\n```\n\n" + message) },
                                    { "range", range(s, token.a, token.b) } });
                }
            }
        if (method == "textDocument/hover" || method == "textDocument/definition")
            for (const auto &part : tokens)
                if (part.word == "?" && part.a <= cursor && cursor <= part.b)
                {
                    ReceiverTypes resolver(records, s, types);
                    auto value = expression(s, part.a);
                    auto sourceType = resolver.infer(value, part.a);
                    auto propagation = resolver.propagationTypes(sourceType);
                    if (propagation.first.empty()) return J();
                    std::string description = "成功类型：`" + propagation.first + "`\n\n来源类型：`" + sourceType + "`\n\n传播载荷：`" + propagation.second + "`";
                    const Binding *function = nullptr;
                    for (auto &b : vars)
                        if (b.kind == "function" && b.offset < cursor && (!function || b.offset > function->offset)) function = &b;
                    bool hasMove = sourceType.find("std::core::Result<") == 0 || sourceType.find("std::core::Option<") == 0;
                    for (auto &r : records)
                        if (r.qualified == sourceType.substr(0, sourceType.find('<')) && r.signature.find("TryMove") != std::string::npos) hasMove = true;
                    bool moving = hasMove && !value.empty() && value.back() == ')';
                    description += "\n\n拆分入口：`" + sourceType + "::" + (moving ? "intoBranch()" : "branch()") + "`；传播模式：" + (moving ? "移动" : "读取");
                    if (method == "textDocument/definition")
                    {
                        auto definitions = resolver.members(sourceType, moving ? "intoBranch" : "branch");
                        if (function)
                        {
                            auto receivers = resolver.members(function->type, "fromResidual", true);
                            definitions.insert(definitions.end(), receivers.begin(), receivers.end());
                        }
                        return locations(definitions);
                    }
                    if (function) description += "\n\n接收入口：`" + function->type + "::fromResidual(" + propagation.second + ")`";
                    if (function) description += "\n\n退出范围：当前函数 `" + function->name + "`；目标返回类型：`" + function->type + "`";
                    return object({ { "contents", markup(description) }, { "range", range(s, part.a, part.b) } });
                }
        // 词法项按半开区间 [a, b) 保存。光标通常落在词内；光标恰好停在词尾时（编辑器
        // 常见的位置）仍属于紧邻的那个词，但词首优先，避免相邻两个词都被命中。
        const auto named = [](const Token &t) {
            return identifier(t.word) || (starts(t.word, "$") && identifier(t.word.substr(1))) || buildFlag(t.word);
        };
        auto token = std::find_if(tokens.begin(), tokens.end(), [&](const Token &t) { return t.a <= cursor && cursor < t.b && named(t); });
        if (token == tokens.end())
            token = std::find_if(tokens.begin(), tokens.end(), [&](const Token &t) { return cursor && t.b == cursor && named(t); });
        if (token == tokens.end())
            return J();
        if (buildFlag(token->word))
        {
            // `$!FLAG` 不求值同名宏或变量，悬停直接说明它是布尔构建标志。
            const std::string description = "```lepus\n" + token->word + " bool\n```\n\n" +
                LEPUS_TEXT("布尔构建标志：由 `-B 名称` 或工程清单 `build.build_option` 定义，定义过为 true、否则为 false。名称只查找标志、不是同名变量，也不支持点或连字符。");
            return object({ { "contents", markup(description) }, { "range", range(s, token->a, token->b) } });
        }
        auto name = expression(s, token->b);
        auto entries = matching(records, name, s, cursor, types);
        auto scope = scopeAt(s, cursor);
        const Binding *binding = nullptr;
        for (auto &b : vars)
            if (b.name == token->word && (b.offset == token->a || visible(b, scope, cursor)) && (!binding || b.scope.size() > binding->scope.size() || (b.scope.size() == binding->scope.size() && b.offset > binding->offset)))
                binding = &b;
        size_t callStart = token->b;
        while (callStart < s.size() && std::isspace(static_cast<unsigned char>(s[callStart]))) ++callStart;
        if (callStart < s.size() && s[callStart] == '<')
        {
            Memory::Vector<Memory::String> arguments;
            size_t end = callStart;
            if (lepus_syntax::groupArguments(s.c_str(), callStart, arguments, end)) callStart = end;
            while (callStart < s.size() && std::isspace(static_cast<unsigned char>(s[callStart]))) ++callStart;
        }
        const bool callSite = callStart < s.size() && s[callStart] == '(';
        std::string macroCounter;
        if (starts(name, "$") && method == "textDocument/hover" && callStart < s.size() && lepus_syntax::groupClose(s[callStart]))
        {
            size_t end = callStart, next = callStart;
            for (;;)
            {
                Memory::Vector<Memory::String> arguments;
                if (!lepus_syntax::groupArguments(s.c_str(), next, arguments, end, true)) break;
                next = end;
                while (next < s.size() && std::isspace(static_cast<unsigned char>(s[next]))) ++next;
                if (next >= s.size() || !lepus_syntax::groupClose(s[next])) break;
            }
            if (end > callStart)
            {
                const auto help = lspMacroSignature(s, end - 1, records);
                const auto &signatures = array(get(help, "signatures"));
                if (!signatures.empty())
                {
                    auto label = str(signatures.front(), "label");
                    const auto counter = label.find("] ");
                    if (counter != label.npos)
                    {
                        macroCounter = label.substr(0, counter + 1) + "\n\n";
                        label.erase(0, counter + 2);
                    }
                    const auto selected = std::find_if(entries.begin(), entries.end(), [&](const Record &record) {
                        return record.kind == "macro" && record.signature == label;
                    });
                    if (selected != entries.end()) entries = { *selected };
                }
            }
        }
        if (callSite && !starts(name, "$") && method == "textDocument/hover")
        {
            Memory::Vector<Memory::String> arguments;
            size_t end = callStart;
            bool closed = false;
            if (lepus_syntax::groupArguments(s.c_str(), callStart, arguments, end, true, &closed))
            {
                const auto selected = ReceiverTypes(records, s, types).signatureCandidates(entries, arguments, token->a, closed);
                if (!selected.empty()) entries = selected;
            }
        }
        const auto identity = resolveSymbol(u, s, records, std::min(cursor, token->b - 1));
        if (identity.valid() && !((callSite || !macroCounter.empty()) && method == "textDocument/hover"))
            entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const Record &entry) { return entry.source != identity.source || entry.offset != identity.offset; }), entries.end());
        if (name.find("::") == name.npos && name.find('.') == name.npos && binding && binding->kind != "function")
            entries.clear();
        if (method == "textDocument/definition")
        {
            auto locationsFound = locations(entries);
            if (array(locationsFound).empty() && binding)
            {
                auto location = object({ { "uri", u }, { "range", range(s, binding->offset, binding->end) } });
                if (!definitionLinks) return location;
                locationsFound = A{location};
            }
            if (array(locationsFound).empty()) return J();
            if (!definitionLinks) return locationsFound;
            A links;
            for (const auto &location : array(locationsFound))
                links.emplace_back(object({ { "originSelectionRange", range(s, token->a, token->b) },
                    { "targetUri", str(location, "uri") }, { "targetRange", get(location, "range") },
                    { "targetSelectionRange", get(location, "range") } }));
            return links;
        }
        if (method == "textDocument/hover")
        {
            if (token->word == "let")
                for (auto &b : vars)
                    if (b.offset >= token->b && std::all_of(tokens.begin(), tokens.end(), [&](const Token &part) { return part.a < token->b || part.a >= b.offset || part.word == "const" || part.word == "mut" || part.word == "&"; }))
                    {
                        binding = &b;
                        break;
                    }
            std::string overloadCounter;
            if (!entries.empty() && (entries.front().kind == "function" || entries.front().kind == "macro"))
            {
                overloadCounter = !macroCounter.empty() ? macroCounter : std::string(entries.front().kind == "macro" ? LEPUS_TEXT("宏") : LEPUS_TEXT("函数")) + " [1/" + std::to_string(entries.size()) + "]\n\n";
                entries.resize(1);
            }
            std::string content;
            for (auto &r : entries)
            {
                if (!content.empty())
                    content += "\n\n---\n\n";
                content += "```lepus\n" + r.signature + "\n```\n\n" + r.documentation;
            }
            if (std::any_of(entries.begin(), entries.end(), [](const Record &entry) { return entry.kind == "alias"; }))
            {
                const auto expansion = aliasPreview(u, s, cursor, records);
                if (!expansion.isNull())
                {
                    const auto mode = str(expansion, "mode");
                    const std::string title = mode == "declaration" ? "别名声明目标" :
                                              mode == "provisional" ? "别名展开预览（待编译确认）" : "类型别名展开";
                    content += "\n\n" + title + "\n\n```lepus\n" + str(expansion, "type") + "\n```";
                }
            }
            if (content.empty() && binding)
            {
                const auto type = ReceiverTypes(records, s, types).displayType(*binding, std::max(cursor, binding->end));
                content = "```lepus\n" + type + " " + binding->name + "\n```";
                if (starts(binding->type, "let"))
                {
                    content += "\n\n" + lspTypeDescription(type);
                    content += binding->context ? "\n\n推断来源：函数初始化、赋值或调用上下文的参数类型。" : !binding->iterable.empty() ? "\n\n推断来源：遍历对象的元素类型。" :
                                                                                                                      "\n\n推断来源：变量初始化表达式。";
                }
            }
            if (content.empty())
                return J();
            return object({ { "contents", markup(overloadCounter + content) },
                            { "range", range(s, token->a, token->b) } });
        }
        throw std::runtime_error("不支持的 LSP 请求：" + method);
    }

    /**
     * @brief 估计排队快照持有的源码预算，共享文档按保守上界计入。
     * @param snapshot 捕获的文档集合。
     * @return 源码、URI 和映射节点的估计字节数。
     */
    static size_t snapshotBytes(const Documents &snapshot)
    {
        size_t total = 0;
        for (const auto &entry : snapshot)
        {
            const auto bytes = entry.first.size() + entry.second->first.size() + sizeof(Document) + 128;
            if (bytes > std::numeric_limits<size_t>::max() - total) return std::numeric_limits<size_t>::max();
            total += bytes;
        }
        return total;
    }
    /**
     * @brief 编辑或关闭文档时取消**编辑前**发出的旧请求，及时释放其排队快照。
     * @param u 文档 URI。
     * @param since 该文档在编辑后的请求序列号；只取消比它更早的请求，编辑后新发起的请求照常处理。
     */
    void cancelDocumentRequests(const std::string &u, uint64_t since)
    {
        std::vector<std::shared_ptr<std::atomic<bool>>> flags;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            for (const auto &entry : requestOrder)
                if (entry.second.first == u && entry.second.second < since)
                {
                    const auto found = requests.find(entry.first);
                    if (found != requests.end())
                    {
                        found->second->store(true);
                        flags.push_back(found->second);
                    }
                }
        }
        for (const auto &flag : flags)
            for (auto &queue : queues)
                if (queue) queue->cancel(flag);
    }
    /**
     * @brief 为文档安排延迟诊断任务。
     * @param u 待处理文档的 URI。
     * @param delay 延迟启动诊断的等待时长。
     */
    void scheduleDiagnostics(const std::string &u, int delay = 250)
    {
        Documents snapshot;
        std::vector<fs::path> folders;
        auto cancelled = std::make_shared<std::atomic<bool>>(false);
        std::shared_ptr<const Document> document;
        uint64_t version;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            const auto found = documents.find(u);
            if (found == documents.end()) return;
            if (diagnostics.count(u)) diagnostics[u]->store(true);
            diagnostics[u] = cancelled;
            snapshot = documents;
            folders = roots;
            document = found->second;
            version = revision->load();
        }
        const auto bytes = snapshotBytes(snapshot);
        queues[5]->post(u, [this, u, cancelled, document, version, snapshot = std::move(snapshot), folders = std::move(folders)] {
      if (cancelled->load()) return;
      try {
        Server view(*this, snapshot, folders, version);
        view.backgroundAnalysis = true;
        const auto result = view.diagnose(u, [cancelled] { return cancelled->load(); });
        bool retry = false;
        {
          std::lock_guard<std::mutex> lock(stateMutex);
          const auto found = documents.find(u);
          if (!cancelled->load() && found != documents.end() && found->second == document) {
            retry = revision->load() != version;
            if (!retry && !result.isNull()) notify("textDocument/publishDiagnostics", result);
          }
        }
        if (retry) scheduleDiagnostics(u);
      } catch (const std::exception &e) {
        if (!cancelled->load()) notify("window/logMessage",object({{"type",1},{"message",e.what()}}));
      } }, cancelled, delay, bytes);
    }
    /**
     * @brief 接收 JSON-RPC 消息并登记取消标记，再分派到对应请求队列。
     * @param message 完整的 JSON-RPC 请求或通知消息。
     */
    void dispatch(const J &message)
    {
        const auto method = str(message, "method"), u = str(get(get(message, "params"), "textDocument"), "uri");
        const auto id = get(message, "id");
        const auto key = id.dump();
        auto cancelled = std::make_shared<std::atomic<bool>>(false);
        Documents snapshot;
        std::vector<fs::path> folders;
        uint64_t version;
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            requests[key] = cancelled;
            requestDocuments[key] = u;
            // 每个请求按登记顺序取序号，编辑只取消序号更小的旧请求。
            requestOrder[key] = { u, ++requestSerial };
            snapshot = documents;
            folders = roots;
            version = revision->load();
        }
        const size_t lane = method == "workspace/symbol" ? 3 : (method == "lepus/expandMacro" || method == "lepus/expandTypeAlias")          ? 4 :
                                                           (method == "textDocument/completion" || method == "textDocument/signatureHelp") ? 0 :
                                                           (method == "textDocument/hover" || method == "textDocument/definition")         ? 1 :
                                                                                                                                             2;
        const auto bytes = snapshotBytes(snapshot);
        queues[lane]->post("", [this, message, id, key, u, cancelled, version, snapshot = std::move(snapshot), folders = std::move(folders)] {
      J response;
      bool earlyCancelled = false;
      try {
        if (cancelled->load()) throw std::runtime_error("请求已取消");
        Server view(*this, snapshot, folders, version);
        view.requestCancelled=cancelled;
        const auto result = view.request(str(message,"method"),get(message,"params"));
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            if (str(message, "method") != "lepus/standardSource")
            {
                if (str(message, "method") == "lepus/expandMacro" || str(message, "method") == "lepus/expandTypeAlias" || str(message, "method") == "textDocument/inlayHint" || str(message, "method") == "textDocument/codeAction")
                {
                    if (revision->load() != version) cancelled->store(true);
                }
                if (u.empty() || str(message, "method") == "textDocument/rename" || str(message, "method") == "textDocument/references")
                {
                    if (revision->load() != version) cancelled->store(true);
                }
                else
                {
                    const auto current = documents.find(u);
                    const auto previous = snapshot.find(u);
                    if (current == documents.end() || previous == snapshot.end() || current->second != previous->second)
                    {
                        cancelled->store(true);
                    }
                }
            }
        }
        response = object({{"jsonrpc","2.0"},{"id",id},{"result",result}});
      } catch (const std::exception &e) {
        earlyCancelled = cancelled->load();
        response = object({{"jsonrpc","2.0"},{"id",id},{"error",object({{"code",-32602},{"message",e.what()}})}});
      }
      // 调度器替换或取消排队项时也会先置位标记再调用收尾；已经算出的结果照常回送，
      // 只有标记前的早期查询明确失败时才改报取消，避免把有效响应换成 -32800。
      if (earlyCancelled && cancelled->load()) {
        ++cache->cancelled;
        response = object({{"jsonrpc","2.0"},{"id",id},{"error",object({{"code",-32800},{"message","请求已取消或文档已更新"}})}});
      }
      send(response);
      std::lock_guard<std::mutex> lock(stateMutex); requests.erase(key); requestDocuments.erase(key); requestOrder.erase(key); }, cancelled, 0, bytes);
    }
    /**
     * @brief 结束会话并收尾异步工作。
     *
     * 客户端关闭输入后仍可能有请求正在计算；直接停止队列会把它们的取消标记置位，
     * 已经算完或即将算完的结果就被改报成取消。这里先让诊断排队任务退出，再给正在
     * 运行的提示请求留出完成时间，最后才停止队列并丢弃仍未开始的请求。
     */
    void finish()
    {
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            for (auto &entry : diagnostics) entry.second->store(true);
        }
        // 提示通道先排空：已提交的请求按顺序算完并回送结果，不再中途取消。
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        for (size_t i = 0; i < 6; ++i)
            if (queues[i]) queues[i]->drainUntil(deadline);
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            // 超时仍未完成的请求才标记取消，保证进程能结束。
            for (auto &entry : requests) entry.second->store(true);
        }
        for (size_t i = 0; i < 6; ++i)
            if (queues[i]) queues[i]->stop();
    }

public:
    /**
     * @brief 创建原生服务并加载内嵌标准库声明。
     * @param path 编译器路径。
     */
    explicit Server(fs::path path) : compiler(std::move(path)), library(std::make_shared<LspLibrary>()),
                                     standard(library->standard), standardImports(library->imports), baseTypes(library->types),
                                     cache(std::make_shared<LspCache>(compiler)), outputMutex(std::make_shared<std::mutex>())
    {
        auto data = parse(lepus_development_tool("tools/lepus_stdlib_api.json"));
        // `__` 前缀是编译器/宿主协议：标准库里带这个前缀的函数与类型不进补全。
        // 工程内同名符号属于用户自己的命名空间，不受此限。
        for (auto &v : array(get(data, "types")))
            if (!starts(str(v), "__")) library->types.insert(str(v));
        for (const auto *entry = lepus_module::embedded::table(); entry->name; ++entry) library->sourceModules.insert(entry->name);
        A entries = array(get(data, "functions"));
        for (const auto &symbol : array(get(data, "symbols"))) entries.push_back(symbol);
        for (auto &r : entries)
        {
            if (starts(str(r, "name"), "__") || starts(str(r, "owner"), "__")) continue;
            Record entry;
            entry.module = str(r, "module");
            entry.name = tail(str(r, "name"));
            entry.owner = str(r, "owner");
            if (!str(r, "kind").empty()) entry.kind = str(r, "kind");
            entry.type = str(r, "type");
            entry.qualified = entry.module + "::" + str(r, "name");
            entry.signature = str(r, "signature");
            entry.documentation =
                str(r, "documentation") + "\n\n" + doc(str(r, "comment"));
            entry.parameters = array(get(r, "parameters"));
            if (library->sourceModules.count(entry.module))
            {
                entry.source = standardUri(entry.module);
                entry.offset = size_t(std::max(1, integer(get(r, "line"))));
            }
            library->standard.push_back(entry);
        }
        if (auto modules = get(data, "modules").asObject())
            for (auto &m : modules->members())
            {
                auto &out = library->imports[m.key];
                for (auto &v : array(m.value))
                    out.push_back(str(v));
            }
        for (const auto &module : library->sourceModules)
        {
            Memory::String source;
            if (!lepus_module::embedded::find(module.c_str(), &source)) continue;
            const bool macros = module == "std::macro";
            if (!macros && source.find("enum ") == Memory::String::npos) continue;
            if (macros) library->imports.try_emplace(module);
            const std::string body(source.data(), source.size());
            for (auto &entry : scan(standardUri(module), body))
            {
                if (entry.kind != "variant" && !(macros && entry.kind == "macro")) continue;
                entry.offset = static_cast<std::size_t>(std::count(body.begin(), body.begin() + entry.offset, '\n')) + 1;
                library->standard.push_back(std::move(entry));
            }
        }
        types = baseTypes;
    }
    /**
     * @brief 处理 stdio JSON-RPC 请求。
     * @return 正常关闭为零，协议错误为一。
     */
    int run()
    {
        for (auto &queue : queues) queue = std::make_unique<LspQueue>();
        LspCacheJanitor janitor(*cache);
        std::string line;
        while (true)
        {
            size_t length = 0;
            bool found = false;
            while (std::getline(std::cin, line))
            {
                if (line == "\r" || line.empty())
                    break;
                auto colon = line.find(':');
                if (colon == line.npos)
                    continue;
                auto key = line.substr(0, colon);
                std::transform(key.begin(), key.end(), key.begin(),
                               [](unsigned char c) { return char(std::tolower(c)); });
                if (key == "content-length")
                {
                    auto value = trim(line.substr(colon + 1));
                    if (value.empty() || value.find_first_not_of("0123456789") != value.npos)
                        return 1;
                    length = std::stoull(value);
                    found = true;
                }
            }
            if (!found)
            {
                finish();
                return shutdown ? 0 : 1;
            }
            if (length > 16 * 1024 * 1024)
                return 1;
            std::string payload(length, '\0');
            std::cin.read(payload.data(), std::streamsize(length));
            if (size_t(std::cin.gcount()) != length)
                return 1;
            J message;
            try
            {
                message = parse(payload);
            } catch (const std::exception &)
            {
                send(object({ { "jsonrpc", "2.0" },
                              { "id", J() },
                              { "error", object({ { "code", -32700 },
                                                  { "message", "Parse error" } }) } }));
                continue;
            }
            auto method = str(message, "method");
            auto &params = get(message, "params");
            if (method == "exit")
            {
                finish();
                return shutdown ? 0 : 1;
            }
            if (message.find("id"))
            {
                if (method != "initialize" && method != "shutdown" && method != "lepus/lspStats")
                {
                    dispatch(message);
                    continue;
                }
                if (method == "shutdown") finish();
                try
                {
                    send(object({ { "jsonrpc", "2.0" },
                                  { "id", get(message, "id") },
                                  { "result", request(method, params) } }));
                } catch (const std::exception &e)
                {
                    send(object(
                        { { "jsonrpc", "2.0" },
                          { "id", get(message, "id") },
                          { "error", object({ { "code", -32602 }, { "message", e.what() } }) } }));
                }
                continue;
            }
            try
            {
                if (method == "$/cancelRequest")
                {
                    std::shared_ptr<std::atomic<bool>> flag;
                    {
                        std::lock_guard<std::mutex> lock(stateMutex);
                        const auto found = requests.find(get(params, "id").dump());
                        if (found != requests.end())
                        {
                            flag = found->second;
                            flag->store(true);
                        }
                    }
                    if (flag)
                        for (auto &queue : queues) queue->cancel(flag);
                    continue;
                }
                auto &item = get(params, "textDocument");
                auto u = str(item, "uri");
                if (method == "textDocument/didClose")
                {
                    uint64_t before = 0;
                    {
                        std::lock_guard<std::mutex> lock(stateMutex);
                        // 关闭沿用现有语义：该文档尚未完成的请求一律取消。
                        before = ++requestSerial;
                        documents.erase(u);
                        ++*revision;
                        if (diagnostics.count(u))
                        {
                            diagnostics[u]->store(true);
                            diagnostics.erase(u);
                        }
                    }
                    cancelDocumentRequests(u, before);
                    notify("textDocument/publishDiagnostics",
                           object({ { "uri", u }, { "diagnostics", A{} } }));
                    cache->forget(u);
                    for (const auto &dependent : cache->dependents(u))
                        if (documents.count(dependent)) scheduleDiagnostics(dependent);
                }
                else if (method == "textDocument/didOpen" || method == "textDocument/didChange" || method == "textDocument/didSave")
                {
                    uint64_t before = 0;
                    {
                        std::lock_guard<std::mutex> lock(stateMutex);
                        // 先取编辑前序号：编辑后新发出的请求不能被这次编辑的收尾取消。
                        before = ++requestSerial;
                        if (method == "textDocument/didOpen")
                            documents[u] = std::make_shared<const Document>(str(item, "text"), get(item, "version"));
                        else if (method == "textDocument/didChange")
                        {
                            auto changes = array(get(params, "contentChanges"));
                            if (!changes.empty())
                            {
                                auto body = documents.count(u) ? documents[u]->first : std::string();
                                for (const auto &change : changes)
                                {
                                    if (change.find("range"))
                                    {
                                        const auto &span = get(change, "range");
                                        const auto begin = offsetAt(body, get(span, "start")), end = offsetAt(body, get(span, "end"));
                                        if (end < begin) throw std::runtime_error("无效增量范围");
                                        body.replace(begin, end - begin, str(change, "text"));
                                    }
                                    else
                                        body = str(change, "text");
                                }
                                documents[u] = std::make_shared<const Document>(std::move(body), get(item, "version"));
                            }
                        }
                        else if (params.find("text"))
                            documents[u] = std::make_shared<const Document>(str(params, "text"), documents.count(u) ? documents[u]->second : J());
                        ++*revision;
                    }
                    if (method != "textDocument/didSave") cancelDocumentRequests(u, before);
                    if (documents.count(u) && !pathOf(u).empty())
                        scheduleDiagnostics(u, method == "textDocument/didSave" ? 0 : 250);
                    for (const auto &dependent : cache->dependents(u))
                        if (documents.count(dependent)) scheduleDiagnostics(dependent);
                }
                else if (method == "workspace/didChangeWatchedFiles")
                {
                    {
                        std::lock_guard<std::mutex> lock(stateMutex);
                        ++*revision;
                    }
                    for (const auto &change : array(get(params, "changes")))
                    {
                        const auto changed = str(change, "uri");
                        cache->invalidate(pathOf(changed));
                        for (const auto &dependent : cache->dependents(changed))
                            if (documents.count(dependent)) scheduleDiagnostics(dependent);
                        if (documents.count(changed)) scheduleDiagnostics(changed);
                    }
                }
                else if (method == "workspace/didChangeWorkspaceFolders")
                {
                    std::lock_guard<std::mutex> lock(stateMutex);
                    ++*revision;
                    auto &event = get(params, "event");
                    for (auto &folder : array(get(event, "removed")))
                    {
                        auto path = pathOf(str(folder, "uri"));
                        roots.erase(std::remove(roots.begin(), roots.end(), path),
                                    roots.end());
                    }
                    for (auto &folder : array(get(event, "added")))
                        roots.push_back(pathOf(str(folder, "uri")));
                }
            } catch (const std::exception &e)
            {
                notify("window/logMessage",
                       object({ { "type", 1 }, { "message", e.what() } }));
            }
        }
    }
};
#include "native_man.hpp"
/**
 * @brief 执行 lepus fmt 命令，按格式规则检查或写回 Lepus 源文件。
 * @param argc 命令行参数数量。
 * @param argv 完整命令行，包含路径与 --check、--write 等选项。
 * @return 命令退出码，全部符合格式要求为零。
 */
int fmt(int argc, char **argv)
{
    bool check = false, save = false;
    std::set<fs::path> files;
    for (int i = 2; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--check")
            check = true;
        else if (arg == "--write")
            save = true;
        else if (arg == "--help" || arg == "-h")
        {
            std::cout << LEPUS_TEXT("用法：lepus fmt 路径... [--check|--write]\n");
            return 0;
        }
        else if (starts(arg, "--"))
            throw std::runtime_error("未知格式化参数：" + arg);
        else
        {
            auto path = fs::u8path(arg);
            if (fs::is_directory(path))
            {
                for (auto &entry : fs::recursive_directory_iterator(path))
                    if (entry.is_regular_file() && entry.path().extension() == ".lep")
                        files.insert(entry.path());
            }
            else
                files.insert(path);
        }
    }
    if (files.empty() || (check && save) || (!check && !save && files.size() > 1))
        throw std::runtime_error("请指定文件；多个文件需使用 --check 或 --write");
    bool changed = false;
    for (auto &file : files)
    {
        auto original = read(file),
             normalized = std::regex_replace(original, std::regex("\r\n"), "\n"),
             output = format(original);
        if (normalized != output)
        {
            changed = true;
            if (save)
                write(file, output);
            if (check)
                std::cerr << "需要格式化：" << file.u8string() << "\n";
        }
        if (!check && !save)
            std::cout << output;
    }
    return check && changed ? 1 : 0;
}
}  // namespace
/**
 * @brief 分派原生开发命令。
 * @param argc 参数数量。
 * @param argv 原始参数。
 * @param compiler 当前工具链绝对路径。
 * @return 命令退出码。
 */
int run(int argc, char **argv, const fs::path &compiler)
{
    try
    {
        if (argc > 1 && std::string(argv[1]) == "man") return man(argc, argv, compiler);
        if (argc > 1 && std::string(argv[1]) == "fmt")
            return fmt(argc, argv);
        if (argc > 1 && std::string(argv[1]) == "deps")
            return deps(argc, argv, compiler);
        if (argc > 1 && std::string(argv[1]) == "test")
            return tests(argc, argv, compiler);
        if (argc > 2 && (std::string(argv[2]) == "--help" || std::string(argv[2]) == "-h"))
        {
            std::cout << LEPUS_TEXT("用法：lepus lsp [--macros]\n");
            return 0;
        }
        if (argc > 2)
            throw std::runtime_error("用法：lepus lsp [--macros]");
#ifdef _WIN32
        _setmode(_fileno(stdin), _O_BINARY);
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        Server server(compiler);
        return server.run();
    } catch (const std::exception &e)
    {
        std::cerr << "lepus: " << e.what() << "\n";
        return 1;
    }
}
}  // namespace lepus_development
