#include "test.hpp"
#include <cymcp/resources.hpp>
#include <set>
using namespace cymcp;
namespace {
DocumentationLink link(std::string id, std::string uri, std::string format,
                       std::string kind = "app") {
    DocumentationLink result;
    result.id = std::move(id);
    result.title = "Guide " + result.id;
    result.uri = std::move(uri);
    result.format = std::move(format);
    result.kind = std::move(kind);
    return result;
}
} // namespace
int main() {
    try {
        auto native = std::make_shared<Registry>(Policy::allow_all());
        std::atomic_int calls{0}, reads{0};
        for (int i = 0; i < 5; ++i)
            native->add({"app.operation_" + std::to_string(i),
                         "Application operation",
                         {{"type", "object"}},
                         Json::object(),
                         true,
                         [&](const auto&, const auto&) {
                             ++calls;
                             return Json::object();
                         }});
        ResourceOptions storage;
        storage.chunk_bytes = 13;
        auto resources = std::make_shared<ResourceRegistry>(Policy::allow_all(), storage);
        auto body = std::make_shared<const std::string>(std::string(100, 'x') +
                                                        " DOCUMENT_BODY_NOT_IN_INDEX\né🙂\n");
        Resource guide;
        guide.uri = "app://documentation/ai";
        guide.name = "AI guide";
        guide.mime_type = "text/markdown";
        guide.size = body->size();
        guide.read = [body, &reads](auto offset, auto length, const auto& context) {
            context.cancellation.check();
            ++reads;
            return body->substr(offset, length);
        };
        resources->add(guide);
        ToolGateway disabled(native, {}, resources);
        const auto off_schema = disabled.tools()->describe("cy_tools_search")["inputSchema"];
        check(off_schema["properties"]["view"]["enum"] == Json::array({"tools", "categories"}) &&
                  !off_schema["properties"].contains("kind"),
              "Documentation is absent from the default bootstrap schema");
        expect_error("InvalidParameters", [&] {
            disabled.tools()->invoke("cy_tools_search", {{"view", "documentation"}});
        });
        ToolGatewayOptions options;
        options.page_size = 2;
        options.documentation = {
            link("00-ai", guide.uri, "markdown", "ai"),
            link("01-manual", "file:///D:/My%20App/Documentation/Documentation.html#/fr/overview",
                 "cydoc"),
            link("02-web", "https://example.invalid/manual", "html"),
            link("03-pdf", "https://example.invalid/manual.pdf", "pdf"),
            link("04-schema", "https://example.invalid/openapi.json", "openapi", "ai"),
            link("05-text", "app://documentation/text", "text"),
            link("06-custom", "help+custom://manual/start", "my-custom-format")};
        options.documentation[0].mime_type = "text/markdown";
        options.documentation[0].language = "en";
        options.documentation[0].version = "1.2";
        options.documentation[0].description =
            std::string(300, 'x') + " searchable-description-tail";
        options.documentation[1].mime_type = "text/html";
        options.documentation[1].language = "fr";
        ToolGateway gateway(native, options, resources);
        const auto tools = gateway.tools();
        const auto bootstrap = tools->describe().dump();
        check(tools->size() == 5 && reads == 0 && calls == 0 &&
                  bootstrap.find("example.invalid") == std::string::npos &&
                  bootstrap.find("My%20App") == std::string::npos &&
                  bootstrap.find("DOCUMENT_BODY_NOT_IN_INDEX") == std::string::npos &&
                  bootstrap.find("app://documentation/ai") == std::string::npos,
              "Enabling the index never places link values or document bodies in bootstrap tools");
        Json entries = Json::array();
        std::string cursor;
        do {
            Json args = {{"view", "documentation"}};
            if (!cursor.empty())
                args["cursor"] = cursor;
            auto page = tools->invoke("cy_tools_search", args);
            check(page["total_documents"] == 7 && page["documentation"].size() <= 2 &&
                      !page.contains("tools"),
                  "Documentation metadata is paginated with a full matching total");
            for (const auto& entry : page["documentation"])
                entries.push_back(entry);
            cursor = page.value("nextCursor", std::string());
        } while (!cursor.empty());
        check(entries.size() == 7 && reads == 0 && calls == 0,
              "Listing every documentation format performs no document reads or application calls");
        check(entries[0]["readable"] == true && entries[0]["kind"] == "ai" &&
                  entries[0]["mimeType"] == "text/markdown" && entries[0]["language"] == "en" &&
                  entries[0]["version"] == "1.2" &&
                  entries[0]["description"].get<std::string>().size() <= 240,
              "AI metadata preserves language, MIME and version with a bounded description");
        check(entries[1]["format"] == "cydoc" && entries[1]["readable"] == false &&
                  entries[1]["uri"] == options.documentation[1].uri &&
                  entries[1]["language"] == "fr" && entries[6]["format"] == "my-custom-format",
              "CyDoc routes and custom formats are opaque links, without format-specific parsers");
        auto selected =
            tools->invoke("cy_tools_search", {{"view", "documentation"}, {"kind", "ai"}});
        check(selected["total_documents"] == 2 && selected["documentation"][0]["id"] == "00-ai" &&
                  selected["documentation"][1]["id"] == "04-schema",
              "AI/app role filtering returns only the requested documentation entries");
        selected = tools->invoke("cy_tools_search", {{"view", "documentation"},
                                                     {"query", "SEARCHABLE-DESCRIPTION-TAIL"}});
        check(selected["total_documents"] == 1,
              "Metadata search uses the complete description, not its preview");
        selected = tools->invoke("cy_tools_search", {{"view", "documentation"},
                                                     {"query", "DOCUMENT_BODY_NOT_IN_INDEX"}});
        check(selected["total_documents"] == 0 && reads == 0,
              "Index search never opens or searches documentation bodies");
        auto first = tools->invoke("cy_tools_search", {{"view", "documentation"}});
        for (auto args : {Json{{"view", "documentation"}, {"kind", "ai"}},
                          Json{{"view", "documentation"}, {"query", "guide"}},
                          Json{{"view", "categories"}}, Json::object()}) {
            args["cursor"] = first["nextCursor"];
            expect_error("InvalidParameters", [&] { tools->invoke("cy_tools_search", args); });
        }
        ToolGateway other(native, options, resources);
        expect_error("InvalidParameters", [&] {
            other.tools()->invoke("cy_tools_search",
                                  {{"view", "documentation"}, {"cursor", first["nextCursor"]}});
        });
        for (const auto& args : {Json{{"view", "documentation"}, {"category", "app"}},
                                 Json{{"view", "tools"}, {"kind", "ai"}},
                                 Json{{"view", "documentation"}, {"kind", "robot"}}})
            expect_error("InvalidParameters", [&] { tools->invoke("cy_tools_search", args); });
        CallContext stopped;
        stopped.cancellation.cancel();
        expect_error("Cancelled", [&] {
            tools->invoke("cy_tools_search", {{"view", "documentation"}}, stopped);
        });
        auto denied_resources = std::make_shared<ResourceRegistry>();
        denied_resources->add(guide);
        ToolGateway denied(native, options, denied_resources);
        check(denied.tools()->invoke("cy_tools_search",
                                     {{"view", "documentation"},
                                      {"kind", "ai"}})["documentation"][0]["readable"] == false &&
                  reads == 0,
              "Readability honors the resource policy without invoking its reader");
        expect_error("AccessDenied",
                     [&] { denied.tools()->invoke("cy_resources_read", {{"uri", guide.uri}}); });
        auto manifest = tools->invoke("cy_resources_read", {{"uri", guide.uri}});
        check(reads == 0,
              "An explicitly requested large document still starts with a content-free manifest");
        const auto first_uri =
            parse_json(manifest["contents"][0]["text"].get<std::string>())["firstUri"];
        auto part = tools->invoke("cy_resources_read", {{"uri", first_uri}});
        check(reads == 1 && part["contents"][0]["text"].get<std::string>().size() <= 13,
              "Document content is read only after an explicit bounded chunk request");
        for (const auto* uri :
             {"", "relative/manual.html", "javascript:alert(1)", "data:text/plain,embedded-body",
              "https://example.invalid/\nmanual", "file:///D:\\manual.html"}) {
            auto invalid = options;
            invalid.documentation[0].uri = uri;
            expect_error("InvalidOptions", [&] { ToolGateway rejected(native, invalid); });
        }
        auto invalid = options;
        invalid.documentation.push_back(invalid.documentation.front());
        expect_error("InvalidOptions", [&] { ToolGateway rejected(native, invalid); });
        invalid = options;
        invalid.documentation[0].title = std::string(1, char(255));
        expect_error("InvalidOptions", [&] { ToolGateway rejected(native, invalid); });
        invalid = options;
        invalid.documentation[0].kind = "robot";
        expect_error("InvalidOptions", [&] { ToolGateway rejected(native, invalid); });
        check(calls == 0, "Documentation discovery never invokes an application operation");
        std::cout << checks << " optional documentation-index checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
