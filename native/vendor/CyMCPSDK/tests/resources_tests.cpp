#include "test.hpp"
#include <cymcp/resources.hpp>
#include <set>
using namespace cymcp;
using namespace std::chrono_literals;
namespace {
Resource text_resource(std::string uri, std::string text, std::atomic_int* reads = nullptr) {
    auto data = std::make_shared<const std::string>(std::move(text));
    Resource resource;
    resource.uri = std::move(uri);
    resource.name = "Text snapshot";
    resource.size = data->size();
    resource.read = [data, reads](auto offset, auto length, const auto& context) {
        context.cancellation.check();
        if (reads)
            ++*reads;
        return data->substr(offset, length);
    };
    return resource;
}
std::string full(ResourceRegistry& registry, std::string uri, const CallContext& context = {}) {
    auto first = registry.read(uri, context);
    if (first.at("contents")[0].at("mimeType") == "application/json") {
        const auto parsed = parse_json(first.at("contents")[0].at("text").get<std::string>());
        if (parsed.is_object() && parsed.contains("firstUri"))
            uri = parsed.at("firstUri");
    }
    std::string output;
    for (int n = 0; n < 100000; ++n) {
        auto part = registry.read(uri, context);
        output += part.at("contents")[0].at("text").get<std::string>();
        const auto& page = part.at("_meta").at("com.cymcp/chunk");
        if (page.at("eof").get<bool>())
            return output;
        uri = page.at("nextUri");
    }
    throw std::runtime_error("Resource pagination did not terminate");
}
Operation operation(std::string name, std::atomic_int& calls) {
    return {std::move(name),
            "Searchable application operation " + std::string(600, 'd'),
            {{"type", "object"},
             {"properties", {{"value", {{"type", "integer"}}}}},
             {"required", {"value"}},
             {"additionalProperties", false}},
            {{"type", "object"}},
            false,
            [&calls](const Json& args, const CallContext&) {
                ++calls;
                return args;
            }};
}
void category_discovery() {
    std::atomic_int calls{0};
    auto target = std::make_shared<Registry>(Policy::allow_all());
    for (const auto* name :
         {"ping", "single", ".hidden", "general.help", "inventory.list", "inventory.stock.get",
          "inventory_admin.list", "Diagnostics.read", "diagnostics.read", "pricing.rule"})
        target->add(operation(name, calls));
    ToolGatewayOptions options;
    options.page_size = 2;
    ToolGateway gateway(target, options);
    auto tools = gateway.tools();
    Json counts = Json::object();
    std::string cursor;
    do {
        Json args = {{"view", "categories"}};
        if (!cursor.empty())
            args["cursor"] = cursor;
        auto page = tools->invoke("cy_tools_search", args);
        check(page["categories"].size() <= 2 && page["total_functions"] == 10 &&
                  page["total_categories"] == 6 && !page.contains("tools"),
              "Category pages expose bounded names/counts and totals for the whole matching set");
        for (const auto& category : page["categories"]) {
            check(!counts.contains(category["name"]), "Category pages do not repeat groups");
            counts[category["name"].get<std::string>()] = category["functions"];
        }
        cursor = page.value("nextCursor", std::string());
    } while (!cursor.empty());
    check(
        counts == Json({{"general", 4},
                        {"inventory", 2},
                        {"inventory_admin", 1},
                        {"Diagnostics", 1},
                        {"diagnostics", 1},
                        {"pricing", 1}}) &&
            calls == 0,
        "Prefix grouping handles nested names, unprefixed names, leading dots and case distinctly");
    auto selected = tools->invoke("cy_tools_search", {{"category", "inventory"}});
    check(selected["tools"].size() == 2, "Exact category filter finds the requested functions");
    for (const auto& item : selected["tools"])
        check(item["category"] == "inventory" &&
                  item["name"].get<std::string>().starts_with("inventory.") &&
                  !item.contains("inputSchema"),
              "Category filtering respects the prefix boundary and omits complete schemas");
    selected = tools->invoke(
        "cy_tools_search", {{"view", "categories"}, {"category", "inventory"}, {"query", "STOCK"}});
    check(selected["categories"] == Json::array({{{"name", "inventory"}, {"functions", 1}}}) &&
              selected["total_functions"] == 1 && selected["total_categories"] == 1,
          "Category counts apply the same case-insensitive query and exact group filter as tools");
    selected = tools->invoke("cy_tools_search", {{"view", "categories"}, {"category", "missing"}});
    check(selected["categories"].empty() && selected["total_functions"] == 0 &&
              selected["total_categories"] == 0,
          "Unknown categories return an empty result without exposing other groups");
    auto first = tools->invoke("cy_tools_search", {{"view", "categories"}});
    for (auto args : {Json::object(), Json{{"view", "categories"}, {"query", "read"}},
                      Json{{"view", "categories"}, {"category", "inventory"}}}) {
        args["cursor"] = first["nextCursor"];
        expect_error("InvalidParameters", [&] { tools->invoke("cy_tools_search", args); });
    }
    auto general = tools->invoke("cy_tools_search", {{"category", "general"}});
    expect_error("InvalidParameters", [&] {
        tools->invoke("cy_tools_search",
                      {{"category", "inventory"}, {"cursor", general["nextCursor"]}});
    });
    for (const auto& args : {Json{{"view", "unknown"}}, Json{{"category", ""}},
                             Json{{"category", std::string(129, 'x')}}})
        expect_error("InvalidParameters", [&] { tools->invoke("cy_tools_search", args); });
    target->add(operation("pricing.extra", calls));
    expect_error("InvalidParameters", [&] {
        tools->invoke("cy_tools_search", {{"view", "categories"}, {"cursor", first["nextCursor"]}});
    });
    selected = tools->invoke("cy_tools_search", {{"view", "categories"}, {"category", "pricing"}});
    check(selected["total_functions"] == 2, "Adding a function refreshes category counts");
    target->remove("pricing.extra");
    target->remove("pricing.rule");
    check(tools->invoke("cy_tools_search", {{"view", "categories"}})["total_categories"] == 5,
          "Removing the last function removes its category from the next snapshot");
    ToolGateway empty(std::make_shared<Registry>());
    selected = empty.tools()->invoke("cy_tools_search", {{"view", "categories"}});
    check(selected["categories"].empty() && selected["total_functions"] == 0 &&
              selected["total_categories"] == 0,
          "An empty registry has zero categories and functions");
    CallContext stopped;
    stopped.cancellation.cancel();
    expect_error("Cancelled",
                 [&] { tools->invoke("cy_tools_search", {{"view", "categories"}}, stopped); });
    check(calls == 0, "Category discovery never executes application handlers");

    auto large = std::make_shared<Registry>(Policy::allow_all());
    for (int i = 0; i < 10000; ++i)
        large->add(operation("group" + std::to_string(i % 100) + ".op" + std::to_string(i), calls));
    options.page_size = 7;
    ToolGateway large_gateway(large, options);
    counts = Json::object();
    cursor.clear();
    do {
        Json args = {{"view", "categories"}};
        if (!cursor.empty())
            args["cursor"] = cursor;
        auto page = large_gateway.tools()->invoke("cy_tools_search", args);
        check(page["total_functions"] == 10000 && page["total_categories"] == 100 &&
                  page["categories"].size() <= 7 && page.dump().size() < 1024,
              "Ten thousand functions produce bounded category pages with exact global counts");
        for (const auto& category : page["categories"])
            counts[category["name"].get<std::string>()] = category["functions"];
        cursor = page.value("nextCursor", std::string());
    } while (!cursor.empty());
    check(counts.size() == 100, "All categories of a ten-thousand-function API are discoverable");
    for (const auto& value : counts)
        check(value == 100, "Every large-catalogue category has the exact function count");
    std::set<std::string> names;
    do {
        Json args = {{"category", "group42"}};
        if (!cursor.empty())
            args["cursor"] = cursor;
        auto page = large_gateway.tools()->invoke("cy_tools_search", args);
        for (const auto& item : page["tools"])
            names.insert(item.at("name"));
        cursor = page.value("nextCursor", std::string());
    } while (!cursor.empty());
    check(names.size() == 100 && calls == 0,
          "Category-filtered pagination reaches all functions without running them");
}
} // namespace
int main() {
    try {
        ResourceOptions options;
        options.chunk_bytes = 13;
        ResourceRegistry registry(Policy::allow_all(), options);
        std::atomic_int reads{0};
        std::string utf8;
        for (int n = 0; n < 80; ++n)
            utf8 += "é🙂中文 ligne\n";
        registry.add(text_resource("app://document", utf8, &reads));
        check(registry.list()["resources"].size() == 1 && reads == 0,
              "Resource discovery does not load contents");
        auto manifest = registry.read("app://document");
        check(reads == 0 && manifest.dump().size() < 1024,
              "Large resource reads return a small manifest without loading the body");
        check(full(registry, "app://document") == utf8 && reads > 0,
              "UTF-8 resource chunks reconstruct every byte across character boundaries");
        auto old = parse_json(manifest["contents"][0]["text"]).at("firstUri").get<std::string>();
        registry.replace(text_resource("app://document", "new"));
        expect_error("ResourceNotFound", [&] { registry.read(old); });
        check(full(registry, "app://document") == "new",
              "Replacement invalidates old snapshot handles");
        Resource binary;
        binary.uri = "app://binary";
        binary.name = "Binary";
        binary.binary = true;
        binary.mime_type = "application/octet-stream";
        binary.size = 3;
        binary.read = [](auto offset, auto length, const auto&) {
            return std::string("\0\xff\2", 3).substr(offset, length);
        };
        registry.add(binary);
        check(registry.read("app://binary")["contents"][0]["blob"] == "AP8C",
              "Binary resources use standard base64 contents");
        ResourceRegistry denied;
        denied.add(text_resource("app://secret", "secret"));
        expect_error("AccessDenied", [&] { denied.read("app://secret"); });
        Cancellation stopped;
        stopped.cancel();
        CallContext cancelled;
        cancelled.cancellation = stopped;
        expect_error("Cancelled", [&] { registry.read("app://document", cancelled); });
        auto malformed = text_resource("app://bad", "text");
        malformed.read = [](auto, auto, const auto&) { return std::string(); };
        registry.add(malformed);
        expect_error("ResourceChanged", [&] { registry.read("app://bad"); });
        registry.remove("app://bad");

        ResourceOptions retention;
        retention.max_stored_bytes = 80;
        retention.max_stored_results = 2;
        retention.result_ttl = 30ms;
        ResourceRegistry retained(Policy::allow_all(), retention);
        CallContext alice;
        alice.principal = "alice";
        CallContext bob;
        bob.principal = "bob";
        const auto handle =
            retained.store(std::string(40, 'a'), "text/plain", alice).at("uri").get<std::string>();
        expect_error("ResourceNotFound", [&] { retained.read(handle, bob); });
        check(retained.list()["resources"].empty(),
              "Private result handles never leak into the global resource list");
        retained.store(std::string(40, 'b'), "text/plain", alice);
        retained.store(std::string(40, 'c'), "text/plain", alice);
        check(retained.stored_bytes() == 80, "Retained result memory and entry counts are bounded");
        expect_error("ResourceNotFound", [&] { retained.read(handle, alice); });
        std::this_thread::sleep_for(40ms);
        check(retained.stored_bytes() == 0, "Expired result storage is reclaimed");

        auto target = std::make_shared<Registry>(Policy::allow_all());
        std::atomic_int calls{0};
        for (int n = 0; n < 100; ++n)
            target->add(operation("app.command_" + std::to_string(n), calls));
        auto snapshot = target->catalogue();
        check(snapshot == target->catalogue(), "Registry caches immutable descriptions");
        ToolGatewayOptions gateway_options;
        gateway_options.page_size = 7;
        gateway_options.inline_bytes = 128;
        gateway_options.resources.chunk_bytes = 32;
        ToolGateway gateway(target, gateway_options);
        auto tools = gateway.tools();
        check(tools->describe().size() == 5, "Compact discovery keeps five small bootstrap tools");
        check(tools->describe().dump().size() * 5 < target->describe().dump().size(),
              "Compact definitions reduce wire bytes for large application catalogues");
        std::cout << "Tool catalogue bytes: full=" << target->describe().dump().size()
                  << ", compact=" << tools->describe().dump().size() << '\n';
        std::set<std::string> names;
        std::string cursor;
        Json page;
        do {
            Json args = Json::object();
            if (!cursor.empty())
                args["cursor"] = cursor;
            page = tools->invoke("cy_tools_search", args);
            for (const auto& item : page["tools"]) {
                check(!item.contains("inputSchema"), "Search results omit heavy schemas");
                names.insert(item.at("name"));
            }
            cursor = page.value("nextCursor", std::string());
        } while (!cursor.empty());
        check(names.size() == 100 && calls == 0,
              "Every application operation remains discoverable without executing it");
        auto descriptor = tools->invoke("cy_tools_describe", {{"name", "app.command_17"}});
        check(descriptor.at("inputSchema").at("required")[0] == "value",
              "One full schema is loaded on demand");
        check(tools->invoke("cy_tools_call", {{"name", "app.command_17"},
                                              {"arguments", {{"value", 42}}}})["value"] == 42 &&
                  calls == 1,
              "Lazy invocation reaches the exact original operation once");
        expect_error("InvalidParameters", [&] {
            tools->invoke("cy_tools_call",
                          {{"name", "app.command_17"}, {"arguments", {{"value", "bad"}}}});
        });
        auto first = tools->invoke("cy_tools_search", Json::object());
        target->replace(operation("app.command_17", calls));
        expect_error("InvalidParameters", [&] {
            tools->invoke("cy_tools_search", {{"cursor", first.at("nextCursor")}});
        });
        target->remove("app.command_17");
        check(snapshot->size() == 100 && target->catalogue()->size() == 99,
              "Registry changes invalidate cached catalogues while preserving older snapshots");
        auto restricted = std::make_shared<Registry>();
        restricted->add(operation("write", calls));
        ToolGateway guard(restricted);
        expect_error("AccessDenied", [&] {
            guard.tools()->invoke("cy_tools_call",
                                  {{"name", "write"}, {"arguments", {{"value", 1}}}});
        });
        target->add({"large",
                     "Large output",
                     {{"type", "object"}},
                     {{"type", "object"}},
                     true,
                     [&](const auto&, const auto&) {
                         ++calls;
                         return Json{{"text", utf8 + utf8}};
                     }});
        auto large = tools->invoke("cy_tools_call", {{"name", "large"}});
        auto uri = large.at("resource").at("uri").get<std::string>();
        check(large.dump().size() < 1024 &&
                  parse_json(full(*gateway.resources(), uri))["text"] == utf8 + utf8,
              "Large tool output remains complete behind a small resource handle");
        auto tiny = gateway_options;
        tiny.resources.max_stored_bytes = 64;
        ToolGateway fallback(target, tiny);
        const auto before = calls.load();
        check(fallback.tools()->invoke("cy_tools_call", {{"name", "large"}})["text"] ==
                      utf8 + utf8 &&
                  calls == before + 1,
              "An oversized retained result stays complete inline without executing twice");
        check(compact_tools(target)->describe().size() == 5,
              "Large provider tool sets select compact discovery automatically");
        auto small = std::make_shared<Registry>(Policy::allow_all());
        small->add(operation("small", calls));
        check(compact_tools(small) == small, "Small existing provider registries remain unchanged");
        std::string lines;
        for (int n = 0; n < 120; ++n)
            lines += "line " + std::to_string(n) + " Needle é🙂\n";
        registry.add(text_resource("app://grep", lines));
        std::size_t matches = 0;
        cursor.clear();
        do {
            auto found = registry.grep("needle", true, cursor);
            matches += found["matches"].size();
            for (const auto& hit : found["matches"])
                check(registry.read(hit.at("readUri"))["contents"].size() == 1,
                      "Grep matches link to readable source ranges");
            cursor = found.value("nextCursor", std::string());
        } while (!cursor.empty());
        check(matches == 120,
              "Native resource grep streams paged text and returns each matching line once");
        // Tiny chunks exercise matches, UTF-8 and context across all block boundaries.
        ResourceGrepOptions query;
        query.text = "needle";
        query.ignore_case = true;
        query.limit = 1;
        query.context_lines = 2;
        query.uri =
            registry.store("before\r\nNeedle é🙂\r\nneedle two\nlast Needle", "text/plain", alice)
                .at("uri")
                .get<std::string>();
        const auto private_uri = query.uri;
        std::vector<Json> hits;
        do {
            auto found = registry.grep(query, alice);
            check(found["matches"].size() <= 1, "Grep respects the requested page size");
            for (const auto& hit : found["matches"])
                hits.push_back(hit);
            query.cursor = found.value("nextCursor", std::string());
            if (!query.cursor.empty()) {
                auto changed = query;
                changed.context_lines = 1;
                expect_error("SearchExpired", [&] { registry.grep(changed, alice); });
                expect_error("SearchExpired", [&] { registry.grep(query, bob); });
            }
        } while (!query.cursor.empty());
        check(hits.size() == 3 && hits[0]["line"] == 2 && hits[1]["line"] == 3 &&
                  hits[2]["line"] == 4 && hits[0]["text"] == "Needle é🙂" &&
                  hits[0]["before"][0]["text"] == "before" && hits[0]["after"].size() == 2 &&
                  hits[2]["after"].empty() && hits[2]["before"].size() == 2,
              "Private grep preserves ordered context, CRLF and an unterminated final line");
        expect_error("ResourceNotFound", [&] { registry.grep(query, bob); });
        check(registry.grep("last Needle")["matches"].empty(),
              "Global grep never searches private retained results");
        query.uri = "app://document";
        query.text = "new";
        expect_error("AccessDenied", [&] {
            ResourceGrepOptions blocked;
            blocked.text = "secret";
            blocked.uri = "app://secret";
            denied.grep(blocked);
        });
        expect_error("Cancelled", [&] { registry.grep(query, cancelled); });

        std::string long_line(100000, 'x');
        long_line += "é🙂Needle at end";
        query = {};
        query.text = "🙂Needle";
        query.uri = registry.store(long_line, "text/plain", alice).at("uri");
        auto long_hit = registry.grep(query, alice).at("matches").at(0);
        check(long_hit["byteOffset"] == 100002 && long_hit["lineBytes"] == long_line.size() &&
                  long_hit["truncated"] == true &&
                  long_hit["text"].get<std::string>().size() <= 512 &&
                  long_hit["text"].get<std::string>().find("🙂Needle") != std::string::npos &&
                  !long_hit.dump().empty(),
              "Long-line grep stays bounded and returns valid UTF-8 around a cross-chunk match");

        std::atomic_int log_calls{0};
        target->add({"logs",
                     "Return log lines",
                     {{"type", "object"}},
                     Json::object(),
                     false,
                     [&](const auto&, const auto&) {
                         ++log_calls;
                         return Json("ok\nERROR first\nok\nerror second\nend\n");
                     }});
        Json filter = {
            {"text", "error"}, {"ignore_case", true}, {"limit", 1}, {"context_lines", 1}};
        auto filtered = tools->invoke("cy_tools_call", {{"name", "logs"}, {"grep", filter}}, alice);
        check(filtered["matches"].size() == 1 && filtered["matches"][0]["line"] == 2 &&
                  filtered["matches"][0]["after"][0]["text"] == "ok" && log_calls == 1,
              "A command can return only relevant lines and context in its first response");
        filter["uri"] = filtered["resource"]["uri"];
        filter["cursor"] = filtered["nextCursor"];
        auto next = tools->invoke("cy_resources_grep", filter, alice);
        check(next["matches"][0]["line"] == 4 && log_calls == 1 &&
                  full(*gateway.resources(), filtered["resource"]["uri"], alice) ==
                      "ok\nERROR first\nok\nerror second\nend\n",
              "Paging a filtered command preserves the full result without rerunning a write");
        for (const auto& invalid :
             {Json{{"text", ""}}, Json{{"text", "a\nb"}}, Json{{"text", "x"}, {"limit", 0}},
              Json{{"text", "x"}, {"context_lines", 6}}, Json{{"text", "x"}, {"uri", private_uri}}})
            expect_error("InvalidParameters", [&] {
                tools->invoke("cy_tools_call", {{"name", "logs"}, {"grep", invalid}}, alice);
            });
        check(log_calls == 1, "Invalid grep options are rejected before any side effect");
        expect_error("ResultFilterFailed", [&] {
            fallback.tools()->invoke("cy_tools_call",
                                     {{"name", "large"}, {"grep", {{"text", "ligne"}}}});
        });
        check(calls == before + 2, "Storage failure never replays a filtered native operation");

        Json rows = Json::array();
        for (int i = 0; i < 10000; ++i)
            rows.push_back(
                {{"id", i}, {"description", i % 1000 ? "ordinary entry" : "critical entry"}});
        query = {};
        query.text = "critical";
        query.context_lines = 1;
        auto selected = registry.grep_result(rows, query, alice);
        check(selected["complete"] == true && selected["matches"].size() == 10 &&
                  selected.dump().size() * 10 < rows.dump().size() &&
                  parse_json(full(registry, selected["resource"]["uri"], alice)) == rows,
              "Grep selects relevant pretty-JSON lines from 10,000 entries and retains every row");
        ResourceOptions expiring_options;
        expiring_options.result_ttl = 20ms;
        ResourceRegistry expiring(Policy::allow_all(), expiring_options);
        query = {};
        query.text = "x";
        query.limit = 1;
        query.uri = expiring.store("x\nx\nx\n", "text/plain", alice).at("uri");
        query.cursor = expiring.grep(query, alice).at("nextCursor");
        std::this_thread::sleep_for(30ms);
        expect_error("ResourceNotFound", [&] { expiring.grep(query, alice); });
        category_discovery();
        std::cout << checks << " resource and on-demand tool checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
