#include "config.hpp"

#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace ses {

Config::Config() = default;

void Config::load_from_file(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Failed to open config file: " + path);
    }
    in >> config_;
}

const nlohmann::json& Config::data() const {
    return config_;
}

AppConfig ConfigLoader::load(const std::string& path) {
    Config cfg;
    cfg.load_from_file(path);
    AppConfig app_cfg;
    if (!cfg.data().contains("peers") || !cfg.data()["peers"].is_array()) {
        throw std::runtime_error("Config missing 'peers' array");
    }

    for (const auto& peer : cfg.data()["peers"]) {
        PeerInfo pi;
        pi.id = peer.at("id").get<int>();
        pi.host = peer.at("host").get<std::string>();
        pi.port = peer.at("port").get<unsigned short>();
        app_cfg.peers.push_back(pi);
    }
    return app_cfg;
}

PeerInfo ConfigLoader::find_self(const AppConfig& config, int my_id) {
    for (const auto& p : config.peers) {
        if (p.id == my_id) {
            return p;
        }
    }
    throw std::runtime_error("Self id not found in config");
}

}  // namespace ses
