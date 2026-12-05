#include "test.hpp"
#include <cymcp/insight.hpp>
#include <cymcp/performance.hpp>
#include <cymcp/resources.hpp>
#ifdef CYMCP_HAS_CODE_MODE
#include <cymcp/code_mode.hpp>
#endif
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/Trace.hpp>
#include <set>
#endif

#if CYMCP_INSIGHT_ENABLED
namespace {
template <class Collection> void check_scope_integrity(const Collection& collection) {
    // CyInsightLib 0.1.1 reports misuse separately from dropped events.
    check(collection.scope_errors == 0, "No scope or track misuse recorded");
}
struct Visitor : cyi::TraceVisitor {
    std::set<std::string> sites;
    std::set<std::uint32_t> threads;
    bool frame = false, log = false, counter = false, value = false;
    void Site(const cyi::SiteInfo& site) override {
        sites.insert(site.name);
        check(site.name.find("private") == std::string::npos, "No dynamic labels");
    }
    void Event(const cyi::TraceEvent& event) override {
        threads.insert(event.thread);
        frame |= event.kind == cyi::Kind::FrameEnd;
        log |= event.kind == cyi::Kind::Log;
        counter |= event.kind == cyi::Kind::CounterAdd;
        value |= event.kind == cyi::Kind::Value;
        check(event.payload.empty(), "No application payload recorded");
        check(event.text.find("CYMCP_PRIVATE_PAYLOAD") == std::string::npos,
              "No application text recorded");
    }
};
} // namespace
#endif

int main([[maybe_unused]] int argc, [[maybe_unused]] char** argv) {
    try {
#if CYMCP_INSIGHT_ENABLED
        if (argc == 3) {
            Visitor visitor;
            cyi::TraceSummary summary;
            std::string error;
            const auto read = cyi::ReadTrace(argv[1], visitor, summary, error, false);
            check(read, error.c_str());
            check(summary.complete && !summary.dropped && !summary.oversized,
                  "Example capture complete without lost records");
            check_scope_integrity(summary);
            check(visitor.sites.contains(argv[2]), "Expected application scope");
            std::cout << summary.events << " events, " << visitor.sites.size() << " sites, "
                      << visitor.threads.size() << " threads, frames=" << visitor.frame << '\n';
            return 0;
        }
        cyi::Session session; // The host, never a library, owns the session.
        cyi::Config config;
        config.file = cymcp::path_utf8(std::filesystem::current_path() / "insight.cytrace");
        config.background_thread = false;
        config.events_per_thread = 4096;
        std::string error;
        const auto started = session.Start(config, error);
        check(started, error.c_str());
        {
            CYMCP_INSIGHT_THREAD_NAME("CyMCP.Integration/Main");
            CYMCP_INSIGHT_FRAME_BEGIN(7);
            {
                CYMCP_INSIGHT_SCOPE("CyMCP.Test/Application");
                auto monitor = std::make_shared<cymcp::PerformanceMonitor>();
                cymcp::Registry registry(cymcp::Policy::allow_all());
                registry.set_performance_monitor(monitor);
                registry.add({"private_operation_name",
                              "",
                              {{"type", "object"}},
                              {{"type", "object"}},
                              true,
                              [](const auto& args, const auto&) { return args; }});
                const cymcp::Json input = {{"private", "CYMCP_PRIVATE_PAYLOAD"}};
                check(registry.invoke("private_operation_name", input) == input,
                      "Tracing preserves results");
                expect_error("UnknownOperation",
                             [&] { registry.invoke("private_unknown", input); });
                auto tools = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
                tools->add({"private_operation_name",
                            "",
                            {{"type", "object"}},
                            {{"type", "object"}},
                            true,
                            [](const auto& args, const auto&) { return args; }});
                cymcp::ToolGatewayOptions options;
                cymcp::DocumentationLink guide;
                guide.id = "ai";
                guide.title = "CYMCP_PRIVATE_PAYLOAD";
                guide.uri = "app://private-documentation";
                guide.kind = "ai";
                options.documentation.push_back(guide);
                cymcp::ToolGateway gateway(tools, options);
                gateway.tools()->invoke("cy_tools_search", {{"view", "categories"}});
                gateway.tools()->invoke("cy_tools_search",
                                        {{"view", "documentation"}, {"query", "PRIVATE"}});
                check(gateway.tools()->invoke("cy_tools_call", {{"name", "private_operation_name"},
                                                                {"arguments", input}}) == input,
                      "Discovery and documentation tracing preserves native results");
#ifdef CYMCP_HAS_CODE_MODE
                cymcp::CodeModeGateway code(tools);
                check(code.execute("return await tools.call('private_operation_name',input);",
                                   input)["result"] == input,
                      "Embedded Code Mode shares the host's tracing session");
#endif
                std::promise<cymcp::Json> completed;
                auto result = completed.get_future();
                {
                    cymcp::Executor worker(1);
                    worker.post([&] {
                        try {
                            completed.set_value(registry.invoke("private_operation_name", input));
                        } catch (...) {
                            completed.set_exception(std::current_exception());
                        }
                    });
                    check(result.get() == input, "Worker result preserved");
                } // joins all producers before Stop
            }
            CYMCP_INSIGHT_FRAME_END();
        }
        session.Pump();
        const auto snapshot = session.Read();
        check(snapshot.error.empty() && snapshot.dropped == 0, "Healthy live collection");
        check_scope_integrity(snapshot);
        check(!snapshot.latest_scopes.empty(), "Live scopes available");
        session.Stop();
        Visitor visitor;
        cyi::TraceSummary summary;
        const auto read = cyi::ReadTrace(config.file, visitor, summary, error, false);
        check(read, error.c_str());
        check(summary.complete && !summary.dropped && !summary.oversized,
              "Complete capture with no lost records");
        check_scope_integrity(summary);
        for (const auto* site :
             {"CyMCP.Test/Application", "CyMCP.Core/Registry::invoke", "CyMCP.Core/Executor::work",
              "CyMCP.Core/ToolGateway::search", "CyMCP.Core/ToolGateway::documentation_page",
              "CyMCP.Core/ToolGateway::invoke"})
            check(visitor.sites.contains(site), site);
#ifdef CYMCP_HAS_CODE_MODE
        check(visitor.sites.contains("CyMCP.CodeMode/execute") &&
                  visitor.sites.contains("CyMCP.CodeMode/tools.call"),
              "Code Mode execution and native bridge scopes are captured without script contents");
#endif
        check(visitor.threads.size() >= 2, "Application and worker share one runtime");
        check(visitor.frame && visitor.log && visitor.counter && visitor.value,
              "Frame, diagnostics and numeric metrics captured");
#else
        int evaluated = 0;
        CYMCP_INSIGHT_SCOPE(++evaluated);
        CYMCP_INSIGHT_THREAD_NAME(++evaluated);
        CYMCP_INSIGHT_FRAME_BEGIN(++evaluated);
        CYMCP_INSIGHT_FRAME_END();
        CYMCP_INSIGHT_EVENT(++evaluated);
        CYMCP_INSIGHT_LOG(Error, ++evaluated, ++evaluated);
        CYMCP_INSIGHT_COUNTER_ADD(unavailable_counter, ++evaluated);
        CYMCP_INSIGHT_VALUE_SET(unavailable_value, ++evaluated);
        check(evaluated == 0, "Disabled macros never evaluate arguments or require a runtime");
#endif
        std::cout << checks << " insight checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
