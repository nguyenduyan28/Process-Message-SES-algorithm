#include "logger.hpp"

#include <filesystem>
#include <sstream>

#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>

namespace ses {

Logger::Logger(int process_id) : process_id_(process_id) {
    const std::string logger_name = "process_" + std::to_string(process_id_);
    const std::string log_dir = "logs";
    const std::string file_path = log_dir + "/process_" + std::to_string(process_id_) + ".log";

    std::filesystem::create_directories(log_dir);
    ensure_logger(logger_name, file_path);

    logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%f] %v");
}

void Logger::log_send(const SesMessage& msg, const std::vector<int>& clock) {
    log_event("SEND", msg, clock);
}

void Logger::log_receive(const SesMessage& msg, const std::vector<int>& clock) {
    log_event("RECV", msg, clock);
}

void Logger::log_buffer(const SesMessage& msg, const std::vector<int>& clock, const std::string& reason) {
    log_event("BUFFER", msg, clock, " reason=" + reason);
}

void Logger::log_deliver(const SesMessage& msg, const std::vector<int>& clock) {
    log_event("DELIVER", msg, clock);
}

void Logger::log_unbuffer(const SesMessage& msg, const std::vector<int>& clock) {
    log_event("UNBUFFER", msg, clock);
}

std::string Logger::format_clock(const std::vector<int>& clock) {
    std::ostringstream oss;
    oss << "[";
    for (std::size_t i = 0; i < clock.size(); ++i) {
        if (i > 0) {
            oss << ",";
        }
        oss << clock[i];
    }
    oss << "]";
    return oss.str();
}

void Logger::ensure_logger(const std::string& logger_name, const std::string& file_path) {
    auto existing = spdlog::get(logger_name);
    if (existing) {
        logger_ = existing;
    } else {
        logger_ = spdlog::basic_logger_mt(logger_name, file_path);
    }
}

void Logger::log_event(const char* event, const SesMessage& msg, const std::vector<int>& clock, const std::string& extra) {
    if (!logger_) {
        return;
    }
    logger_->info("{} from={} to={} seq={} clock={}{}",
                  event,
                  msg.header.from,
                  msg.header.to,
                  msg.header.seq,
                  format_clock(clock),
                  extra);
}

}  // namespace ses
