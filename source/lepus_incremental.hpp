#include "allocator/lepus_allocator.hpp"
#ifndef LEPUS_INCREMENTAL_HPP
#define LEPUS_INCREMENTAL_HPP

#include "preprocess.hpp"

#include <cstdint>
#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#if defined(_WIN32)
#include <process.h>
#else
#include <unistd.h>
#endif
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <limits>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace lepus_incremental
{

namespace fs = std::filesystem;

/**
 * @brief 用 FNV-1a 64 位算法累积计算字节串的哈希。
 * @param value 待累积的字节串。
 * @param hash 初始或前序哈希值，缺省为 FNV 偏移基准。
 * @return 累积后的 64 位哈希。
 */
inline std::uint64_t hashBytes(const Memory::String &value, std::uint64_t hash = 14695981039346656037ull)
{
    for (unsigned char ch : value) hash = (hash ^ ch) * 1099511628211ull;
    return hash;
}

/**
 * @brief 将路径规范为可比较的形式；文件系统查询失败时退化为词法规范化。
 * @param path 待规范化的路径文本。
 * @return 规范化后的路径文本。
 */
inline Memory::String canonical(const Memory::String &path)
{
    std::error_code ec;
    const fs::path result = fs::weakly_canonical(fs::absolute(path, ec), ec);
    return ec ? fs::path(path).lexically_normal().string() : result.string();
}

/**
 * @brief 按二进制流计算文件内容的 FNV-1a 64 位哈希。
 * @param path 文件路径。
 * @param hash 成功时接收文件哈希。
 * @return 打开或读取成功返回 true，否则返回 false。
 */
inline bool fileHash(const Memory::String &path, std::uint64_t &hash)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    hash = 14695981039346656037ull;
    char buffer[16384];
    while (file.read(buffer, sizeof(buffer)) || file.gcount() != 0)
        for (std::streamsize i = 0; i < file.gcount(); ++i)
            hash = (hash ^ static_cast<unsigned char>(buffer[i])) * 1099511628211ull;
    return !file.bad();
}

/**
 * @brief 以固定 8 字节小端格式写入无符号整数。
 * @param out 输出流。
 * @param number 待写入的整数。
 */
inline void writeNumber(std::ostream &out, std::uint64_t number)
{
    for (unsigned i = 0; i < 8; ++i) out.put(static_cast<char>(number >> (i * 8u)));
}

/**
 * @brief 从流中读取固定 8 字节小端无符号整数。
 * @param in 输入流。
 * @param number 成功时接收读取的整数；字节不足时置零。
 * @return 完整读满 8 字节返回 true，否则返回 false。
 */
inline bool readNumber(std::istream &in, std::uint64_t &number)
{
    number = 0;
    for (unsigned i = 0; i < 8; ++i)
    {
        const int ch = in.get();
        if (ch == EOF) return false;
        number |= static_cast<std::uint64_t>(static_cast<unsigned char>(ch)) << (i * 8u);
    }
    return true;
}

/**
 * @brief 从固定八字节缓存字段读取较窄的无符号整数，并拒绝目标类型无法表示的值。
 * @param in 提供小端缓存字段的输入流。
 * @param number 成功时接收转换后的整数；读取失败或超出范围时保留原值。
 * @return 字段完整且可由目标类型表示时返回 true，否则返回 false。
 * @note 保持缓存格式不变，供 32 位平台的 size_t 等计数字段使用。
 */
template <typename Number, std::enable_if_t<std::is_integral_v<Number> && std::is_unsigned_v<Number> && (sizeof(Number) < sizeof(std::uint64_t)), int> = 0>
inline bool readNumber(std::istream &in, Number &number)
{
    std::uint64_t value = 0;
    if (!readNumber(in, value) || value > std::numeric_limits<Number>::max()) return false;
    number = static_cast<Number>(value);
    return true;
}

/**
 * @brief 先写 8 字节长度再写原始字节内容。
 * @param out 输出流。
 * @param value 待写入的字符串。
 */
inline void writeString(std::ostream &out, const Memory::String &value)
{
    writeNumber(out, value.size());
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
}

/**
 * @brief 读取带 8 字节长度前缀的字符串，拒绝超过 64 MiB 的长度。
 * @param in 输入流。
 * @param value 成功时接收字符串内容。
 * @return 长度合法且内容完整返回 true，否则返回 false。
 */
inline bool readString(std::istream &in, Memory::String &value)
{
    std::uint64_t size = 0;
    if (!readNumber(in, size) || size > 64u * 1024u * 1024u) return false;
    value.resize(static_cast<std::size_t>(size));
    if (size == 0) return true;
    return static_cast<bool>(in.read(&value[0], static_cast<std::streamsize>(size)));
}

/**
 * @brief 先写元素数量再逐个写入字符串。
 * @param out 输出流。
 * @param values 待写入的字符串列表。
 */
inline void writeStrings(std::ostream &out, const Memory::Vector<Memory::String> &values)
{
    writeNumber(out, values.size());
    for (const auto &value : values) writeString(out, value);
}

/**
 * @brief 读取带数量前缀的字符串列表，拒绝超过一百万个元素的记录。
 * @param in 输入流。
 * @param values 成功时接收字符串列表。
 * @return 数量合法且全部字符串读取成功返回 true，否则返回 false。
 */
inline bool readStrings(std::istream &in, Memory::Vector<Memory::String> &values)
{
    std::uint64_t count = 0;
    if (!readNumber(in, count) || count > 1000000u) return false;
    values.resize(static_cast<std::size_t>(count));
    for (auto &value : values)
        if (!readString(in, value)) return false;
    return true;
}

/**
 * @brief 先写同目录临时文件再原子替换目标缓存文件，避免半写入的缓存。
 * @param path 目标缓存文件路径。
 * @param write 向临时文件写入缓存内容的回调。
 * @return 创建、写入并替换成功返回 true，失败时清理临时文件并返回 false。
 */
inline bool replaceCacheFile(const fs::path &path, const Memory::Function<void(std::ostream &)> &write)
{
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) return false;
    static std::atomic<std::uint64_t> sequence{ 0 };
#if defined(_WIN32)
    const auto process = _getpid();
#else
    const auto process = getpid();
#endif
    const fs::path temporary = path.string() + ".tmp." + Memory::toString(process) + "." + Memory::toString(std::chrono::steady_clock::now().time_since_epoch().count()) + "." + Memory::toString(sequence.fetch_add(1, std::memory_order_relaxed));
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        write(out);
        out.flush();
        if (!out)
        {
            fs::remove(temporary, ec);
            return false;
        }
    }
    fs::rename(temporary, path, ec);
    if (ec)
    {
        fs::remove(path, ec);
        ec.clear();
        fs::rename(temporary, path, ec);
    }
    if (ec)
    {
        std::error_code cleanup;
        fs::remove(temporary, cleanup);
        return false;
    }
    return true;
}

/**
 * @brief 计算预处理结果的内容指纹，覆盖正文、行映射、依赖与命名抑制列表。
 * @param result 预处理结果。
 * @param seed 起始哈希值。
 * @return 64 位内容指纹。
 */
inline std::uint64_t inputHash(const preprocess::Result &result, std::uint64_t seed);

/** @brief 管理预处理单元与增量产物指纹的缓存，按编译器与选项签名隔离。 */
class Cache
{
public:
    /**
     * @brief 按编译器身份、包含目录和输出选项构造缓存签名。
     * @param directory 缓存目录。
     * @param executable 当前编译器可执行文件路径。
     * @param includes 包含目录列表。
     * @param projectSignature 额外的项目配置签名，可为空。
     * @param outputOptions 影响产物的选项签名，可为空。
     * @param editorAnalysis 为真时改用编译戳与文件身份隔离编辑器检查缓存。
     */
    Cache(Memory::String directory, const Memory::String &executable,
          const Memory::Vector<Memory::String> &includes,
          const Memory::String &projectSignature = Memory::String(),
          const Memory::String &outputOptions = Memory::String(), bool editorAnalysis = false)
        : directory_(std::move(directory)), includeDirs_(includes)
    {
        const auto binaryPath = canonical(executable);
        signature_ = hashBytes(Memory::String(__DATE__) + __TIME__);
        if (editorAnalysis)
        {
            // 编辑器每次检查都会启动子进程，使用编译戳和文件身份隔离前处理缓存。
            std::error_code ec;
            const auto size = fs::file_size(binaryPath, ec);
            signature_ = hashBytes(binaryPath + Memory::toString(ec ? 0 : size), signature_);
            signature_ = hashBytes(Memory::toString(directoryTime(binaryPath)), signature_);
        }
        else
        {
            std::uint64_t binary = 0;
            if (!fileHash(binaryPath, binary)) binary = 0;
            signature_ = hashBytes(Memory::toString(binary) + __DATE__ + __TIME__);
        }
        for (const auto &item : includes) signature_ = hashBytes(canonical(item), signature_);
        if (!projectSignature.empty()) signature_ = hashBytes(projectSignature, signature_);
        outputSignature_ = hashBytes(outputOptions, signature_);
    }

    /**
     * @brief 优先复用缓存的预处理单元，未命中时重新预处理并回写缓存。
     * @param path 源文件路径。
     * @param options 预处理选项。
     * @param result 接收预处理结果。
     * @return 复用或预处理成功返回 true，否则返回 false。
     */
    bool preprocessFile(const Memory::String &path, const preprocess::Options &options,
                        preprocess::Result &result)
    {
        const Memory::String source = canonical(path);
        const fs::path cachePath = fs::path(directory_) / (Memory::toString(hashBytes(source, signature_)) + ".unit");
        if (!directory_.empty() && readUnit(cachePath, source, result))
        {
            ++reused_;
            return true;
        }
        result = preprocess::Result{};
        preprocess::Preprocessor processor(options);
        const auto overlay = overlays_.find(source);
        if (overlay == overlays_.end())
        {
            if (!processor.runFile(path, result)) return false;
        }
        else
        {
            if (!processor.runText(overlay->second, path, fs::path(path).parent_path().string(), result)) return false;
            result.dependencies.push_back(source);
        }
        ++rebuilt_;
        if (!directory_.empty()) writeUnit(cachePath, source, result);
        return true;
    }

    /**
     * @brief 设置编辑器的未保存源码，同时用于校验模块依赖的内容指纹。
     * @param values 规范路径到未保存源码的覆盖表。
     */
    void setOverlays(const Memory::Map<Memory::String, Memory::String> &values) { overlays_ = values; }

    /**
     * @brief 判断导入候选路径是否有编辑器源码，即使它尚未落盘。
     * @param path 候选模块路径。
     * @return 覆盖表中存在该规范路径时返回 true。
     */
    bool hasOverlay(const Memory::String &path) const { return !overlays_.empty() && overlays_.count(canonical(path)); }

    /**
     * @brief 取本次编译复用预处理缓存的次数。
     * @return 复用次数。
     */
    std::size_t reused() const { return reused_; }
    /**
     * @brief 取本次编译重新预处理的次数。
     * @return 重建次数。
     */
    std::size_t rebuilt() const { return rebuilt_; }
    /**
     * @brief 返回产物签名，包含影响输出的选项。
     * @return 编译产物签名。
     */
    std::uint64_t signature() const { return outputSignature_; }
    /**
     * @brief 返回本次编译实际读取文件计算哈希的次数。
     * @return 唯一文件读取数。
     */
    std::size_t hashReads() const { return hashReads_; }
    /**
     * @brief 返回本次编译复用文件校验结果的次数。
     * @return 避免重复读取的次数。
     */
    std::size_t hashReuses() const { return hashReuses_; }

    /**
     * @brief 校验增量输出及可选映射文件。
     * @param prefix 输出前缀。
     * @param input 输入哈希。
     * @param binary 是否检查字节码。
     * @return 所有产物匹配返回 true。
     */
    bool outputsCurrent(const Memory::String &prefix, std::uint64_t input, bool binary) const
    {
        std::ifstream in(fs::path(directory_) / "output.cache", std::ios::binary);
        std::uint64_t magic = 0, storedSignature = 0, storedInput = 0, count = 0;
        if (!readNumber(in, magic) || magic != 0x4d434f5554505554ull || !readNumber(in, storedSignature) || storedSignature != outputSignature_ || !readNumber(in, storedInput) || storedInput != input || !readNumber(in, count)) return false;
        const auto expectedPaths = outputPaths(prefix, binary);
        if (count != expectedPaths.size()) return false;
        for (std::uint64_t i = 0; i < count; ++i)
        {
            Memory::String path;
            std::uint64_t saved = 0, actual = 0;
            if (!readString(in, path) || !readNumber(in, saved) || path != expectedPaths[static_cast<std::size_t>(i)] || !fileHash(path, actual) || saved != actual) return false;
        }
        return true;
    }

    /**
     * @brief 保存增量输出指纹。
     * @param prefix 输出前缀。
     * @param input 输入哈希。
     * @param binary 是否包含字节码。
     */
    void saveOutputs(const Memory::String &prefix, std::uint64_t input, bool binary) const
    {
        Memory::Vector<Memory::String> paths = outputPaths(prefix, binary);
        Memory::Vector<std::uint64_t> hashes;
        for (const auto &path : paths)
        {
            std::uint64_t hash = 0;
            if (!fileHash(path, hash)) return;
            hashes.push_back(hash);
        }
        replaceCacheFile(fs::path(directory_) / "output.cache", [&](std::ostream &out) {
            writeNumber(out, 0x4d434f5554505554ull);
            writeNumber(out, outputSignature_);
            writeNumber(out, input);
            writeNumber(out, paths.size());
            for (std::size_t i = 0; i < paths.size(); ++i)
            {
                writeString(out, paths[i]);
                writeNumber(out, hashes[i]);
            }
        });
    }

private:
    /**
     * @brief 在一次编译中复用同一依赖的内容哈希。
     * @param path 依赖文件。
     * @param hash 输出指纹。
     * @return 文件读取成功。
     */
    bool dependencyHash(const Memory::String &path, std::uint64_t &hash) const
    {
        const auto key = canonical(path);
        const auto overlay = overlays_.find(key);
        if (overlay != overlays_.end())
        {
            hash = hashBytes(overlay->second);
            ++hashReuses_;
            return true;
        }
        std::error_code ec;
        const auto modified = fs::last_write_time(key, ec);
        if (ec) return false;
        const auto size = fs::file_size(key, ec);
        if (ec) return false;
        {
            std::lock_guard<std::mutex> lock(dependencyMutex_);
            const auto found = dependencyHashes_.find(key);
            if (found != dependencyHashes_.end() && found->second.modified == modified && found->second.size == size)
            {
                hash = found->second.hash;
                ++hashReuses_;
                return true;
            }
        }
        if (!fileHash(key, hash)) return false;
        {
            std::lock_guard<std::mutex> lock(dependencyMutex_);
            dependencyHashes_[key] = { hash, size, modified };
        }
        ++hashReads_;
        return true;
    }

    /**
     * @brief 列出增量输出涉及的产物路径；仅在 .abi.cpp 存在时将其纳入。
     * @param prefix 输出路径前缀。
     * @param binary 预留标志，当前产物集合固定为 quad/data.bin/layout 及可选 abi.cpp。
     * @return 规范化后的产物路径列表。
     */
    static Memory::Vector<Memory::String> outputPaths(const Memory::String &prefix, bool binary)
    {
        Memory::Vector<Memory::String> paths;
        for (const char *suffix : { ".quad", ".data.bin", ".layout" })
            paths.push_back(canonical(prefix + suffix));
        std::error_code error;
        if (fs::exists(fs::path(prefix + ".abi.cpp"), error))
            paths.push_back(canonical(prefix + ".abi.cpp"));
        return paths;
    }

    /**
     * @brief 收集依赖文件所在目录与包含目录，去重后排序返回。
     * @param dependencies 预处理依赖列表。
     * @return 规范化后的目录列表。
     */
    Memory::Vector<Memory::String> directories(const Memory::Vector<Memory::String> &dependencies) const
    {
        Memory::Set<Memory::String> unique;
        for (const auto &item : dependencies) unique.insert(fs::path(canonical(item)).parent_path().string());
        for (const auto &item : includeDirs_) unique.insert(canonical(item));
        return { unique.begin(), unique.end() };
    }

    /**
     * @brief 取目录的最后修改时间刻度，用于发现目录内文件增删。
     * @param path 目录路径。
     * @return 修改时间刻度；查询失败返回 0。
     */
    static std::uint64_t directoryTime(const Memory::String &path)
    {
        std::error_code ec;
        const auto time = fs::last_write_time(path, ec);
        return ec ? 0 : static_cast<std::uint64_t>(time.time_since_epoch().count());
    }

    /**
     * @brief 读取并校验缓存的预处理单元，包括签名、依赖内容哈希与目录修改时间。
     * @param path 缓存单元路径。
     * @param source 当前源文件的规范路径。
     * @param result 命中且校验通过时接收预处理结果。
     * @return 缓存有效返回 true，任何字段不匹配或读取失败返回 false。
     */
    bool readUnit(const fs::path &path, const Memory::String &source, preprocess::Result &result) const
    {
        std::ifstream in(path, std::ios::binary);
        std::uint64_t magic = 0, signature = 0, count = 0;
        Memory::String storedSource;
        if (!readNumber(in, magic) || magic != 0x4d43554e49543032ull || !readNumber(in, signature) || signature != signature_ || !readString(in, storedSource) || storedSource != source || !readStrings(in, result.dependencies)) return false;
        bool sourceListed = false;
        for (const auto &dependency : result.dependencies)
            if (canonical(dependency) == source) sourceListed = true;
        if (!sourceListed) return false;
        for (const auto &dependency : result.dependencies)
        {
            std::uint64_t saved = 0, actual = 0;
            if (!readNumber(in, saved) || !dependencyHash(dependency, actual) || saved != actual) return false;
        }
        Memory::Vector<Memory::String> dirs;
        if (!readStrings(in, dirs) || dirs != directories(result.dependencies)) return false;
        for (const auto &dir : dirs)
        {
            std::uint64_t saved = 0;
            if (!readNumber(in, saved) || saved != directoryTime(dir)) return false;
        }
        if (!readString(in, result.text) || !readNumber(in, count) || count > 1000000u) return false;
        result.lineMap.resize(static_cast<std::size_t>(count));
        for (auto &origin : result.lineMap)
        {
            std::uint64_t line = 0;
            if (!readString(in, origin.file) || !readNumber(in, line)) return false;
            origin.line = static_cast<std::size_t>(line);
        }
        std::uint64_t checksum = 0;
        return readStrings(in, result.namingSuppressedFiles) && readNumber(in, checksum)
            && checksum == inputHash(result, signature_);
    }

    /**
     * @brief 将通过校验的预处理单元及依赖哈希写入缓存文件。
     * @param path 缓存单元路径。
     * @param source 源文件的规范路径。
     * @param result 待保存的预处理结果。
     */
    void writeUnit(const fs::path &path, const Memory::String &source,
                   const preprocess::Result &result) const
    {
        const auto dirs = directories(result.dependencies);
        Memory::Vector<std::uint64_t> hashes;
        for (const auto &dependency : result.dependencies)
        {
            std::uint64_t hash = 0;
            if (!dependencyHash(dependency, hash)) return;
            hashes.push_back(hash);
        }
        replaceCacheFile(path, [&](std::ostream &out) {
            writeNumber(out, 0x4d43554e49543032ull);
            writeNumber(out, signature_);
            writeString(out, source);
            writeStrings(out, result.dependencies);
            for (const auto hash : hashes) writeNumber(out, hash);
            writeStrings(out, dirs);
            for (const auto &dir : dirs) writeNumber(out, directoryTime(dir));
            writeString(out, result.text);
            writeNumber(out, result.lineMap.size());
            for (const auto &origin : result.lineMap)
            {
                writeString(out, origin.file);
                writeNumber(out, origin.line);
            }
            writeStrings(out, result.namingSuppressedFiles);
            writeNumber(out, inputHash(result, signature_));
        });
    }

    Memory::String directory_;
    Memory::Map<Memory::String, Memory::String> overlays_;  ///< 未保存源码，避免复用磁盘上的旧模块。
    Memory::Vector<Memory::String> includeDirs_;
    std::uint64_t signature_ = 0;
    std::uint64_t outputSignature_ = 0;
    /**
     * @brief 单次编译内的依赖校验记录；跨编译仍重新读取内容。
     */
    struct DependencyFingerprint
    {
        std::uint64_t hash;
        std::uintmax_t size;
        fs::file_time_type modified;
    };
    mutable std::mutex dependencyMutex_;
    mutable Memory::Map<Memory::String, DependencyFingerprint> dependencyHashes_;
    mutable std::atomic<std::size_t> hashReads_{ 0 }, hashReuses_{ 0 };
    std::atomic<std::size_t> reused_{ 0 }, rebuilt_{ 0 };
};

/**
 * @brief 计算预处理结果的内容指纹，覆盖正文、行映射、依赖与命名抑制列表。
 * @param result 预处理结果。
 * @param seed 起始哈希值。
 * @return 64 位内容指纹。
 */
inline std::uint64_t inputHash(const preprocess::Result &result, std::uint64_t seed)
{
    std::uint64_t hash = hashBytes(result.text, seed);
    for (const auto &origin : result.lineMap)
    {
        hash = hashBytes(origin.file, hash);
        hash = hashBytes(Memory::toString(origin.line), hash);
    }
    for (const auto &dependency : result.dependencies) hash = hashBytes(dependency, hash);
    for (const auto &file : result.namingSuppressedFiles) hash = hashBytes(file, hash);
    return hash;
}

}  // namespace lepus_incremental

#endif
