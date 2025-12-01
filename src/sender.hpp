#pragma once

#include <atomic>
#include <string>

#include "logger.hpp"
#include "node.hpp"
#include "ses_clock.hpp"

namespace ses {

void sender_thread_func(int self_id,
                        int peer_id,
                        SesProcessState& ses_state,
                        Node& node,
                        Logger& logger,
                        int messages_per_peer,
                        int min_interval_ms,
                        int max_interval_ms,
                        std::atomic<bool>& stop_flag);

}  // namespace ses
