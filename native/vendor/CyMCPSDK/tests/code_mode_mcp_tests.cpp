#include "../examples/chat_app/commands.hpp"
#include "test.hpp"
using namespace cymcp;
int main() {
    try {
        chat_example::Commands commands;
        const Json documentation_config = {
            {"enabled", true},
            {"entries",
             Json::array(
                 {{{"id", "ai"},
                   {"title", "Agent guide"},
                   {"kind", "ai"},
                   {"format", "markdown"},
                   {"uri", "file:///D:/MyApp/Documentation/DocAI.md"}},
                  {{"id", "manual"},
                   {"title", "Application manual"},
                   {"kind", "app"},
                   {"format", "cydoc"},
                   {"uri", "file:///D:/MyApp/Documentation/Documentation.html#/fr/overview"}}})}};
        commands.configure_documentation(
            chat_example::documentation_from_config(documentation_config));
        check(commands.ai_registry()->size() == 5,
              "Opt-in documentation selects the discoverable gateway even without deferred tools");
        commands.code_mode(true);
        commands.configure_services({}, false);
        commands.allow_changes(true);
        commands.deferred_tools(true);
        auto exposed = commands.ai_registry();
        check(exposed->size() == 6, "Chat Lab Code Mode takes precedence over deferred tools");
        McpServer mcp(*exposed);
        auto initialized =
            mcp.handle({{"jsonrpc", "2.0"},
                        {"id", 0},
                        {"method", "initialize"},
                        {"params",
                         {{"protocolVersion", "2025-11-25"},
                          {"capabilities", Json::object()},
                          {"clientInfo", {{"name", "Code Mode test"}, {"version", "1"}}}}}});
        check(initialized.contains("result"), "MCP session initializes");
        check(initialized.dump().find("MyApp") == std::string::npos &&
                  exposed->describe().dump().find("MyApp") == std::string::npos,
              "MCP startup never embeds the configured documentation index");
        auto docs = exposed->invoke(
            "cy_tools_execute",
            {{"code", "return tools.search({view:'documentation',kind:'ai'}).documentation[0];"}});
        check(docs["result"]["uri"] == "file:///D:/MyApp/Documentation/DocAI.md" &&
                  docs["result"]["readable"] == false && docs["calls"] == 0,
              "Code Mode retains documentation across Chat Lab service reconfiguration without "
              "reading it");
        auto reply =
            mcp.handle({{"jsonrpc", "2.0"},
                        {"id", 1},
                        {"method", "tools/call"},
                        {"params", {{"name", "cy_tools_execute"}, {"arguments", {{"code", R"(
                await tools.call('set_counter',{value:42});
                return (await tools.call('get_counter',{})).value;
            )"}}}}}});
        check(reply.at("result").at("structuredContent").at("result") == 42,
              "MCP executes the embedded script against real Chat Lab tools");
        check(commands.snapshot()["writes"] == 1, "MCP executes the mutation once");
        commands.allow_changes(false);
        auto denied = exposed->invoke(
            "cy_tools_execute",
            {{"code", "try{await tools.call('set_counter',{value:7});}catch(e){return e.code;}"}});
        check(denied["result"] == "AccessDenied" && commands.snapshot()["writes"] == 1,
              "Chat Lab controlled access remains effective through Code Mode");
        commands.code_mode(false);
        check(commands.ai_registry()->size() == 5,
              "Disabling Code Mode restores the selected discovery gateway");
        commands.deferred_tools(false);
        check(commands.ai_registry()->invoke("cy_tools_search",
                                             {{"view", "documentation"}})["total_documents"] == 2,
              "Documentation remains discoverable without Code Mode");
        auto invalid = chat_example::documentation_from_config(documentation_config);
        invalid.push_back(invalid.front());
        expect_error("InvalidOptions", [&] { commands.configure_documentation(invalid); });
        check(commands.ai_registry()->invoke("cy_tools_search",
                                             {{"view", "documentation"}})["total_documents"] == 2,
              "Invalid documentation reconfiguration preserves the previous working index");
        for (const auto& bad : {Json(true), Json{{"enabled", true}},
                                Json{{"entries", Json::array()}}, Json{{"entries", {1, 2}}}})
            expect_error("InvalidOptions", [&] { chat_example::documentation_from_config(bad); });
        commands.configure_documentation(
            chat_example::documentation_from_config({{"enabled", false}}));
        check(commands.ai_registry()->size() == 2,
              "Disabling optional documentation restores direct command exposure");
        std::cout << checks << " embedded MCP/Chat Lab checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
