#pragma once
// Lepus 宏/块模型的 LSP 服务器：`Content-Length` 帧 + JSON-RPC 分派。
//
// 与 `library/lsp`（`.gram` 的服务器）是**两个工程**：那份只认文法，这份只认 Lepus 的
// 宏模型（`macro_analyzer.hpp` 的 McDocument）。两边传输层的写法相同，各自独立编译、互不依赖。
#include "macro_analyzer.hpp"
#include "../../source/json/json.hpp"  // 仓库自己的 JSON（Lepus 内置副本，与 std::json 同一份实现）

#include <istream>
#include <map>
#include <ostream>
#include <string>

namespace lsp
{

/**
 * @brief 把一段 JSON 打包成 LSP 帧（`Content-Length: N\r\n\r\n{…}`）。
 * @param payload 待发送的 JSON 报文文本。
 * @return 带 Content-Length 头部的完整帧文本。
 */
std::string frameMessage(const std::string &payload);
/**
 * @brief 从流里读一条 LSP 帧并解析出 JSON 报文。
 * @param in 输入流。
 * @param payload 输出：读到的 JSON 报文正文。
 * @param error 输出：解析失败的原因，成功时清空。
 * @return 成功读到一条报文返回 true；流结束或格式错误返回 false。
 */
bool readMessage(std::istream &in, std::string &payload, std::string &error);

/**
 * Lepus 宏模型的最小 LSP 服务器：
 * initialize / initialized / shutdown / exit、didOpen / didChange / didClose、hover、
 * completion、definition、documentSymbol、semanticTokens/full、formatting，
 * 以及 didOpen / didChange 后的 publishDiagnostics。
 */
class Server
{
public:
    /**
     * @brief 处理一条 JSON-RPC 报文，返回要写回的报文（没有响应时返回空串）。
     * @param payload 收到的 JSON-RPC 请求或通知正文。
     * @return 需要写回的 JSON 报文；纯通知无响应时返回空串。
     */
    std::string handleMessage(const std::string &payload);
    bool exitRequested() const { return exitRequested_; }
    int exitCode() const { return exitCode_; }
    /**
     * @brief 直接校验一份 Lepus 文本（`--check` 与测试用），返回 `路径:行:列: 级别: 消息 [码]`。
     * @param text Lepus 源码。
     * @param path 报告里显示的文件路径。
     * @return 报告文本；没有诊断时返回空串。
     */
    static std::string checkText(const std::string &text, const std::string &path);

private:
    struct Document
    {
        std::string text;
        McDocument model;
    };
    /**
     * @brief 造一条 JSON-RPC 成功响应：`{"jsonrpc":"2.0","id":…,"result":…}`。
     * @param id 请求里的 id（原样回填，可能是数字或字符串）。
     * @param result 结果对象，可以是 null。
     * @return 可直接交给 frameMessage 的响应对象。
     */
    json::Value response(const json::Value &id, json::Value result) const;
    /**
     * @brief 造一条 JSON-RPC 错误响应：`{"jsonrpc":"2.0","id":…,"error":{code,message}}`。
     * @param id 请求里的 id；连 id 都解析不出来时传 null。
     * @param code JSON-RPC 错误码（负数）。
     * @param message 给用户看的说明（中文）。
     * @return 可直接交给 frameMessage 的响应对象。
     */
    json::Value error(const json::Value &id, int code, const std::string &message) const;
    /**
     * @brief 把内部 Range 转成 LSP 的 `{"start":{…},"end":{…}}`。
     * @param range 内部区间（0 基行列，列按 UTF-16 代码单元）。
     * @return LSP 区间对象。
     */
    json::Value rangeJson(const Range &range) const;
    /**
     * @brief 造一条 `textDocument/publishDiagnostics` 通知（didOpen / didChange 之后推给编辑器）。
     * @param uri 文档 URI，原样回填，编辑器据此把诊断贴到对应标签页。
     * @param diagnostics 该文档当前的诊断。
     * @return 通知报文对象（通知不带 id）。
     */
    json::Value publishDiagnostics(const std::string &uri,
                                   const std::vector<Diagnostic> &diagnostics) const;
    /**
     * @brief 按请求参数里的 `textDocument.uri` 找已打开的文档。
     * @param params 请求的 params。
     * @return 文档句柄；URI 未打开或参数缺失时返回 nullptr，调用方需自行回错误。
     */
    Document *document(const json::Value &params);
    /**
     * @brief didOpen：登记新文档并立刻扫一遍（诊断随后由 publishDiagnostics 推回）。
     * @param uri 文档 URI。
     * @param text 全文内容。
     */
    void openDocument(const std::string &uri, const std::string &text);
    /**
     * @brief didChange：整文本替换（本实现只支持全文同步），替换后重扫并重推诊断。
     * @param uri 文档 URI。
     * @param text 新的全文。
     */
    void changeDocument(const std::string &uri, const std::string &text);

    std::map<std::string, Document> documents_;
    bool shutdown_ = false;
    bool exitRequested_ = false;
    int exitCode_ = 0;
};

/**
 * @brief 标准输入输出上的服务器主循环，持续读帧、分派并写回响应。
 * @param server 处理请求的 LSP 服务器实例。
 * @param in 输入流，通常为标准输入。
 * @param out 输出流，通常为标准输出。
 * @param log 诊断日志流。
 * @return 进程退出码，零表示正常退出。
 */
int runStdioServer(Server &server, std::istream &in, std::ostream &out, std::ostream &log);

}  // namespace lsp
