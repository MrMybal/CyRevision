#include <cymcp/mcp.hpp>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        const auto found = cymcp::probe_local_mcp(argv[1], {}, std::chrono::seconds(2));
        const auto status = found.status == cymcp::LocalMcpStatus::active ? "active" :
            found.status == cymcp::LocalMcpStatus::authentication_required ? "authentication_required" : "unverified";
        std::cout << cymcp::Json{{"status", status}, {"name", found.name}, {"version", found.version},
            {"protocol", found.protocol}, {"advertised", found.advertised}}.dump() << '\n';
        return 0;
    } catch (const std::exception&) {
        return 1;
    }
}
