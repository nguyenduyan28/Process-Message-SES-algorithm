#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace ses {

struct MessageHeader {
    int from{0};
    int to{0};
    int seq{0};
};

struct SesMessage {
    MessageHeader header;
    std::vector<int> timestamp;
    std::string payload;
};

inline std::string serialize_message(const SesMessage& msg) {
    nlohmann::json j;
    j["from"] = msg.header.from;
    j["to"] = msg.header.to;
    j["seq"] = msg.header.seq;
    j["timestamp"] = msg.timestamp;
    j["payload"] = msg.payload;
    return j.dump();
}

inline SesMessage deserialize_message(const std::string& data) {
    try {
        const auto j = nlohmann::json::parse(data);
        SesMessage msg;
        msg.header.from = j.at("from").get<int>();
        msg.header.to = j.at("to").get<int>();
        msg.header.seq = j.at("seq").get<int>();
        msg.timestamp = j.at("timestamp").get<std::vector<int>>();
        msg.payload = j.at("payload").get<std::string>();
        return msg;
    } catch (const nlohmann::json::exception& e) {
        throw std::runtime_error(std::string("Failed to parse SesMessage: ") + e.what());
    }
}

}  // namespace ses
