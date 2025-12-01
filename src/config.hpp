#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace ses {

struct PeerInfo {
    int id{};
    std::string host;
    unsigned short port{};
};

struct AppConfig {
    std::vector<PeerInfo> peers;
};

class Config {
public:
    Config();

    void load_from_file(const std::string& path);
    const nlohmann::json& data() const;

private:
    nlohmann::json config_;
};

class ConfigLoader {
public:
    static AppConfig load(const std::string& path);
    static PeerInfo find_self(const AppConfig& config, int my_id);
};

}  // namespace ses
