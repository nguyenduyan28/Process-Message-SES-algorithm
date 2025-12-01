#pragma once

#include <memory>
#include <string>
#include <vector>

#include <spdlog/logger.h>

#include "message.hpp"

namespace ses {

class Logger {
public:
    explicit Logger(int process_id);

    void log_send(const SesMessage& msg, const std::vector<int>& clock);
    void log_receive(const SesMessage& msg, const std::vector<int>& clock);
    void log_buffer(const SesMessage& msg, const std::vector<int>& clock, const std::string& reason);
    void log_deliver(const SesMessage& msg, const std::vector<int>& clock);
    void log_unbuffer(const SesMessage& msg, const std::vector<int>& clock);

private:
    int process_id_;
    std::shared_ptr<spdlog::logger> logger_;

    static std::string format_clock(const std::vector<int>& clock);
    void ensure_logger(const std::string& logger_name, const std::string& file_path);
    void log_event(const char* event, const SesMessage& msg, const std::vector<int>& clock, const std::string& extra = {});
};

}  // namespace ses
