#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "message.hpp"

namespace ses {

class SesClock {
public:
    using time_point = std::chrono::system_clock::time_point;

    SesClock() = default;

    time_point now() const;
};

class SesProcessState {
public:
    SesProcessState(int id, int num_processes);

    SesMessage make_outgoing_message(int to, const std::string& payload);
    void on_receive(const SesMessage& msg);
    std::vector<SesMessage> try_deliver();

    const std::vector<int>& clock() const { return clock_; }
    const std::vector<SesMessage>& buffer() const { return buffer_; }

private:
    bool can_deliver(const SesMessage& msg) const;

    int id_;
    int num_processes_;
    std::vector<int> clock_;
    int next_seq_;
    std::vector<SesMessage> buffer_;
};

}  // namespace ses
