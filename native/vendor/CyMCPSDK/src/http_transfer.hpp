#pragma once
#include <algorithm>
#include <cymcp/core.hpp>

namespace cymcp::detail {
// Keep the transfer driver independent of libcurl so scheduler delays and socket
// readiness can be exercised with a controlled clock, without timing-sensitive sleeps.
template <class Perform, class Poll, class Now>
void poll_http_transfer(std::chrono::milliseconds idle_timeout, const Cancellation& cancel,
                        const std::atomic<std::int64_t>& last_activity, Perform perform, Poll poll,
                        Now now) {
    for (;;) {
        cancel.check();
        // A poll can resume late under load while the socket already has bytes.
        // Drain them before assessing silence, while preserving absolute deadlines.
        if (!perform())
            return;
        cancel.check();
        auto deadline = cancel.deadline;
        if (idle_timeout.count() > 0) {
            auto last = Clock::time_point(Clock::duration(last_activity.load()));
            deadline = std::min(deadline, last + idle_timeout);
            if (now() >= deadline)
                throw Error("Timeout", "HTTP connection stayed silent beyond its idle timeout");
        }
        // perform() may have refreshed last_activity; use that new deadline.
        auto wait = std::chrono::milliseconds(40);
        if (deadline != Clock::time_point::max())
            wait = std::clamp(std::chrono::ceil<std::chrono::milliseconds>(deadline - now()),
                              std::chrono::milliseconds(0), wait);
        poll(wait);
    }
}
} // namespace cymcp::detail
