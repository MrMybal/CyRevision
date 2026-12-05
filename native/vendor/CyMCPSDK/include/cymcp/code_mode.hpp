#pragma once
#include "resources.hpp"

namespace cymcp {
struct CodeModeOptions {
    std::size_t memory_bytes = 64 * 1024 * 1024, stack_bytes = 256 * 1024;
    std::size_t source_bytes = 1024 * 1024, json_bytes = 16 * 1024 * 1024;
    std::chrono::milliseconds cpu_budget{5000};  // JavaScript time; tool waits are excluded
    std::size_t workers = 1, pending_calls = 64; // host explicitly opts into parallel handlers
    ToolGatewayOptions gateway;
};
// Embedded interpreter, with a fresh VM per invocation. No process, shell, std/os
// module, network API, filesystem API or environment access is exposed to scripts.
// This is capability isolation in the host process, not an OS security boundary.
// Native handlers retain their ordinary cooperative cancellation/threading contract.
class CodeModeGateway {
    struct Impl;
    std::shared_ptr<Impl> impl_;
    std::shared_ptr<Registry> tools_;

  public:
    explicit CodeModeGateway(std::shared_ptr<const Registry>, CodeModeOptions = {},
                             std::shared_ptr<ResourceRegistry> = {});
    // Code is an async function body; input is available as `input`. The result
    // is {result: JSON, calls: count}, or a private resource envelope if large.
    // Errors never roll back or automatically replay completed native operations.
    Json execute(const std::string& code, const Json& input = Json::object(),
                 const CallContext& = {}) const;
    std::shared_ptr<const Registry> tools() const {
        return tools_;
    }
    std::shared_ptr<ResourceRegistry> resources() const;
};
} // namespace cymcp
