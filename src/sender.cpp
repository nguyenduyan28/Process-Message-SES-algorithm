#include "sender.hpp"

#include <atomic>
#include <chrono>
#include <random>
#include <string>
#include <thread>

namespace ses {

void sender_thread_func(int /*self_id*/,
                        int peer_id,
                        SesProcessState& ses_state,
                        Node& node,
                        Logger& logger,
                        int messages_per_peer,
                        int min_interval_ms,
                        int max_interval_ms,
                        std::atomic<bool>& stop_flag) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min_interval_ms, max_interval_ms);

    for (int i = 0; (messages_per_peer < 0 || i < messages_per_peer) && !stop_flag.load(); ++i) {
        const std::string payload = "message " + std::to_string(i);
        auto msg = ses_state.make_outgoing_message(peer_id, payload);
        logger.log_send(msg, ses_state.clock());
        node.send_message_to(peer_id, msg);
        std::this_thread::sleep_for(std::chrono::milliseconds(dist(gen)));
    }
}

}  // namespace ses
