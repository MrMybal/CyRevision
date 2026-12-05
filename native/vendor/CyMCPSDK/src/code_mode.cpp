#include <algorithm>
#include <cymcp/code_mode.hpp>
#include <cymcp/insight.hpp>
#include <cymcp/performance.hpp>
#include <quickjs.h>

namespace cymcp {
namespace {
struct Outcome {
    Json value;
    std::string code, message;
};
struct Value {
    JSContext* context;
    JSValue value;
    Value(JSContext* c, JSValue v) : context(c), value(v) {}
    ~Value() {
        JS_FreeValue(context, value);
    }
    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;
};
struct Engine {
    std::shared_ptr<const Registry> target, discovery;
    CodeModeOptions options;
    CallContext context;
    JSRuntime* runtime = nullptr;
    JSContext* js = nullptr;
    std::unique_ptr<Executor> executor;
    struct Pending {
        JSValue resolve, reject;
        std::future<Outcome> future;
    };
    std::vector<Pending> pending;
    struct Rejection {
        JSValue promise, reason;
    };
    std::vector<Rejection> unhandled;
    bool rejection_overflow = false, cpu_exceeded = false;
    std::size_t completed = 0;
    Clock::duration cpu_used{};
    Clock::time_point slice_start{};
    unsigned js_depth = 0;

    struct Slice {
        Engine& owner;
        explicit Slice(Engine& e) : owner(e) {
            if (!e.js_depth++)
                e.slice_start = Clock::now();
        }
        ~Slice() {
            if (!--owner.js_depth)
                owner.cpu_used += Clock::now() - owner.slice_start;
        }
    };
    Engine(std::shared_ptr<const Registry> t, std::shared_ptr<const Registry> d, CodeModeOptions o,
           const CallContext& c)
        : target(std::move(t)), discovery(std::move(d)), options(std::move(o)), context(c) {
        context.cancellation = c.cancellation.child();
        pending.reserve(options.pending_calls);
        unhandled.reserve(options.pending_calls);
        runtime = JS_NewRuntime();
        if (!runtime)
            throw Error("CodeModeMemoryLimit", "Cannot allocate JavaScript runtime");
        JS_SetMemoryLimit(runtime, options.memory_bytes);
        JS_SetMaxStackSize(runtime, options.stack_bytes);
        JS_SetCanBlock(runtime, false);
        JS_SetInterruptHandler(runtime, interrupt, this);
        JS_SetHostPromiseRejectionTracker(runtime, rejection, this);
        js = JS_NewContext(runtime);
        if (!js) {
            JS_FreeRuntime(runtime);
            runtime = nullptr;
            throw Error("CodeModeMemoryLimit", "Cannot allocate JavaScript context");
        }
        JS_SetContextOpaque(js, this);
    }
    ~Engine() {
        context.cancellation.cancel();
        executor.reset(); // join native producers before releasing VM-owned values
        for (auto& p : pending) {
            JS_FreeValue(js, p.resolve);
            JS_FreeValue(js, p.reject);
        }
        for (auto& r : unhandled) {
            JS_FreeValue(js, r.promise);
            JS_FreeValue(js, r.reason);
        }
        JS_FreeContext(js);
        JS_FreeRuntime(runtime);
    }
    static int interrupt(JSContext*, void* opaque) {
        auto& e = *static_cast<Engine*>(opaque);
        if (e.context.cancellation.cancelled() || Clock::now() >= e.context.cancellation.deadline ||
            e.rejection_overflow)
            return 1;
        if (e.cpu_used + (e.js_depth ? Clock::now() - e.slice_start : Clock::duration{}) >=
            e.options.cpu_budget) {
            e.cpu_exceeded = true;
            return 1;
        }
        return 0;
    }
    static void rejection(JSContext* ctx, JSValueConst promise, JSValueConst reason, bool handled,
                          void* opaque) {
        auto& e = *static_cast<Engine*>(opaque);
        try {
            const auto found =
                std::find_if(e.unhandled.begin(), e.unhandled.end(), [&](const auto& r) {
                    return JS_VALUE_GET_PTR(r.promise) == JS_VALUE_GET_PTR(promise);
                });
            if (handled) {
                if (found != e.unhandled.end()) {
                    JS_FreeValue(ctx, found->promise);
                    JS_FreeValue(ctx, found->reason);
                    e.unhandled.erase(found);
                }
            } else if (found == e.unhandled.end()) {
                if (e.unhandled.size() == e.options.pending_calls) {
                    e.rejection_overflow = true;
                    return;
                }
                e.unhandled.push_back({JS_DupValue(ctx, promise), JS_DupValue(ctx, reason)});
            }
        } catch (...) {
            e.rejection_overflow = true;
        }
    }
    void check() {
        context.cancellation.check();
        if (cpu_used + (js_depth ? Clock::now() - slice_start : Clock::duration{}) >=
            options.cpu_budget)
            cpu_exceeded = true;
        if (cpu_exceeded)
            throw Error("CodeModeCpuLimit", "JavaScript CPU budget exceeded");
        if (rejection_overflow)
            throw Error("CodeModeLimit", "Too many unhandled JavaScript rejections");
    }
    std::string text(JSValueConst value) {
        size_t length = 0;
        const char* data = JS_ToCStringLen(js, &length, value);
        if (!data)
            throw Error("CodeModeScriptError", "Cannot convert JavaScript text");
        try {
            if (length > options.json_bytes)
                throw Error("MessageTooLarge", "JavaScript text exceeds the transfer guard");
            std::string result(data, length);
            JS_FreeCString(js, data);
            return result;
        } catch (...) {
            JS_FreeCString(js, data);
            throw;
        }
    }
    [[noreturn]] void fail(JSValueConst error) {
        check();
        // Never invoke an untrusted Error.toString/getter outside a measured JS slice.
        std::string detail;
        try {
            Slice slice(*this);
            detail = text(error);
        } catch (...) {
            check();
            throw;
        }
        check();
        throw Error("CodeModeScriptError", redact_error_message(detail) + " (" +
                                               std::to_string(completed) +
                                               " native calls completed; no automatic replay)");
    }
    void checked(JSValue value) {
        if (!JS_IsException(value))
            return;
        Value exception(js, JS_GetException(js));
        fail(exception.value);
    }
    Json from_js(JSValueConst value) {
        if (JS_IsUndefined(value))
            return nullptr;
        Value encoded(js, JS_JSONStringify(js, value, JS_UNDEFINED, JS_UNDEFINED));
        checked(encoded.value);
        if (JS_IsUndefined(encoded.value))
            throw Error("CodeModeScriptError", "A JSON-serializable value is required");
        return parse_json(text(encoded.value), options.json_bytes);
    }
    JSValue to_js(const Json& value) {
        if (serialized_size(value) > options.json_bytes)
            throw Error("CodeModeResultTooLarge",
                        "Tool JSON exceeds the configured transfer guard");
        const auto data = value.dump();
        return JS_ParseJSON(js, data.data(), data.size(), "<tool-result>");
    }
    JSValue api(const char* function_name, JSCFunction* function) {
        return JS_NewCFunction(js, function, function_name, 2);
    }
    void set_text(JSValueConst object, const char* name, const std::string& value) {
        auto string = JS_NewStringLen(js, value.data(), value.size());
        checked(string);
        if (JS_SetPropertyStr(js, object, name, string) < 0)
            checked(JS_EXCEPTION);
    }
    static JSValue bridge(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) noexcept {
        CYMCP_INSIGHT_SCOPE("CyMCP.CodeMode/tools.call");
        auto& e = *static_cast<Engine*>(JS_GetContextOpaque(ctx));
        try {
            e.check();
            if (argc < 1 || !JS_IsString(argv[0]))
                return JS_ThrowTypeError(ctx, "tools.call requires a tool name");
            if (e.pending.size() >= e.options.pending_calls)
                return JS_ThrowRangeError(ctx, "Too many pending tool calls");
            auto name = e.text(argv[0]);
            if (name == "cy_tools_execute")
                return JS_ThrowTypeError(ctx, "Recursive Code Mode execution is unavailable");
            Json arguments = argc > 1 ? e.from_js(argv[1]) : Json::object();
            if (!arguments.is_object())
                return JS_ThrowTypeError(ctx, "Tool arguments must be a JSON object");
            // Optional third argument uses the same validated gateway filter as MCP calls.
            Json request;
            const bool filtered = argc > 2 && !JS_IsUndefined(argv[2]);
            if (filtered) {
                request = e.from_js(argv[2]);
                if (!request.is_object() || request.size() != 1 || !request.contains("grep"))
                    return JS_ThrowTypeError(ctx, "Tool options must contain only grep");
                request["name"] = name;
                request["arguments"] = arguments;
            }
            JSValue callbacks[2];
            JSValue promise = JS_NewPromiseCapability(ctx, callbacks);
            if (JS_IsException(promise))
                return promise;
            try {
                if (!e.executor)
                    e.executor =
                        std::make_unique<Executor>(e.options.workers, e.options.pending_calls);
                auto task = std::make_shared<std::packaged_task<Outcome()>>(
                    [target = e.target, discovery = e.discovery, context = e.context,
                     name = std::move(name), arguments = std::move(arguments),
                     request = std::move(request), filtered] {
                        try {
                            return Outcome{
                                filtered ? discovery->invoke("cy_tools_call", request, context)
                                         : target->invoke(name, arguments, context),
                                {},
                                {}};
                        } catch (const Error& error) {
                            return Outcome{{}, error.code, redact_error_message(error.what())};
                        } catch (const std::exception& error) {
                            return Outcome{{}, "ToolError", redact_error_message(error.what())};
                        } catch (...) {
                            return Outcome{{}, "ToolError", "Unhandled native tool exception"};
                        }
                    });
                auto future = task->get_future();
                e.pending.push_back({callbacks[0], callbacks[1], std::move(future)});
                try {
                    e.executor->post([task] { (*task)(); });
                } catch (...) {
                    e.pending.pop_back();
                    throw;
                }
            } catch (...) {
                JS_FreeValue(ctx, callbacks[0]);
                JS_FreeValue(ctx, callbacks[1]);
                JS_FreeValue(ctx, promise);
                throw;
            }
            return promise;
        } catch (const std::exception& error) {
            return JS_ThrowInternalError(ctx, "%s", redact_error_message(error.what()).c_str());
        } catch (...) {
            return JS_ThrowInternalError(ctx, "Native bridge failure");
        }
    }
    static JSValue metadata(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv,
                            int kind) noexcept {
        auto& e = *static_cast<Engine*>(JS_GetContextOpaque(ctx));
        try {
            e.check();
            Json args = Json::object();
            const char* operation = nullptr;
            if (argc && JS_IsObject(argv[0]))
                args = e.from_js(argv[0]);
            switch (kind) {
            case 0:
                operation = "cy_tools_search";
                if (argc && !JS_IsObject(argv[0]))
                    args["query"] = e.text(argv[0]);
                break;
            case 1:
                operation = "cy_tools_describe";
                if (argc && !JS_IsObject(argv[0]))
                    args["name"] = e.text(argv[0]);
                break;
            case 2:
                operation = "cy_resources_read";
                if (argc && !JS_IsObject(argv[0]))
                    args["uri"] = e.text(argv[0]);
                break;
            default:
                operation = "cy_resources_grep";
                if (argc)
                    args = e.from_js(argv[0]);
                break;
            }
            return e.to_js(e.discovery->invoke(operation, args, e.context));
        } catch (const std::exception& error) {
            return JS_ThrowInternalError(ctx, "%s", redact_error_message(error.what()).c_str());
        } catch (...) {
            return JS_ThrowInternalError(ctx, "Metadata bridge failure");
        }
    }
    static JSValue search(JSContext* c, JSValueConst t, int n, JSValueConst* a) {
        return metadata(c, t, n, a, 0);
    }
    static JSValue describe(JSContext* c, JSValueConst t, int n, JSValueConst* a) {
        return metadata(c, t, n, a, 1);
    }
    static JSValue read(JSContext* c, JSValueConst t, int n, JSValueConst* a) {
        return metadata(c, t, n, a, 2);
    }
    static JSValue grep(JSContext* c, JSValueConst t, int n, JSValueConst* a) {
        return metadata(c, t, n, a, 3);
    }
    JSValue object(bool resource) {
        JSValue value = JS_NewObject(js);
        checked(value);
        try {
            const auto add = [&](const char* name, JSCFunction* callback) {
                auto function = api(name, callback);
                checked(function);
                if (JS_DefinePropertyValueStr(js, value, name, function, JS_PROP_ENUMERABLE) < 0)
                    checked(JS_EXCEPTION);
            };
            if (resource) {
                add("read", read);
                add("grep", grep);
            } else {
                add("call", bridge);
                add("search", search);
                add("describe", describe);
            }
            if (JS_PreventExtensions(js, value) < 0)
                checked(JS_EXCEPTION);
            return value;
        } catch (...) {
            JS_FreeValue(js, value);
            throw;
        }
    }
    void jobs() {
        while (JS_IsJobPending(runtime)) {
            check();
            JSContext* job_context = nullptr;
            Slice slice(*this);
            if (JS_ExecutePendingJob(runtime, &job_context) < 0)
                checked(JS_EXCEPTION);
        }
    }
    void settle() {
        for (std::size_t i = 0; i < pending.size();) {
            if (pending[i].future.wait_for(std::chrono::milliseconds(0)) !=
                std::future_status::ready) {
                ++i;
                continue;
            }
            auto outcome = pending[i].future.get();
            ++completed;
            Value argument(js, JS_UNDEFINED);
            JSValue callback;
            {
                Slice slice(*this);
                if (outcome.code.empty()) {
                    try {
                        argument.value = to_js(outcome.value);
                    } catch (const Error& error) {
                        outcome.code = error.code;
                        outcome.message = error.what();
                    }
                }
                if (!outcome.code.empty()) {
                    argument.value = JS_NewError(js);
                    checked(argument.value);
                    set_text(argument.value, "message", outcome.message);
                    set_text(argument.value, "code", outcome.code);
                    callback = pending[i].reject;
                } else
                    callback = pending[i].resolve;
                checked(argument.value);
                Value result(js, JS_Call(js, callback, JS_UNDEFINED, 1, &argument.value));
                checked(result.value);
            }
            JS_FreeValue(js, pending[i].resolve);
            JS_FreeValue(js, pending[i].reject);
            pending.erase(pending.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }
    Json run(const std::string& code, const Json& input) {
        CYMCP_INSIGHT_SCOPE("CyMCP.CodeMode/execute");
        Value promise(js, JS_UNDEFINED);
        {
            Slice slice(*this);
            const auto source =
                "(async function(input,tools,resources){'use strict';\n" + code + "\n})";
            Value function(
                js, JS_Eval(js, source.data(), source.size(), "<cymcp-code>", JS_EVAL_TYPE_GLOBAL));
            checked(function.value);
            Value argument(js, to_js(input));
            checked(argument.value);
            Value tools(js, object(false)), resources(js, object(true));
            JSValue args[] = {argument.value, tools.value, resources.value};
            promise.value = JS_Call(js, function.value, JS_UNDEFINED, 3, args);
            checked(promise.value);
        }
        for (;;) {
            check();
            jobs();
            settle();
            jobs();
            const auto state = JS_PromiseState(js, promise.value);
            if (state == JS_PROMISE_REJECTED) {
                Value error(js, JS_PromiseResult(js, promise.value));
                fail(error.value);
            }
            if (state == JS_PROMISE_FULFILLED && pending.empty())
                break;
            if (pending.empty() && !JS_IsJobPending(runtime))
                throw Error("CodeModeUnresolvedPromise",
                            "Promise has no producer capable of settling it");
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        check();
        if (!unhandled.empty())
            fail(unhandled.front().reason);
        Json result;
        {
            Slice slice(*this);
            Value value(js, JS_PromiseResult(js, promise.value));
            result = from_js(value.value);
        }
        check();
        return {{"result", std::move(result)}, {"calls", completed}};
    }
};
} // namespace

struct CodeModeGateway::Impl {
    std::shared_ptr<const Registry> target;
    CodeModeOptions options;
    ToolGateway discovery;
    Impl(std::shared_ptr<const Registry> t, CodeModeOptions o, std::shared_ptr<ResourceRegistry> r)
        : target(std::move(t)), options(std::move(o)),
          discovery(target, options.gateway, std::move(r)) {
        if (!target || options.memory_bytes < 4 * 1024 * 1024 || options.stack_bytes < 64 * 1024 ||
            options.stack_bytes > 512 * 1024 || !options.source_bytes || !options.json_bytes ||
            options.cpu_budget.count() <= 0 || !options.workers || options.workers > 64 ||
            !options.pending_calls || options.pending_calls > 4096)
            throw Error("InvalidOptions", "Invalid embedded Code Mode limits");
    }
    Json execute(const std::string& code, const Json& input, const CallContext& context) const {
        context.cancellation.check();
        if (code.size() > options.source_bytes || code.find('\0') != std::string::npos)
            throw Error("InvalidParameters",
                        "Code Mode source is too large or contains a NUL byte");
        if (serialized_size(input) > options.json_bytes)
            throw Error("MessageTooLarge", "Code Mode input exceeds the transfer guard");
        Engine engine(target, discovery.tools(), options, context);
        auto result = engine.run(code, input);
        if (serialized_size(result) <= options.gateway.inline_bytes)
            return result;
        return {{"resource", discovery.resources()->store_json(result, context)},
                {"message", "Read the private result using cy_resources_read."}};
    }
};
CodeModeGateway::CodeModeGateway(std::shared_ptr<const Registry> target, CodeModeOptions options,
                                 std::shared_ptr<ResourceRegistry> resources)
    : impl_(std::make_shared<Impl>(std::move(target), std::move(options), std::move(resources))),
      tools_(std::make_shared<Registry>(Policy::allow_all())) {
    const auto original = impl_->discovery.tools();
    for (const auto& row : original->describe()) {
        const auto name = row.at("name").get<std::string>();
        tools_->add({name, row.at("description"), row.at("inputSchema"),
                     row.value("outputSchema", Json::object()),
                     row.at("annotations").value("readOnlyHint", false),
                     [original, name](const auto& arguments, const auto& context) {
                         return original->invoke(name, arguments, context);
                     }});
    }
    tools_->add(
        {"cy_tools_execute",
         "Run an async JavaScript function body in the embedded VM. Use input, "
         "tools.search(query), "
         "tools.describe(name), await tools.call(name,args,options?), resources.read(uri) and "
         "resources.grep(args). "
         "Return a JSON value; only that result enters the response. No "
         "filesystem/network/shell APIs. "
         "Tool permissions remain enforced. Failed executions never undo or replay "
         "completed actions.",
         {{"type", "object"},
          {"properties", {{"code", {{"type", "string"}}}, {"input", Json::object()}}},
          {"required", {"code"}},
          {"additionalProperties", false}},
         {{"type", "object"}},
         false,
         [p = impl_](const auto& args, const auto& context) {
             return p->execute(args.at("code").template get<std::string>(),
                               args.value("input", Json::object()), context);
         }});
}
Json CodeModeGateway::execute(const std::string& code, const Json& input,
                              const CallContext& context) const {
    return impl_->execute(code, input, context);
}
std::shared_ptr<ResourceRegistry> CodeModeGateway::resources() const {
    return impl_->discovery.resources();
}
} // namespace cymcp
