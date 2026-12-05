#include "test.hpp"
#include <cymcp/code_mode.hpp>
using namespace cymcp;
using namespace std::chrono_literals;
namespace {
template <class F> void error(F&& f, const std::string& code) {
    try {
        f();
    } catch (const Error& e) {
        if (e.code != code)
            throw std::runtime_error("Expected " + code + ", got " + e.code + ": " + e.what());
        return;
    }
    throw std::runtime_error("Expected error " + code);
}
Json value_schema() {
    return {{"type", "object"},
            {"properties", {{"value", {{"type", "integer"}}}}},
            {"required", {"value"}},
            {"additionalProperties", false}};
}
} // namespace
int main() {
    try {
        std::atomic_int calls{0}, writes{0}, active{0}, peak{0};
        auto registry =
            std::make_shared<Registry>(Policy([](const auto& c, const auto& name, const auto&) {
                return c.principal == "alice" && name != "denied" ? Decision::allow
                                                                  : Decision::deny;
            }));
        registry->add({"double", "Double a number", value_schema(), value_schema(), true,
                       [&](const auto& a, const auto& c) {
                           check(c.request_id == "code-test" && c.transport_scope == "test-scope",
                                 "Native context preserved");
                           ++calls;
                           return Json{{"value", 2 * a.at("value").template get<int>()}};
                       }});
        registry->add({"denied",
                       "Denied tool",
                       {{"type", "object"}},
                       Json::object(),
                       false,
                       [&](const auto&, const auto&) {
                           ++writes;
                           return Json::object();
                       }});
        registry->add({"write",
                       "Count mutation",
                       {{"type", "object"}},
                       Json::object(),
                       false,
                       [&](const auto&, const auto&) {
                           ++writes;
                           return Json::object();
                       }});
        registry->add({"wait", "Cooperative native wait", value_schema(), value_schema(), true,
                       [&](const auto& a, const auto& c) {
                           const int now = ++active;
                           int previous = peak.load();
                           while (previous < now && !peak.compare_exchange_weak(previous, now)) {
                           }
                           struct Exit {
                               std::atomic_int& n;
                               ~Exit() {
                                   --n;
                               }
                           } exit{active};
                           for (int i = 0; i < a.at("value").template get<int>(); ++i) {
                               c.cancellation.check();
                               std::this_thread::sleep_for(1ms);
                           }
                           return a;
                       }});
        auto resources = std::make_shared<ResourceRegistry>(Policy::allow_all());
        Resource document;
        document.uri = "app://doc";
        document.name = "Document";
        document.size = 5;
        document.read = [](auto o, auto n, const auto&) {
            return std::string("hello").substr(o, n);
        };
        resources->add(std::move(document));
        CallContext context;
        context.principal = "alice";
        context.request_id = "code-test";
        context.transport_scope = "test-scope";
        CodeModeOptions options;
        options.workers = 2;
        CodeModeGateway gateway(registry, options, resources);
        check(gateway.tools()->size() == 6, "MCP gateway exposes the embedded execute operation");
        auto result = gateway.tools()->invoke("cy_tools_execute",
                                              {{"code", R"(
            const found = tools.search('double').tools;
            if (!found.some(t => t.name === 'double')) throw Error('missing tool');
            const groups = tools.search({view:'categories'});
            if (groups.total_functions !== 4 || groups.categories[0].name !== 'general')
                throw Error('missing categories');
            if (tools.search({category:'general',query:'double'}).tools[0].category !== 'general')
                throw Error('missing category filter');
            if (tools.describe('double').inputSchema.type !== 'object') throw Error('missing schema');
            const results = [];
            for (const value of input.values) results.push((await tools.call('double',{value})).value);
            return {sum: results.reduce((a,b) => a+b,0), doc: resources.read('app://doc').contents[0].text};
        )"},
                                               {"input", {{"values", {1, 2, 3}}}}},
                                              context);
        check(result["result"]["sum"] == 12 && result["result"]["doc"] == "hello" &&
                  result["calls"] == 3 && calls == 3,
              "Discovery, native tools, resources, input and local aggregation work together");
        result = gateway.execute(
            "try { await tools.call('denied',{}); } catch(e) { return e.code; }", {}, context);
        check(result["result"] == "AccessDenied" && writes == 0,
              "Guest cannot bypass host permissions");
        result = gateway.execute(
            "try { await tools.call('double',{value:'bad'}); } catch(e) { return e.code; }", {},
            context);
        check(result["result"] == "InvalidParameters" && calls == 3,
              "Registry schema validation remains authoritative");
        auto denied_context = context;
        denied_context.principal = "bob";
        check(gateway.execute(
                  "try { await tools.call('double',{value:1}); } catch(e) { return e.code; }", {},
                  denied_context)["result"] == "AccessDenied",
              "Principal reaches original registry");
        auto default_deny = std::make_shared<Registry>();
        default_deny->add(
            {"x", "x", {{"type", "object"}}, Json::object(), true, [](const auto&, const auto&) {
                 return Json::object();
             }});
        check(CodeModeGateway(default_deny)
                      .execute("try { await tools.call('x',{}); } catch(e) { return e.code; }")
                          ["result"] == "AccessDenied",
              "Default deny remains effective");
        result = gateway.execute(
            "return await Promise.all([1,2,3,4].map(() => tools.call('wait',{value:30})));", {},
            context);
        check(result["calls"] == 4 && peak == 2,
              "Async tools respect configured worker concurrency");
        error(
            [&] {
                gateway.execute("await tools.call('write',{}); throw Error('failed after write');",
                                {}, context);
            },
            "CodeModeScriptError");
        check(writes == 1, "A failure never replays or rolls back a completed mutation");
        result = gateway.execute(
            "return ['process','require','std','os','fetch','XMLHttpRequest','WebSocket'].map(k => "
            "typeof globalThis[k]);",
            {}, context);
        for (const auto& type : result["result"])
            check(type == "undefined", "No ambient host APIs");
        gateway.execute("globalThis.saved=42; return true;", {}, context);
        check(gateway.execute("return typeof saved;", {}, context)["result"] == "undefined",
              "Fresh globals per execution");
        error([&] { gateway.execute("return new Promise(()=>{});", {}, context); },
              "CodeModeUnresolvedPromise");
        error(
            [&] { gateway.execute("Promise.reject(Error('unhandled')); return 1;", {}, context); },
            "CodeModeScriptError");
        error(
            [&] {
                gateway.execute("return (()=>{function f(){return f()+1;}return f();})();", {},
                                context);
            },
            "CodeModeScriptError");
        error([&] { gateway.execute("const a={};a.a=a;return a;", {}, context); },
              "CodeModeScriptError");
        error([&] { gateway.execute("this is not valid JavaScript", {}, context); },
              "CodeModeScriptError");
        CodeModeOptions limited;
        limited.cpu_budget = 50ms;
        limited.memory_bytes = 4 * 1024 * 1024;
        CodeModeGateway bounded(registry, limited);
        error([&] { bounded.execute("while(true){}", {}, context); }, "CodeModeCpuLimit");
        error([&] { bounded.execute("for(;;) await Promise.resolve();", {}, context); },
              "CodeModeCpuLimit");
        error([&] { bounded.execute("throw {toString(){while(true){}}};", {}, context); },
              "CodeModeCpuLimit");
        error([&] { bounded.execute("return {toJSON(){while(true){}}};", {}, context); },
              "CodeModeCpuLimit");
        error(
            [&] {
                bounded.execute("const a=[];for(;;) a.push(new Uint8Array(1024*1024));", {},
                                context);
            },
            "CodeModeScriptError");
        check(bounded.execute("return await tools.call('wait',{value:120});", {},
                              context)["result"]["value"] == 120,
              "Native wait does not consume JavaScript CPU budget");
        auto cancelled = context;
        cancelled.cancellation = Cancellation{};
        auto execution = std::async(std::launch::async, [&] {
            error([&] { gateway.execute("while(true){}", {}, cancelled); }, "Cancelled");
        });
        std::this_thread::sleep_for(20ms);
        cancelled.cancellation.cancel();
        execution.get();
        cancelled = context;
        cancelled.cancellation = Cancellation{};
        auto waiting = std::async(std::launch::async, [&] {
            error([&] { gateway.execute("await tools.call('wait',{value:5000});", {}, cancelled); },
                  "Cancelled");
        });
        std::this_thread::sleep_for(20ms);
        cancelled.cancellation.cancel();
        waiting.get();
        check(active == 0, "Cancellation joins cooperative native handlers");
        auto deadline = context;
        deadline.cancellation = Cancellation{};
        deadline.cancellation.deadline = Clock::now() + 20ms;
        error([&] { gateway.execute("while(true){}", {}, deadline); }, "Timeout");
        limited = {};
        limited.source_bytes = 16;
        limited.json_bytes = 256;
        CodeModeGateway transfers(registry, limited);
        error([&] { transfers.execute(std::string(17, ' '), {}, context); }, "InvalidParameters");
        error([&] { transfers.execute("return input;", std::string(300, 'x'), context); },
              "MessageTooLarge");
        error([&] { transfers.execute("return 'x'.repeat(300);", {}, context); },
              "InvalidParameters");
        limited.source_bytes = 1024;
        CodeModeGateway json_limit(registry, limited);
        error([&] { json_limit.execute("return 'x'.repeat(300);", {}, context); },
              "MessageTooLarge");
        limited = {};
        limited.pending_calls = 1;
        CodeModeGateway single(registry, limited);
        error(
            [&] {
                single.execute(
                    "await "
                    "Promise.all([tools.call('wait',{value:10}),tools.call('wait',{value:10})]);",
                    {}, context);
            },
            "CodeModeScriptError");
        limited.gateway.inline_bytes = 128;
        CodeModeGateway spooling(registry, limited);
        auto large = spooling.execute("return 'x'.repeat(1000);", {}, context);
        auto uri = large.at("resource").at("uri").get<std::string>();
        check(spooling.resources()->read(uri, context).contains("contents"),
              "Large result becomes a private resource");
        error([&] { spooling.resources()->read(uri, denied_context); }, "ResourceNotFound");
        auto first = std::async(std::launch::async, [&] {
            return gateway.execute("await tools.call('wait',{value:20}); globalThis.x=1;return x;",
                                   {}, context);
        });
        auto second = std::async(std::launch::async, [&] {
            return gateway.execute("await tools.call('wait',{value:20}); return typeof x;", {},
                                   context);
        });
        check(first.get()["result"] == 1 && second.get()["result"] == "undefined",
              "Concurrent invocations have separate VMs");
        std::atomic_int grep_calls{0};
        registry->add({"logs",
                       "Large native log",
                       {{"type", "object"}},
                       Json::object(),
                       false,
                       [&](const auto&, const auto&) {
                           ++grep_calls;
                           return Json(std::string(20000, 'x') + "\nERROR one\nok\nERROR two\n");
                       }});
        limited = {};
        limited.json_bytes = 8192;
        CodeModeGateway filtered_gateway(registry, limited, resources);
        result = filtered_gateway.execute(R"(
            const first = await tools.call('logs', {}, {grep:{text:'ERROR',limit:1,context_lines:1}});
            const next = resources.grep({uri:first.resource.uri,text:'ERROR',limit:1,context_lines:1,
                                         cursor:first.nextCursor});
            return {lines:[first.matches[0].line,next.matches[0].line],
                    before:next.matches[0].before[0].text};
        )",
                                          {}, context);
        check(result["result"]["lines"] == Json::array({2, 4}) &&
                  result["result"]["before"] == "ok" && result["calls"] == 1 && grep_calls == 1,
              "Embedded result grep filters before the JS transfer limit and pages without replay");
        check(filtered_gateway.execute(R"(
            try { await tools.call('logs',{}, {grep:{text:'x',limit:0}}); }
            catch(e) { return e.code; }
        )",
                                       {}, context)["result"] == "InvalidParameters" &&
                  grep_calls == 1,
              "Code Mode validates grep options before executing a mutation");
        registry->add({"diagnostics.health",
                       "Read diagnostic health",
                       {{"type", "object"}},
                       Json::object(),
                       true,
                       [&](const auto&, const auto&) {
                           ++grep_calls;
                           return Json::object();
                       }});
        result = gateway.execute(R"(
            const groups = tools.search({view:'categories'});
            const selected = tools.search({category:'diagnostics'});
            return {total:groups.total_functions, groups:groups.total_categories,
                    selected:selected.tools.map(t => t.name)};
        )",
                                 {}, context);
        check(result["result"]["total"] == registry->size() && result["result"]["groups"] == 2 &&
                  result["result"]["selected"] == Json::array({"diagnostics.health"}) &&
                  result["calls"] == 0 && grep_calls == 1,
              "Code Mode discovers new categories and filters metadata without executing handlers");
        CodeModeOptions documented;
        DocumentationLink guide_link;
        guide_link.id = "ai";
        guide_link.title = "AI guide";
        guide_link.uri = "app://doc";
        guide_link.kind = "ai";
        guide_link.format = "markdown";
        documented.gateway.documentation.push_back(guide_link);
        CodeModeGateway documented_gateway(registry, documented, resources);
        result = documented_gateway.execute(R"(
            const page = tools.search({view:'documentation',kind:'ai'});
            if (!page.documentation[0].readable) throw Error('unreadable documentation');
            return {format:page.documentation[0].format,
                    text:resources.read(page.documentation[0].uri).contents[0].text};
        )",
                                            {}, context);
        check(result["result"]["format"] == "markdown" && result["result"]["text"] == "hello" &&
                  result["calls"] == 0,
              "Embedded Code Mode discovers documentation metadata and reads only an explicitly "
              "selected resource");
        std::cout << "Embedded Code Mode checks passed on " << platform_id() << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
