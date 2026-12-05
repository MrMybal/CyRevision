#include "base64.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cymcp/changes.hpp>
#include <cymcp/insight.hpp>
#include <cymcp/performance.hpp>
#include <cymcp/resources.hpp>
#include <fstream>
#include <iomanip>
#include <limits>

namespace cymcp {
namespace {
constexpr auto chunk_prefix = "cymcp://chunk/";
std::string preview(std::string_view text, std::size_t limit = 240) {
    const auto bound = std::min(text.size(), limit);
    std::size_t end = 0;
    while (end < bound) {
        const auto lead = static_cast<unsigned char>(text[end]);
        const std::size_t width = lead < 128              ? 1
                                  : (lead & 0xe0) == 0xc0 ? 2
                                  : (lead & 0xf0) == 0xe0 ? 3
                                  : (lead & 0xf8) == 0xf0 ? 4
                                                          : 1;
        if (width > bound - end)
            break;
        end += width;
    }
    return std::string(text.substr(0, end));
}
std::size_t number(std::string_view text) {
    std::size_t result = 0;
    const auto value = std::from_chars(text.data(), text.data() + text.size(), result);
    if (text.empty() || value.ec != std::errc{} || value.ptr != text.data() + text.size())
        throw Error("InvalidParameters", "Invalid cursor or resource offset");
    return result;
}
std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
    });
    return value;
}
struct DiskRoot {
    std::filesystem::path path;
    std::mutex mutex;
    std::size_t used = 0;
    ~DiskRoot() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};
struct DiskData {
    std::shared_ptr<DiskRoot> root;
    std::filesystem::path path;
    std::size_t reserved = 0;
    ~DiskData() {
        std::error_code error;
        std::filesystem::remove(path, error);
        if (root) {
            std::lock_guard lock(root->mutex);
            root->used -= reserved;
        }
    }
};
class StoreBuffer : public std::streambuf {
    ResourceOptions options;
    std::shared_ptr<DiskRoot> root;
    const CallContext& context;
    PrivateOutputFile file{nullptr, &std::fclose};
    std::function<void(std::size_t)> reserve_disk;

  public:
    std::string memory;
    std::shared_ptr<DiskData> disk;
    std::size_t bytes = 0;
    StoreBuffer(ResourceOptions o, std::shared_ptr<DiskRoot> r, const CallContext& c,
                std::function<void(std::size_t)> reserve)
        : options(std::move(o)), root(std::move(r)), context(c), reserve_disk(std::move(reserve)) {}
    ~StoreBuffer() {
        file.reset();
        disk.reset();
    }
    std::streamsize xsputn(const char* data, std::streamsize count) override {
        context.cancellation.check();
        const auto n = static_cast<std::size_t>(count);
        const auto limit = root ? std::max(options.max_disk_bytes, options.max_stored_bytes)
                                : options.max_stored_bytes;
        if (n > limit || bytes > limit - n)
            throw Error("ResourceTooLarge", "Result exceeds storage budget");
        if (root && !disk &&
            bytes + n > std::min(options.spool_threshold, options.max_stored_bytes)) {
            disk = std::make_shared<DiskData>();
            disk->root = root;
            reserve_disk(memory.size());
            disk->reserved = memory.size();
            disk->path = root->path / random_token(32);
            file = open_private_output_file(disk->path);
            if (std::fwrite(memory.data(), 1, memory.size(), file.get()) != memory.size())
                throw Error("FileError", "Cannot spool result");
            std::string().swap(memory);
        }
        if (disk) {
            reserve_disk(n);
            disk->reserved += n;
            if (std::fwrite(data, 1, n, file.get()) != n)
                throw Error("FileError", "Cannot spool result");
        } else
            memory.append(data, n);
        bytes += n;
        return count;
    }
    int_type overflow(int_type value) override {
        if (traits_type::eq_int_type(value, traits_type::eof()))
            return traits_type::not_eof(value);
        const char c = traits_type::to_char_type(value);
        xsputn(&c, 1);
        return value;
    }
    void finish() {
        if (file) {
            if (std::fflush(file.get()))
                throw Error("FileError", "Cannot flush result");
            file.reset();
        }
        context.cancellation.check();
    }
};
bool exceeds(const Json& value, std::size_t limit) {
    struct Limit {};
    struct Buffer : std::streambuf {
        std::size_t remaining;
        explicit Buffer(std::size_t n) : remaining(n) {}
        std::streamsize xsputn(const char*, std::streamsize n) override {
            if (static_cast<std::size_t>(n) > remaining)
                throw Limit{};
            remaining -= static_cast<std::size_t>(n);
            return n;
        }
        int_type overflow(int_type c) override {
            if (!traits_type::eq_int_type(c, traits_type::eof())) {
                if (!remaining)
                    throw Limit{};
                --remaining;
            }
            return traits_type::not_eof(c);
        }
    } buffer(limit);
    std::ostream out(&buffer);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    try {
        out << value;
        return false;
    } catch (const Limit&) {
        return true;
    }
}
ResourceGrepOptions grep_options(const Json& args) {
    ResourceGrepOptions query;
    query.text = args.at("text").get<std::string>();
    query.uri = args.value("uri", std::string());
    query.cursor = args.value("cursor", std::string());
    query.ignore_case = args.value("ignore_case", false);
    query.limit = args.value("limit", std::size_t(50));
    query.context_lines = args.value("context_lines", std::size_t(0));
    query.validate();
    return query;
}
} // namespace
struct ResourceRegistry::Impl {
    struct Entry {
        Resource resource;
        std::string token, owner;
        bool stored = false, on_disk = false;
        Clock::time_point expires = Clock::time_point::max();
        std::uint64_t used = 0;
    };
    Policy policy;
    ResourceOptions options;
    mutable std::mutex mutex;
    std::map<std::string, std::shared_ptr<Entry>> public_resources, stored, chunks;
    std::size_t bytes = 0;
    std::size_t disk_bytes = 0;
    std::shared_ptr<DiskRoot> disk_root;
    std::shared_ptr<ChangeFeed> changes;
    std::condition_variable wake;
    std::thread janitor;
    bool stopping = false;
    std::uint64_t revision = 0, tick = 0;
    struct Grep {
        ResourceGrepOptions query;
        std::string owner, tail, prefix, excerpt;
        bool matched = false;
        std::uint64_t revision = 0;
        std::size_t index = 0, offset = 0, line = 1, line_start = 0;
        std::size_t line_bytes = 0, hit_offset = 0, excerpt_offset = 0;
        std::deque<Json> before;
        std::deque<std::pair<Json, std::size_t>> pending;
        Clock::time_point expires;
    };
    std::map<std::string, Grep> greps;
    Impl(Policy p, ResourceOptions o) : policy(std::move(p)), options(o) {
        if (o.chunk_bytes < 4 || o.chunk_bytes > 4 * 1024 * 1024 || !o.max_stored_results ||
            !o.max_stored_bytes || o.result_ttl.count() <= 0)
            throw Error("InvalidOptions", "Invalid resource storage limits");
        if (!o.disk_directory.empty()) {
            if (!o.max_disk_bytes || !o.spool_threshold)
                throw Error("InvalidOptions", "Invalid disk storage limits");
            disk_root = std::make_shared<DiskRoot>();
            disk_root->path =
                std::filesystem::absolute(o.disk_directory) / ("cymcp-results-" + random_token(16));
            private_directory(disk_root->path);
            janitor = std::thread([this] {
                std::unique_lock lock(mutex);
                while (!stopping) {
                    wake.wait_for(lock, std::chrono::seconds(1), [this] { return stopping; });
                    prune();
                }
            });
        }
    }
    ~Impl() {
        if (janitor.joinable()) {
            {
                std::lock_guard lock(mutex);
                stopping = true;
            }
            wake.notify_all();
            janitor.join();
        }
    }
    void erase_stored(decltype(stored)::iterator it) {
        (it->second->on_disk ? disk_bytes : bytes) -= it->second->resource.size;
        chunks.erase(it->second->token);
        stored.erase(it);
    }
    void prune() {
        for (auto it = stored.begin(); it != stored.end();)
            if (it->second->expires <= Clock::now()) {
                auto old = it++;
                erase_stored(old);
            } else
                ++it;
    }
    void reserve_disk(std::size_t count) {
        std::lock_guard lock(mutex);
        prune();
        for (;;) {
            {
                std::lock_guard quota(disk_root->mutex);
                if (count <= options.max_disk_bytes &&
                    disk_root->used <= options.max_disk_bytes - count) {
                    disk_root->used += count;
                    return;
                }
            }
            auto oldest = stored.end();
            for (auto it = stored.begin(); it != stored.end(); ++it)
                if (it->second->on_disk &&
                    (oldest == stored.end() || it->second->used < oldest->second->used))
                    oldest = it;
            if (oldest == stored.end())
                throw Error("ResourceTooLarge",
                            "Disk result budget is occupied by active streams or readers");
            erase_stored(oldest);
        }
    }
    void add(Resource resource, bool replace) {
        if (resource.uri.empty() || resource.uri.size() > 4096 ||
            resource.uri.find(':') == std::string::npos || resource.uri.starts_with("cymcp:") ||
            resource.uri.find_first_of("\r\n\0", 0, 3) != std::string::npos ||
            resource.name.empty() || resource.name.size() > 256 ||
            resource.description.size() > 16384 || resource.mime_type.empty() ||
            resource.mime_type.size() > 256 || !resource.read || resource.cache_ttl.count() < 0)
            throw Error("InvalidResource",
                        "Resource needs a URI, name, MIME type and bounded reader");
        auto entry = std::make_shared<Entry>();
        entry->resource = std::move(resource);
        entry->token = random_token(32);
        std::unique_lock lock(mutex);
        auto found = public_resources.find(entry->resource.uri);
        if (found != public_resources.end()) {
            if (!replace)
                throw Error("DuplicateResource", "Resource already registered");
            chunks.erase(found->second->token);
        }
        chunks[entry->token] = entry;
        public_resources[entry->resource.uri] = entry;
        ++revision;
        greps.clear();
        auto feed = changes;
        auto uri = entry->resource.uri;
        lock.unlock();
        if (feed) {
            feed->publish("resources");
            feed->publish("resource", uri);
        }
    }
};
ResourceRegistry::ResourceRegistry(Policy policy, ResourceOptions options)
    : impl_(std::make_unique<Impl>(std::move(policy), options)) {}
ResourceRegistry::~ResourceRegistry() = default;
void ResourceRegistry::add(Resource resource) {
    impl_->add(std::move(resource), false);
}
void ResourceRegistry::replace(Resource resource) {
    impl_->add(std::move(resource), true);
}
void ResourceRegistry::remove(const std::string& uri) {
    auto& p = *impl_;
    std::unique_lock lock(p.mutex);
    auto found = p.public_resources.find(uri);
    if (found != p.public_resources.end()) {
        p.chunks.erase(found->second->token);
        p.public_resources.erase(found);
        ++p.revision;
        p.greps.clear();
        auto feed = p.changes;
        lock.unlock();
        if (feed) {
            feed->publish("resources");
            feed->publish("resource", uri);
        }
    }
}
void ResourceRegistry::set_change_feed(std::shared_ptr<ChangeFeed> feed) {
    std::lock_guard lock(impl_->mutex);
    impl_->changes = std::move(feed);
}
bool ResourceRegistry::readable(const std::string& uri, const CallContext& c) const {
    c.cancellation.check();
    if (!impl_->policy.allows(c, "resources.read", {{"uri", uri}}))
        return false;
    std::lock_guard lock(impl_->mutex);
    impl_->prune();
    if (impl_->public_resources.contains(uri))
        return true;
    auto found = impl_->stored.find(uri);
    return found != impl_->stored.end() && found->second->owner == c.principal;
}
std::uint64_t ResourceRegistry::revision() const {
    std::lock_guard lock(impl_->mutex);
    return impl_->revision;
}
Json ResourceRegistry::list(std::size_t offset, std::size_t limit) const {
    if (!limit || limit > 1000)
        throw Error("InvalidParameters", "Invalid resource page size");
    auto& p = *impl_;
    std::lock_guard lock(p.mutex);
    if (offset > p.public_resources.size())
        throw Error("InvalidParameters", "Invalid resource cursor");
    Json result = Json::array();
    auto it = p.public_resources.begin();
    std::advance(it, offset);
    for (std::size_t n = 0; it != p.public_resources.end() && n < limit; ++it, ++n) {
        const auto& r = it->second->resource;
        const bool manifest = r.size > p.options.chunk_bytes;
        Json item = {{"uri", r.uri},
                     {"name", r.name},
                     {"description", r.description},
                     {"mimeType", manifest ? "application/json" : r.mime_type}};
        if (!manifest)
            item["size"] = r.size;
        result.push_back(std::move(item));
    }
    return {{"resources", result}, {"total", p.public_resources.size()}, {"revision", p.revision}};
}
Json ResourceRegistry::read(const std::string& uri, const CallContext& context) const {
    CYMCP_INSIGHT_SCOPE("CyMCP.Core/ResourceRegistry::read");
    context.cancellation.check();
    auto& p = *impl_;
    if (!p.policy.allows(context, "resources.read", {{"uri", uri}}))
        throw Error("AccessDenied", "Resource read denied");
    std::shared_ptr<Impl::Entry> entry;
    std::size_t offset = 0;
    bool chunk = false;
    {
        std::lock_guard lock(p.mutex);
        p.prune();
        auto known = p.public_resources.find(uri);
        if (known != p.public_resources.end())
            entry = known->second;
        else if (auto stored = p.stored.find(uri); stored != p.stored.end())
            entry = stored->second;
        else if (uri.starts_with(chunk_prefix)) {
            const auto tail =
                std::string_view(uri).substr(std::char_traits<char>::length(chunk_prefix));
            const auto slash = tail.find('/');
            if (slash == std::string_view::npos)
                throw Error("InvalidParameters", "Invalid chunk URI");
            auto found = p.chunks.find(std::string(tail.substr(0, slash)));
            if (found != p.chunks.end())
                entry = found->second;
            offset = number(tail.substr(slash + 1));
            chunk = true;
        }
        if (!entry || (entry->stored && entry->owner != context.principal))
            throw Error("ResourceNotFound", "Resource is unavailable or expired");
        entry->used = ++p.tick;
    }
    const auto& r = entry->resource;
    if (offset > r.size || (offset == r.size && offset != 0))
        throw Error("InvalidParameters", "Resource offset outside content");
    auto ttl = r.cache_ttl.count();
    if (entry->stored)
        ttl = std::min<std::int64_t>(
            ttl, std::max<std::int64_t>(0, std::chrono::duration_cast<std::chrono::milliseconds>(
                                               entry->expires - Clock::now())
                                               .count()));
    const auto chunk_uri = [&](std::size_t n) {
        return std::string(chunk_prefix) + entry->token + "/" + std::to_string(n);
    };
    Json content = {{"uri", uri}};
    Json result = {{"ttlMs", ttl}, {"cacheScope", "private"}};
    if (!chunk && r.size > p.options.chunk_bytes) {
        content["mimeType"] = "application/json";
        content["text"] = Json({{"type", "cymcp.resource.v1"},
                                {"size", r.size},
                                {"mimeType", r.mime_type},
                                {"binary", r.binary},
                                {"chunkBytes", p.options.chunk_bytes},
                                {"firstUri", chunk_uri(0)}})
                              .dump();
    } else {
        const auto length = std::min(p.options.chunk_bytes, r.size - offset);
        const auto requested = std::min(r.size - offset, length + (r.binary ? 0 : 4));
        auto data = r.read(offset, requested, context);
        context.cancellation.check();
        if (data.size() != requested)
            throw Error("ResourceChanged", "Resource reader returned an inconsistent snapshot");
        auto keep = length;
        if (!r.binary) {
            if (!data.empty() && (static_cast<unsigned char>(data.front()) & 0xc0) == 0x80)
                throw Error("InvalidParameters", "Resource offset splits a UTF-8 character");
            while (keep && keep < data.size() &&
                   (static_cast<unsigned char>(data[keep]) & 0xc0) == 0x80)
                --keep;
        }
        data.resize(keep);
        content["mimeType"] = r.mime_type;
        if (r.binary)
            content["blob"] = detail::base64(data);
        else {
            try {
                (void)Json(data).dump();
            } catch (const Json::exception&) {
                throw Error("InvalidResource", "Resource text must be UTF-8");
            }
            content["text"] = std::move(data);
        }
        Json page = {{"offset", offset},
                     {"bytes", keep},
                     {"totalBytes", r.size},
                     {"eof", offset + keep == r.size}};
        if (offset + keep < r.size)
            page["nextUri"] = chunk_uri(offset + keep);
        result["_meta"] = {{"com.cymcp/chunk", page}};
    }
    result["contents"] = Json::array({std::move(content)});
    return result;
}
Json ResourceRegistry::store(std::string bytes, std::string mime_type, const CallContext& context,
                             bool binary) {
    return store_stream(
        [&bytes](std::ostream& out, const auto&) {
            out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        },
        std::move(mime_type), context, binary);
}
Json ResourceRegistry::store_json(const Json& value, const CallContext& context) {
    return store_stream([&value](std::ostream& out, const auto&) { out << value; },
                        "application/json", context);
}
Json ResourceRegistry::store_stream(
    const std::function<void(std::ostream&, const CallContext&)>& producer, std::string mime_type,
    const CallContext& context, bool binary) {
    CYMCP_INSIGHT_SCOPE("CyMCP.Core/ResourceRegistry::store_stream");
    context.cancellation.check();
    auto& p = *impl_;
    if (!producer || mime_type.empty() || mime_type.size() > 256)
        throw Error("InvalidParameters", "Invalid stream producer or MIME type");
    StoreBuffer buffer(p.options, p.disk_root, context, [&p](std::size_t n) { p.reserve_disk(n); });
    std::ostream out(&buffer);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    producer(out, context);
    if (!out)
        throw Error("FileError", "Stream producer failed");
    buffer.finish();
    auto entry = std::make_shared<Impl::Entry>();
    entry->stored = true;
    entry->token = random_token(32);
    entry->owner = context.principal;
    entry->expires = Clock::now() + p.options.result_ttl;
    entry->resource.uri = "cymcp://result/" + entry->token;
    entry->resource.name = "Tool result";
    entry->resource.mime_type = std::move(mime_type);
    entry->resource.size = buffer.bytes;
    entry->resource.binary = binary;
    entry->on_disk = static_cast<bool>(buffer.disk);
    entry->resource.cache_ttl = p.options.result_ttl;
    if (buffer.disk) {
        entry->resource.read = [disk = buffer.disk](std::size_t offset, std::size_t length,
                                                    const CallContext& c) {
            c.cancellation.check();
            std::ifstream in(disk->path, std::ios::binary);
            in.seekg(static_cast<std::streamoff>(offset));
            std::string result(length, '\0');
            in.read(result.data(), static_cast<std::streamsize>(length));
            if (!in || static_cast<std::size_t>(in.gcount()) != length)
                throw Error("FileError", "Cannot read retained result");
            return result;
        };
    } else {
        auto data = std::make_shared<const std::string>(std::move(buffer.memory));
        entry->resource.read = [data](std::size_t offset, std::size_t length,
                                      const CallContext& ctx) {
            ctx.cancellation.check();
            return data->substr(offset, length);
        };
    }
    std::lock_guard lock(p.mutex);
    p.prune();
    const auto budget = entry->on_disk ? p.options.max_disk_bytes : p.options.max_stored_bytes;
    auto retained = [&] { return entry->on_disk ? p.disk_bytes : p.bytes; };
    while (!p.stored.empty() && (p.stored.size() >= p.options.max_stored_results ||
                                 entry->resource.size > budget - retained())) {
        auto oldest =
            std::min_element(p.stored.begin(), p.stored.end(), [](const auto& a, const auto& b) {
                return a.second->used < b.second->used;
            });
        p.erase_stored(oldest);
    }
    entry->used = ++p.tick;
    (entry->on_disk ? p.disk_bytes : p.bytes) += entry->resource.size;
    p.chunks[entry->token] = entry;
    p.stored[entry->resource.uri] = entry;
    return {{"uri", entry->resource.uri},
            {"name", entry->resource.name},
            {"mimeType", entry->resource.size > p.options.chunk_bytes ? "application/json"
                                                                      : entry->resource.mime_type},
            {"bytes", entry->resource.size},
            {"chunked", entry->resource.size > p.options.chunk_bytes},
            {"expiresInMs", p.options.result_ttl.count()}};
}
Json ResourceRegistry::storage_stats() const {
    std::lock_guard lock(impl_->mutex);
    impl_->prune();
    return {{"memory_bytes", impl_->bytes},
            {"disk_bytes", impl_->disk_bytes},
            {"results", impl_->stored.size()}};
}
std::size_t ResourceRegistry::stored_bytes() const {
    auto& p = *impl_;
    std::lock_guard lock(p.mutex);
    p.prune();
    return p.bytes;
}

void ResourceGrepOptions::validate() const {
    if (text.empty() || text.size() > 4096 || text.find_first_of("\r\n") != std::string::npos ||
        uri.size() > 4096 || cursor.size() > 256 || !limit || limit > 100 || context_lines > 5)
        throw Error("InvalidParameters", "Grep requires single-line literal text (1..4096 bytes), "
                                         "limit 1..100 and context_lines 0..5");
}
Json ResourceRegistry::grep(std::string text, bool ignore_case, std::string cursor,
                            const CallContext& context) {
    ResourceGrepOptions query;
    query.text = std::move(text);
    query.ignore_case = ignore_case;
    query.cursor = std::move(cursor);
    return grep(query, context);
}
Json ResourceRegistry::grep(const ResourceGrepOptions& query, const CallContext& context) {
    CYMCP_INSIGHT_SCOPE("CyMCP.Core/ResourceRegistry::grep");
    context.cancellation.check();
    query.validate();
    auto& p = *impl_;
    Impl::Grep state;
    std::vector<std::shared_ptr<Impl::Entry>> entries;
    {
        std::lock_guard lock(p.mutex);
        p.prune();
        for (auto it = p.greps.begin(); it != p.greps.end();) {
            if (it->second.expires <= Clock::now())
                it = p.greps.erase(it);
            else
                ++it;
        }
        if (!query.cursor.empty()) {
            auto found = p.greps.find(query.cursor);
            if (found == p.greps.end() || found->second.owner != context.principal ||
                found->second.query.text != query.text || found->second.query.uri != query.uri ||
                found->second.query.ignore_case != query.ignore_case ||
                found->second.query.limit != query.limit ||
                found->second.query.context_lines != query.context_lines)
                throw Error("SearchExpired",
                            "Resource search cursor is unavailable or belongs to another query");
            state = found->second;
        } else {
            state.query = query;
            state.owner = context.principal;
            state.revision = p.revision;
        }
        if (query.uri.empty()) {
            for (const auto& [uri, entry] : p.public_resources)
                entries.push_back(entry);
        } else {
            auto found = p.public_resources.find(query.uri);
            if (found != p.public_resources.end())
                entries.push_back(found->second);
            else if (auto retained = p.stored.find(query.uri);
                     retained != p.stored.end() && retained->second->owner == context.principal) {
                retained->second->used = ++p.tick;
                entries.push_back(retained->second);
            } else
                throw Error("ResourceNotFound", "Resource is unavailable or expired");
        }
    }
    const auto needle = query.ignore_case ? lower(query.text) : query.text;
    constexpr std::size_t excerpt_bytes = 512;
    Json matches = Json::array();
    while (state.index < entries.size() && matches.size() < query.limit) {
        context.cancellation.check();
        const auto& entry = *entries[state.index];
        const auto& resource = entry.resource;
        const auto reset = [&] {
            ++state.index;
            state.offset = 0;
            state.line = 1;
            state.line_start = 0;
            state.line_bytes = 0;
            state.tail.clear();
            state.prefix.clear();
            state.excerpt.clear();
            state.matched = false;
            state.before.clear();
            state.pending.clear();
        };
        if (!p.policy.allows(context, "resources.read", {{"uri", resource.uri}})) {
            if (!query.uri.empty())
                throw Error("AccessDenied", "Resource grep denied");
            reset();
            continue;
        }
        if (resource.binary) {
            if (!query.uri.empty())
                throw Error("InvalidResource", "Cannot grep a binary resource");
            reset();
            continue;
        }
        const auto read_uri = [&](std::size_t offset) {
            return std::string(chunk_prefix) + entry.token + "/" + std::to_string(offset);
        };
        const auto finish_line = [&](std::size_t next_offset) {
            auto text = preview(state.prefix, excerpt_bytes);
            if (text.size() == state.line_bytes && !text.empty() && text.back() == '\r')
                text.pop_back();
            Json line = {{"line", state.line},
                         {"byteOffset", state.line_start},
                         {"text", text},
                         {"truncated", state.line_bytes > excerpt_bytes},
                         {"readUri", read_uri(state.line_start)}};
            for (auto& pending : state.pending) {
                pending.first["after"].push_back(line);
                --pending.second;
            }
            while (!state.pending.empty() && !state.pending.front().second) {
                matches.push_back(std::move(state.pending.front().first));
                state.pending.pop_front();
            }
            if (state.matched) {
                const bool short_line = state.line_bytes <= excerpt_bytes;
                const auto excerpt_offset = short_line ? state.line_start : state.excerpt_offset;
                auto excerpt = short_line ? text : preview(state.excerpt, excerpt_bytes);
                if (!short_line &&
                    excerpt_offset + excerpt.size() == state.line_start + state.line_bytes &&
                    !excerpt.empty() && excerpt.back() == '\r')
                    excerpt.pop_back();
                Json hit = {{"uri", resource.uri},
                            {"name", resource.name},
                            {"line", state.line},
                            {"byteOffset", state.hit_offset},
                            {"lineByteOffset", state.line_start},
                            {"excerptByteOffset", excerpt_offset},
                            {"lineBytes", state.line_bytes},
                            {"text", std::move(excerpt)},
                            {"truncated", !short_line},
                            {"readUri", read_uri(state.line_start)}};
                if (query.context_lines) {
                    hit["before"] = Json::array();
                    for (const auto& previous : state.before)
                        hit["before"].push_back(previous);
                    hit["after"] = Json::array();
                    state.pending.emplace_back(std::move(hit), query.context_lines);
                } else
                    matches.push_back(std::move(hit));
            }
            if (query.context_lines) {
                state.before.push_back(std::move(line));
                if (state.before.size() > query.context_lines)
                    state.before.pop_front();
            }
            ++state.line;
            state.line_start = next_offset;
            state.line_bytes = 0;
            state.tail.clear();
            state.prefix.clear();
            state.excerpt.clear();
            state.matched = false;
        };
        if (state.offset >= resource.size) {
            if (state.line_bytes)
                finish_line(state.offset);
            while (!state.pending.empty() && matches.size() < query.limit) {
                matches.push_back(std::move(state.pending.front().first));
                state.pending.pop_front();
            }
            if (state.pending.empty())
                reset();
            continue;
        }
        const auto wanted = std::min(p.options.chunk_bytes, resource.size - state.offset);
        auto block = resource.read(state.offset, wanted, context);
        context.cancellation.check();
        if (block.size() != wanted)
            throw Error("ResourceChanged", "Resource changed during grep");
        std::size_t pos = 0;
        while (pos < block.size() && matches.size() < query.limit) {
            const auto newline = block.find('\n', pos);
            const auto end = newline == std::string::npos ? block.size() : newline;
            const auto fragment = std::string_view(block).substr(pos, end - pos);
            if (state.prefix.size() < excerpt_bytes + 4)
                state.prefix.append(fragment.substr(0, excerpt_bytes + 4 - state.prefix.size()));
            if (!state.matched) {
                auto combined = state.tail + std::string(fragment);
                const auto searchable = query.ignore_case ? lower(combined) : combined;
                if (const auto hit = searchable.find(needle); hit != std::string::npos) {
                    state.hit_offset = state.offset + pos - state.tail.size() + hit;
                    auto start = hit > 60 ? hit - 60 : 0;
                    while (start < combined.size() &&
                           (static_cast<unsigned char>(combined[start]) & 0xc0) == 0x80)
                        ++start;
                    state.excerpt_offset = state.offset + pos - state.tail.size() + start;
                    state.excerpt = combined.substr(start, excerpt_bytes + 4);
                    state.matched = true;
                    state.tail.clear();
                } else {
                    const auto keep = std::min(combined.size(), needle.size() + 60);
                    state.tail = combined.substr(combined.size() - keep);
                }
            } else if (state.excerpt.size() < excerpt_bytes + 4)
                state.excerpt.append(fragment.substr(0, excerpt_bytes + 4 - state.excerpt.size()));
            state.line_bytes += fragment.size();
            pos = end;
            if (newline != std::string::npos) {
                ++pos;
                finish_line(state.offset + pos);
            }
        }
        state.offset += pos;
    }
    const bool complete = state.index == entries.size();
    Json result = {{"matches", matches}, {"complete", complete}};
    {
        std::lock_guard lock(p.mutex);
        if (query.uri.empty() && p.revision != state.revision)
            throw Error("ResourceChanged", "Resource catalogue changed during grep");
        if (!query.uri.empty()) {
            p.prune();
            const auto& searched = entries.front();
            auto found =
                searched->stored ? p.stored.find(query.uri) : p.public_resources.find(query.uri);
            const auto end = searched->stored ? p.stored.end() : p.public_resources.end();
            if (found == end || found->second != searched)
                throw Error("ResourceChanged", "Resource expired or changed during grep");
        }
        if (!query.cursor.empty())
            p.greps.erase(query.cursor);
        if (!complete) {
            if (p.greps.size() >= 128)
                p.greps.erase(p.greps.begin());
            const auto next = random_token(32);
            state.expires = Clock::now() + std::chrono::seconds(60);
            p.greps[next] = std::move(state);
            result["nextCursor"] = next;
        }
    }
    return result;
}
Json ResourceRegistry::grep_result(const Json& value, const ResourceGrepOptions& query,
                                   const CallContext& context) {
    query.validate();
    if (!query.uri.empty() || !query.cursor.empty())
        throw Error("InvalidParameters", "A new result grep cannot specify uri or cursor");
    auto handle = store_stream(
        [&value](std::ostream& out, const auto&) {
            if (value.is_string()) {
                const auto& text = value.get_ref<const std::string&>();
                out.write(text.data(), static_cast<std::streamsize>(text.size()));
            } else
                out << std::setw(2) << value;
        },
        value.is_string() ? "text/plain" : "application/json", context);
    auto scoped = query;
    scoped.uri = handle.at("uri").get<std::string>();
    auto result = grep(scoped, context);
    result["resource"] = std::move(handle);
    return result;
}
struct ToolGateway::Impl {
    std::shared_ptr<const Registry> target;
    std::shared_ptr<ResourceRegistry> resources;
    ToolGatewayOptions options;
    std::mutex mutex;
    std::shared_ptr<const Json> snapshot;
    struct Summary {
        Json value;
        std::string searchable, category;
    };
    std::vector<Summary> summaries;
    std::map<std::string, std::size_t> categories;
    std::string generation;
    struct Document {
        Json value;
        std::string searchable;
    };
    std::vector<Document> documentation;
    std::string documentation_generation;
    Impl(std::shared_ptr<const Registry> r, ToolGatewayOptions o,
         std::shared_ptr<ResourceRegistry> shared_resources)
        : target(std::move(r)),
          resources(shared_resources
                        ? std::move(shared_resources)
                        : std::make_shared<ResourceRegistry>(Policy::allow_all(), o.resources)),
          options(std::move(o)) {
        if (!target || !o.page_size || o.page_size > 100 || !o.inline_bytes)
            throw Error("InvalidOptions", "Invalid tool gateway options");
        if (options.documentation.size() > 1024)
            throw Error("InvalidOptions", "Documentation index exceeds 1024 entries");
        std::map<std::string, bool> ids;
        for (const auto& link : options.documentation) {
            const auto colon = link.uri.find(':');
            const auto scheme = lower(link.uri.substr(0, colon));
            const auto alpha = [](unsigned char c) {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            };
            bool valid_uri = colon != std::string::npos && colon > 0 &&
                             colon + 1 < link.uri.size() &&
                             alpha(static_cast<unsigned char>(link.uri.front()));
            if (valid_uri) {
                for (std::size_t i = 1; i < colon; ++i) {
                    const auto c = static_cast<unsigned char>(link.uri[i]);
                    valid_uri &=
                        alpha(c) || (c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.';
                }
            }
            valid_uri &= scheme != "javascript" && scheme != "vbscript" && scheme != "data";
            valid_uri &= std::none_of(link.uri.begin(), link.uri.end(), [](unsigned char c) {
                return c <= 32 || c == 127 || c == '\\';
            });
            if (link.id.empty() || link.id.size() > 128 || ids.contains(link.id) ||
                link.id.find_first_not_of(
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-") !=
                    std::string::npos ||
                link.title.empty() || link.title.size() > 256 || !valid_uri ||
                link.uri.size() > 4096 || (link.kind != "ai" && link.kind != "app") ||
                link.format.empty() || link.format.size() > 64 || link.mime_type.size() > 256 ||
                link.description.size() > 16384 || link.language.size() > 64 ||
                link.version.size() > 128)
                throw Error("InvalidOptions", "Invalid documentation id, title, URI or metadata");
            ids[link.id] = true;
            Json value = {{"id", link.id},
                          {"title", link.title},
                          {"uri", link.uri},
                          {"kind", link.kind},
                          {"format", link.format}};
            if (!link.mime_type.empty())
                value["mimeType"] = link.mime_type;
            if (!link.description.empty())
                value["description"] = preview(link.description);
            if (!link.language.empty())
                value["language"] = link.language;
            if (!link.version.empty())
                value["version"] = link.version;
            try {
                (void)value.dump();
                // Validate full descriptions too, not only their bounded previews.
                (void)Json(link.description).dump();
            } catch (const Json::exception&) {
                throw Error("InvalidOptions", "Documentation metadata must be UTF-8");
            }
            documentation.push_back(
                {std::move(value),
                 lower(link.id + " " + link.title + " " + link.description + " " + link.format +
                       " " + link.language + " " + link.version + " " + link.uri)});
        }
        std::sort(documentation.begin(), documentation.end(), [](const auto& a, const auto& b) {
            return a.value.at("id").template get<std::string>() <
                   b.value.at("id").template get<std::string>();
        });
        if (!documentation.empty())
            documentation_generation = random_token(16);
    }
    Json documentation_page(const Json& args, const CallContext& ctx,
                            const std::string& query) const {
        CYMCP_INSIGHT_SCOPE("CyMCP.Core/ToolGateway::documentation_page");
        const auto kind = args.value("kind", std::string());
        if (documentation.empty() || args.contains("category") ||
            (args.contains("kind") && kind != "ai" && kind != "app"))
            throw Error("InvalidParameters",
                        "Documentation is disabled or its filters are invalid");
        const auto key = documentation_generation + "-" + sha256(Json::array({kind, query}).dump());
        std::size_t offset = 0;
        if (args.contains("cursor")) {
            const auto cursor = args.at("cursor").get<std::string>();
            const auto colon = cursor.find(':');
            if (colon == std::string::npos || cursor.substr(0, colon) != key)
                throw Error("InvalidParameters",
                            "Documentation cursor expired or belongs to another query");
            offset = number(std::string_view(cursor).substr(colon + 1));
        }
        Json page = Json::array();
        std::size_t matched = 0;
        for (const auto& document : documentation) {
            ctx.cancellation.check();
            if ((!kind.empty() && document.value["kind"] != kind) ||
                (!query.empty() && document.searchable.find(query) == std::string::npos))
                continue;
            if (matched >= offset && page.size() < options.page_size) {
                auto value = document.value;
                value["readable"] = resources->readable(value.at("uri").get<std::string>(), ctx);
                page.push_back(std::move(value));
            }
            ++matched;
        }
        if (offset > matched)
            throw Error("InvalidParameters", "Invalid documentation cursor");
        Json result = {{"documentation", page},
                       {"total_documents", matched},
                       {"revision", documentation_generation}};
        if (offset + page.size() < matched)
            result["nextCursor"] = key + ":" + std::to_string(offset + page.size());
        return result;
    }
    Json search(const Json& args, const CallContext& ctx) {
        CYMCP_INSIGHT_SCOPE("CyMCP.Core/ToolGateway::search");
        ctx.cancellation.check();
        const auto query = lower(args.value("query", std::string()));
        const auto view = args.value("view", std::string("tools"));
        const auto category = args.value("category", std::string());
        if (query.size() > 1024 || category.size() > 128 ||
            (args.contains("category") && category.empty()) ||
            (view != "tools" && view != "categories" && view != "documentation"))
            throw Error("InvalidParameters", "Invalid search query, category or view");
        if (view == "documentation")
            return documentation_page(args, ctx, query);
        if (args.contains("kind"))
            throw Error("InvalidParameters", "kind is only valid for documentation searches");
        auto current = target->summaries();
        std::lock_guard lock(mutex);
        if (current != snapshot) {
            snapshot = std::move(current);
            summaries.clear();
            categories.clear();
            generation = random_token(16);
            for (const auto& tool : *snapshot) {
                const auto name = tool.at("name").get<std::string>();
                const auto description = tool.at("description").get<std::string>();
                const auto dot = name.find('.');
                const auto group = dot != std::string::npos && dot > 0 ? name.substr(0, dot)
                                                                       : std::string("general");
                summaries.push_back({{{"name", name},
                                      {"category", group},
                                      {"description", preview(description)},
                                      {"annotations", tool.at("annotations")}},
                                     lower(name + " " + description),
                                     group});
                ++categories[group];
            }
        }
        // Bind cursors to every filter and to the view, avoiding cross-category pages.
        const auto cursor_key =
            generation + "-" + sha256(Json::array({view, category, query}).dump());
        std::size_t offset = 0;
        if (args.contains("cursor")) {
            const auto cursor = args.at("cursor").get<std::string>();
            const auto colon = cursor.find(':');
            if (colon == std::string::npos || cursor.substr(0, colon) != cursor_key)
                throw Error("InvalidParameters",
                            "Search cursor expired or belongs to another query");
            offset = number(std::string_view(cursor).substr(colon + 1));
        }
        const auto accepts = [&](const Summary& item) {
            return (category.empty() || item.category == category) &&
                   (query.empty() || item.searchable.find(query) != std::string::npos);
        };
        if (view == "categories") {
            // Counts describe the same filtered set that view=tools would list.
            std::map<std::string, std::size_t> counts;
            if (query.empty()) {
                if (category.empty())
                    counts = categories;
                else if (auto found = categories.find(category); found != categories.end())
                    counts.emplace(*found);
            } else {
                for (std::size_t i = 0; i < summaries.size(); ++i) {
                    if ((i & 127) == 0)
                        ctx.cancellation.check();
                    if (accepts(summaries[i]))
                        ++counts[summaries[i].category];
                }
            }
            if (offset > counts.size())
                throw Error("InvalidParameters", "Invalid category cursor");
            Json page = Json::array();
            std::size_t index = 0, functions = 0;
            for (const auto& [name, count] : counts) {
                if ((index & 127) == 0)
                    ctx.cancellation.check();
                functions += count;
                if (index >= offset && page.size() < options.page_size)
                    page.push_back({{"name", name}, {"functions", count}});
                ++index;
            }
            Json result = {{"categories", page},
                           {"total_categories", counts.size()},
                           {"total_functions", functions},
                           {"revision", generation}};
            if (offset + page.size() < counts.size())
                result["nextCursor"] = cursor_key + ":" + std::to_string(offset + page.size());
            return result;
        }
        if (offset > summaries.size())
            throw Error("InvalidParameters", "Invalid search cursor");
        Json matches = Json::array();
        std::size_t i = offset;
        for (; i < summaries.size() && matches.size() < options.page_size; ++i) {
            if ((i & 127) == 0)
                ctx.cancellation.check();
            if (accepts(summaries[i]))
                matches.push_back(summaries[i].value);
        }
        Json result = {{"tools", matches}, {"revision", generation}};
        if (i < summaries.size())
            result["nextCursor"] = cursor_key + ":" + std::to_string(i);
        return result;
    }
    Json invoke(const Json& args, const CallContext& context) {
        CYMCP_INSIGHT_SCOPE("CyMCP.Core/ToolGateway::invoke");
        // Validate the filter before invoking a potentially side-effecting operation.
        ResourceGrepOptions query;
        if (args.contains("grep"))
            query = grep_options(args.at("grep"));
        auto result = target->invoke(args.at("name").get<std::string>(),
                                     args.value("arguments", Json::object()), context);
        if (args.contains("grep")) {
            try {
                return resources->grep_result(result, query, context);
            } catch (const Error& error) {
                throw Error("ResultFilterFailed", "Tool completed, but result grep failed (" +
                                                      error.code +
                                                      "). Do not repeat a write to "
                                                      "retrieve its output.");
            }
        }
        if (!exceeds(result, options.inline_bytes))
            return result;
        try {
            return Json{
                {"resource", resources->store_json(result, context)},
                {"message",
                 "Read the resource manifest, then follow chunk URIs with cy_resources_read."}};
        } catch (const Error& error) {
            if (error.code != "ResourceTooLarge")
                throw;
            return result;
        }
    }
};
ToolGateway::ToolGateway(std::shared_ptr<const Registry> target, ToolGatewayOptions options,
                         std::shared_ptr<ResourceRegistry> resources)
    : impl_(std::make_shared<Impl>(std::move(target), options, std::move(resources))),
      tools_(std::make_shared<Registry>(Policy::allow_all())) {
    auto text = [] { return Json{{"type", "string"}}; };
    auto object = [](Json properties, Json required) {
        return Json{{"type", "object"},
                    {"properties", std::move(properties)},
                    {"required", std::move(required)},
                    {"additionalProperties", false}};
    };
    Json grep_properties = {
        {"text", {{"type", "string"}, {"minLength", 1}, {"maxLength", 4096}}},
        {"ignore_case", {{"type", "boolean"}}},
        {"limit", {{"type", "integer"}, {"minimum", 1}, {"maximum", 100}}},
        {"context_lines", {{"type", "integer"}, {"minimum", 0}, {"maximum", 5}}}};
    const auto result_grep_schema = object(grep_properties, {"text"});
    grep_properties["uri"] = text();
    grep_properties["cursor"] = text();
    Json search_properties = {
        {"query", text()},
        {"cursor", text()},
        {"view", {{"type", "string"}, {"enum", {"tools", "categories"}}}},
        {"category", {{"type", "string"}, {"minLength", 1}, {"maxLength", 128}}}};
    std::string search_description =
        "Discover API groups with view='categories': names, function counts and totals. "
        "Default view='tools' returns summaries. Optional exact category filter; query "
        "matches tool names/descriptions in either view. Category is the prefix before "
        "the first dot, else general. Follow nextCursor with identical options.";
    if (!impl_->documentation.empty()) {
        search_properties["view"]["enum"].push_back("documentation");
        search_properties["kind"] = {{"type", "string"}, {"enum", {"ai", "app"}}};
        search_description +=
            " Optional view='documentation' lists configured links, not contents; "
            "filter kind=ai/app and query over document metadata. readable=true allows "
            "cy_resources_read(uri); external links require a client reader. No automatic fetch.";
    }
    tools_->add({"cy_tools_search", search_description, object(search_properties, Json::array()),
                 Json::object(), true,
                 [p = impl_](const Json& a, const CallContext& c) { return p->search(a, c); }});
    tools_->add({"cy_tools_describe",
                 "Load the complete input/output schema of one application tool before calling it.",
                 object({{"name", text()}}, {"name"}), Json::object(), true,
                 [p = impl_](const Json& a, const CallContext& c) {
                     c.cancellation.check();
                     return p->target->describe(a.at("name").get<std::string>());
                 }});
    tools_->add(
        {"cy_tools_call",
         "Call a tool once with validated arguments. Optional grep {text,ignore_case?,limit?,"
         "context_lines?} returns matching lines only (literal text, JSON formatted as lines). "
         "Large or filtered results retain a private resource; page grep with cy_resources_grep.",
         object(
             {{"name", text()}, {"arguments", {{"type", "object"}}}, {"grep", result_grep_schema}},
             {"name"}),
         Json::object(), false,
         [p = impl_](const Json& a, const CallContext& c) { return p->invoke(a, c); }});
    tools_->add({"cy_resources_read",
                 "Read a resource manifest or one bounded chunk. Follow firstUri/nextUri only when "
                 "needed. Expired handles require a new explicit operation.",
                 object({{"uri", text()}}, {"uri"}), Json::object(), true,
                 [p = impl_](const Json& a, const CallContext& c) {
                     return p->resources->read(a.at("uri").get<std::string>(), c);
                 }});
    tools_->add(
        {"cy_resources_grep",
         "Grep literal text internally; optional uri selects one public resource or your retained "
         "tool result, otherwise searches public resources. Returns line numbers, bounded "
         "excerpts, "
         "readUri and optional context_lines (0..5). limit: 1..100 (default 50). Continue with "
         "cursor=nextCursor and identical search options; never rerun the tool for another page.",
         object(grep_properties, {"text"}), Json::object(), true,
         [p = impl_](const Json& a, const CallContext& c) {
             return p->resources->grep(grep_options(a), c);
         }});
}
std::shared_ptr<ResourceRegistry> ToolGateway::resources() const {
    return impl_->resources;
}
std::shared_ptr<const Registry> compact_tools(std::shared_ptr<const Registry> tools,
                                              std::size_t threshold) {
    if (!tools || tools->size() <= threshold)
        return tools;
    const auto snapshot = tools->summaries();
    if (snapshot->size() == 5 &&
        std::all_of(snapshot->begin(), snapshot->end(), [](const auto& tool) {
            const auto& name = tool.at("name");
            return name == "cy_tools_search" || name == "cy_tools_describe" ||
                   name == "cy_tools_call" || name == "cy_resources_read" ||
                   name == "cy_resources_grep";
        }))
        return tools;
    return ToolGateway(std::move(tools)).tools();
}
} // namespace cymcp
