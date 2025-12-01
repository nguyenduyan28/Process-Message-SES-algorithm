#include "ses_clock.hpp"

#include <algorithm>
#include <stdexcept>

namespace ses {

SesClock::time_point SesClock::now() const {
    return std::chrono::system_clock::now();
}

SesProcessState::SesProcessState(int id, int num_processes)
    : id_(id),
      num_processes_(num_processes),
      clock_(static_cast<std::size_t>(num_processes), 0),
      next_seq_(0) {
    if (num_processes_ <= 0) {
        throw std::invalid_argument("num_processes must be positive");
    }
    if (id_ < 0 || id_ >= num_processes_) {
        throw std::invalid_argument("id must be in range [0, num_processes)");
    }
}

SesMessage SesProcessState::make_outgoing_message(int to, const std::string& payload) {
    if (to < 0 || to >= num_processes_) {
        throw std::invalid_argument("destination id is out of range");
    }
    ++clock_[id_];

    SesMessage msg;
    msg.header.from = id_;
    msg.header.to = to;
    msg.header.seq = next_seq_++;
    msg.timestamp = clock_;
    msg.payload = payload;
    return msg;
}

void SesProcessState::on_receive(const SesMessage& msg) {
    if (static_cast<int>(msg.timestamp.size()) != num_processes_) {
        throw std::runtime_error("Received message with mismatched timestamp size");
    }
    buffer_.push_back(msg);
}

std::vector<SesMessage> SesProcessState::try_deliver() {
    std::vector<SesMessage> delivered;
    bool progress = true;

    while (progress) {
        progress = false;
        for (auto it = buffer_.begin(); it != buffer_.end();) {
            if (can_deliver(*it)) {
                // Merge clocks
                for (std::size_t i = 0; i < clock_.size(); ++i) {
                    clock_[i] = std::max(clock_[i], it->timestamp[i]);
                }
                delivered.push_back(*it);
                it = buffer_.erase(it);
                progress = true;
            } else {
                ++it;
            }
        }
    }

    return delivered;
}

bool SesProcessState::can_deliver(const SesMessage& msg) const {
    if (msg.header.from < 0 || msg.header.from >= num_processes_) {
        throw std::runtime_error("Message sender id out of range");
    }
    const auto& VT = msg.timestamp;
    const auto& VC = clock_;
    const int j = msg.header.from;

    if (VT[j] != VC[j] + 1) {
        return false;
    }

    for (int k = 0; k < num_processes_; ++k) {
        if (k == j) {
            continue;
        }
        if (VT[k] > VC[k]) {
            return false;
        }
    }

    return true;
}

}  // namespace ses
