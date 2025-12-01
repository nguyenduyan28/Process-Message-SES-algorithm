#include "app.hpp"

#include <atomic>
#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>

namespace ses {

App::App(int my_id, const std::string& config_path)
    : config_(ConfigLoader::load(config_path)),
      self_(ConfigLoader::find_self(config_, my_id)),
      io_(),
      ses_state_(my_id, static_cast<int>(config_.peers.size())),
      logger_(my_id) {
    node_ = std::make_shared<Node>(my_id, io_, self_, config_.peers, ses_state_, logger_);
}

int App::run() {
    node_->start();

    std::thread io_thread([this]() { io_.run(); });

    std::atomic<bool> shutdown_requested{false};
    std::mutex print_mutex;

    auto format_clock = [](const std::vector<int>& clock) {
        std::string s = "[";
        for (std::size_t i = 0; i < clock.size(); ++i) {
            if (i > 0) {
                s += ",";
            }
            s += std::to_string(clock[i]);
        }
        s += "]";
        return s;
    };

    std::thread console_thread([this, &shutdown_requested, &print_mutex, format_clock]() {
        std::string line;
        while (!shutdown_requested.load()) {
            if (std::cin.rdbuf()->in_avail() == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            if (!std::getline(std::cin, line)) {
                shutdown_requested.store(true);
                io_.stop();
                break;
            }
            if (line.empty()) {
                continue;
            }
            char cmd = line[0];
            if (cmd == 'c') {
                auto clock_copy = ses_state_.clock();
                std::lock_guard<std::mutex> lock(print_mutex);
                std::cout << "Clock: " << format_clock(clock_copy) << std::endl;
            } else if (cmd == 'b') {
                auto buffer_copy = ses_state_.buffer();
                auto clock_copy = ses_state_.clock();
                std::lock_guard<std::mutex> lock(print_mutex);
                std::cout << "Buffer size: " << buffer_copy.size() << " clock=" << format_clock(clock_copy) << std::endl;
                for (const auto& msg : buffer_copy) {
                    std::cout << "  from=" << msg.header.from << " to=" << msg.header.to << " seq=" << msg.header.seq
                              << " ts=" << format_clock(msg.timestamp) << std::endl;
                }
            } else if (cmd == 'q') {
                shutdown_requested.store(true);
                io_.stop();
                break;
            }
        }
    });

    std::vector<std::thread> sender_threads;
    const int messages_per_peer = 150;  // per requirement
    const int min_interval_ms = 50;
    const int max_interval_ms = 150;

    // Allow some time for sessions to establish before blasting messages
    std::this_thread::sleep_for(std::chrono::seconds(1));

    for (const auto& peer : config_.peers) {
        if (peer.id == self_.id) {
            continue;
        }
        sender_threads.emplace_back(sender_thread_func,
                                    self_.id,
                                    peer.id,
                                    std::ref(ses_state_),
                                    std::ref(*node_),
                                    std::ref(logger_),
                                    messages_per_peer,
                                    min_interval_ms,
                                    max_interval_ms,
                                    std::ref(shutdown_requested));
    }

    for (auto& t : sender_threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    shutdown_requested.store(true);
    io_.stop();
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (io_thread.joinable()) {
        io_thread.join();
    }
    if (console_thread.joinable()) {
        console_thread.join();
    }

    return 0;
}

}  // namespace ses
